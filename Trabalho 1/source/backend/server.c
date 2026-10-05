/**
 * @file server.c
 * @author Leonardo Marques
 * @brief Servidor - Recebe arquivo do cliente e salva;
 * @date 05-10-2026
 * 
 * @copyright Copyright (c) 2026
 * 
 */

// Includes
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>

#include <errno.h>
#include <string.h>
#include <pthread.h>

#include <netinet/in.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <sys/socket.h>

// Definições e úteis
#include "utils/utils.h"
#include "utils/ack.h"
#include "utils/crc32.h"
#include "utils/retransmission.h"
#include "utils/worker_pool.h"

void bind_server(int sockfd, struct sockaddr_in address) {
    int bind_result = bind(sockfd, (struct sockaddr *)&address, sizeof(address));

    if (bind_result < 0) {
        perror("UDP socket bind error.");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    return;
}

// Envia um ACK estruturado para o cliente
void send_ack(int sockfd, const struct sockaddr_in *client_address, socklen_t client_len,
              const Ack *ack) {
    ssize_t bytes_sent = sendto(sockfd, ack, sizeof(*ack), MSG_CONFIRM,
                                (const struct sockaddr *)client_address, client_len);

    if (bytes_sent != sizeof(*ack)) {
        perror("Error sending ACK.");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
}

// Recebe as infos iniciais do arquivo da sessão e responde com o frame de onde a
// transmissão deve (re)começar: 0 caso seja uma transferência nova
FileInfo receive_file_info(WorkerSlot *slot, int *resume_frame_number, char *partial_path,
                       size_t partial_path_size) {
    Packet packet;
    if (!queue_pop(&slot->queue, &packet, SESSION_IDLE_TIMEOUT_SEC)) {
        FileInfo empty_file_info;
        memset(&empty_file_info, 0, sizeof(empty_file_info));
        empty_file_info.number_of_frames = -1;
        return empty_file_info;
    }

    FileInfo file_info = packet.file_info;

    char partial_name[SERVER_PATH_BUFFER_SIZE];
    get_partial_filename(partial_name, file_info.filename);
    get_path_on_server(partial_path, partial_name, SERVER_FOLDER);
    (void)partial_path_size;

    *resume_frame_number = last_successful_frame(file_info.size, file_info.number_of_frames,
                                                 partial_path);

    Ack ack = create_ack(*resume_frame_number, 1, 0, file_info.checksum);
    send_ack(slot->sockfd, &slot->client_address, slot->client_len, &ack);
    return file_info;
}

// Verifica se o checksum do frame recebido confere
bool is_frame_checksum_valid(const Frame *frame) {
    return frame->checksum == crc32_update(0,
                                           (const unsigned char *)frame->content,
                                           frame->size);
}

// Recebe os frames do arquivo e valida; start_frame > 0 significa retomada de uma
// transmissão anterior, cujos bytes já gravados entram no cálculo do checksum final
bool receive_file_and_ack(WorkerSlot *slot, FILE *file, int number_of_frames,
                         unsigned int expected_file_checksum, int start_frame) {
    unsigned int file_checksum = 0;

    if (start_frame > 0) {
        unsigned char buffer[MAX_UDP_PAYLOAD];
        off_t remaining = (off_t)start_frame * MAX_UDP_PAYLOAD;

        fseeko(file, 0, SEEK_SET);
        while (remaining > 0) {
            size_t to_read = remaining < (off_t)sizeof(buffer) ? (size_t)remaining : sizeof(buffer);
            size_t bytes_read = fread(buffer, 1, to_read, file);

            if (bytes_read != to_read) {
                perror("Error re-reading partial file for resume.");
                return false;
            }

            file_checksum = crc32_update(file_checksum, buffer, (int)bytes_read);
            remaining -= (off_t)bytes_read;
        }
    }

    Ack last_ack = create_ack(-1, 1, 0, 0);

    for (int expected_frame = start_frame; expected_frame < number_of_frames;) {
        Packet packet;
        if (!queue_pop(&slot->queue, &packet, SESSION_IDLE_TIMEOUT_SEC)) {
            fprintf(stderr, "[Worker %d] Session idle for %ds, giving up (client can resume later).\n",
                    slot->id, SESSION_IDLE_TIMEOUT_SEC);
            return false;
        }

        Frame frame = packet.frame;

        if (frame.number == last_ack.frame_number && last_ack.frame_number >= 0 &&
            frame.size >= 0 && frame.size <= MAX_UDP_PAYLOAD && is_frame_checksum_valid(&frame)) {
            send_ack(slot->sockfd, &slot->client_address, slot->client_len, &last_ack);
            continue;
        }

        if (frame.number == expected_frame && frame.size >= 0 &&
            frame.size <= MAX_UDP_PAYLOAD && is_frame_checksum_valid(&frame)) {
            if ((int)fwrite(frame.content, 1, (unsigned int)frame.size, file) != frame.size) {
                perror("Error writing frame.");
                return false;
            }

            file_checksum = crc32_update(file_checksum,
                                         (const unsigned char *)frame.content,
                                         frame.size);

            last_ack = create_ack(frame.number, 1, frame.checksum,
                                  expected_frame == number_of_frames - 1 ? file_checksum : 0);
            send_ack(slot->sockfd, &slot->client_address, slot->client_len, &last_ack);
            printf("[Worker %d] Frame %d/%d received (%d bytes).\n",
                   slot->id, frame.number + 1, number_of_frames, frame.size);
            ++expected_frame;
            continue;
        }

        Ack nack = create_ack(expected_frame, 0, 0, 0);
        send_ack(slot->sockfd, &slot->client_address, slot->client_len, &nack);
    }

    if (number_of_frames == 0) {
        file_checksum = crc32_update(0, (const unsigned char *)"", 0);
    }

    if (file_checksum != expected_file_checksum) {
        fprintf(stderr, "Checksum mismatch after receiving file.\n");
        return false;
    }

    return true;
}

// Monta, em SERVER_FOLDER, um caminho livre para o arquivo; em colisão, insere "(n)" antes da extensão
void build_unique_destination_path(char *out_path, size_t out_size, const char *filename) {
    snprintf(out_path, out_size, "%s%s", SERVER_FOLDER, filename);

    for (int index = 1; access(out_path, F_OK) == 0; ++index) {
        const char *dot = strrchr(filename, '.');
        char base[MAX_FILENAME_SIZE];
        char extension[MAX_FILENAME_SIZE] = "";

        if (dot != NULL) {
            snprintf(base, sizeof(base), "%.*s", (int)(dot - filename), filename);
            snprintf(extension, sizeof(extension), "%s", dot);
        } else {
            snprintf(base, sizeof(base), "%s", filename);
        }

        snprintf(out_path, out_size, "%s%s(%d)%s", SERVER_FOLDER, base, index, extension);
    }
}

// Main executada por uma worker thread do pool
void *worker_main(void *arg) {
    WorkerSlot *slot = (WorkerSlot *)arg;
    char partial_path[SERVER_PATH_BUFFER_SIZE];
    int resume_frame_number = 0;
    FileInfo file_info = receive_file_info(slot, &resume_frame_number, partial_path, sizeof(partial_path));

    if (file_info.number_of_frames < 0 || file_info.size < 0 ||
        file_info.number_of_frames > MAX_SIZE_FILE_BYTES / MAX_UDP_PAYLOAD) {
        fprintf(stderr, "[Worker %d] Invalid file information received.\n", slot->id);
    } else {
        if (resume_frame_number > 0) {
            printf("[Worker %d] Resuming '%s' from frame %d/%d.\n",
                   slot->id, file_info.filename, resume_frame_number + 1, file_info.number_of_frames);
        } else {
            printf("[Worker %d] Receiving '%s' (%d frames).\n",
                   slot->id, file_info.filename, file_info.number_of_frames);
        }

        // Arquivo parcial fica num caminho estável (não aleatório) para permitir retomada
        // em uma execução futura do cliente; só é removido em caso de erro irrecuperável
        FILE *output_file = fopen(partial_path, resume_frame_number > 0 ? "r+b" : "wb");

        if (output_file == NULL) {
            perror("Error opening output file.");
        } else {
            if (resume_frame_number > 0) {
                fseeko(output_file, (off_t)resume_frame_number * MAX_UDP_PAYLOAD, SEEK_SET);
            }

            bool success = receive_file_and_ack(slot, output_file, file_info.number_of_frames,
                                                file_info.checksum, resume_frame_number);
            fclose(output_file);

            if (success) {
                char final_path[sizeof(SERVER_FOLDER) + 2 * MAX_FILENAME_SIZE];
                build_unique_destination_path(final_path, sizeof(final_path), file_info.filename);

                if (rename(partial_path, final_path) != 0) {
                    perror("Error moving file to destination.");
                } else {
                    printf("[Worker %d] FileInfo saved as '%s'.\n", slot->id, final_path);
                }
            } else {
                fprintf(stderr,
                        "[Worker %d] Transfer incomplete, keeping partial file for later resume.\n",
                        slot->id);
            }
        }
    }

    pthread_mutex_lock(&g_workers_mutex);
    slot->in_use = false;
    pthread_mutex_unlock(&g_workers_mutex);
    return NULL;
}

// Ponto de entrada
int main(int argc, char* argv[]) {
    // Programa recebe opcionalmente a porta e o local para salvar arquivos
    if (argc > 3) {
        fprintf(stderr, "Erro: Número de argumentos incorreto.\n");
        fprintf(stderr, "Exemplo de uso: %s <Porta> <Pasta de Arquivos>\n", argv[0]);
        exit(EXIT_FAILURE);
    } else if (argc == 3) {
        PORT = atoi(argv[1]);
        prepare_server_folder(argv[2]);
    } else {
        prepare_server_folder(SERVER_FOLDER);
    }

    // Abre socket UDP
    int socketfd = open_socket_udp();
    struct sockaddr_in server_address;

    // Configura o servidor
    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = htonl(INADDR_ANY);
    server_address.sin_port = htons(PORT);

    // Bind do servidor
    bind_server(socketfd, server_address);

    // Buffer maior reduz perda de frames enquanto o dispatcher aguarda uma vaga livre
    int rcvbuf_size = 4 * 1024 * 1024;
    setsockopt(socketfd, SOL_SOCKET, SO_RCVBUF, &rcvbuf_size, sizeof(rcvbuf_size));

    for (int i = 0; i < NUM_WORKER_THREADS; ++i) {
        g_workers[i].id = i+1;
        g_workers[i].in_use = false;
        g_workers[i].sockfd = socketfd;
        queue_init(&g_workers[i].queue);
    }

    printf("Server waiting (pool of %d workers).\n", NUM_WORKER_THREADS);

    // Lê os pacotes do socket e encaminha para a fila da sessão correspondente
    while (1) {
        char buffer[sizeof(Frame)];
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address);
        ssize_t bytes_received = recvfrom(socketfd, buffer, sizeof(buffer), 0,
                                          (struct sockaddr *)&client_address, &client_len);

        if (bytes_received < 0) {
            perror("Error receiving packet.");
            continue;
        }

        pthread_mutex_lock(&g_workers_mutex);
        int slot_index = find_active_slot(&client_address);

        if (slot_index < 0 && (size_t)bytes_received == sizeof(FileInfo)) {
            slot_index = find_free_slot();

            if (slot_index < 0) {
                pthread_mutex_unlock(&g_workers_mutex);
                fprintf(stderr, "All %d workers are busy, dropping new connection.\n",
                        NUM_WORKER_THREADS);
                continue;
            }

            g_workers[slot_index].in_use = true;
            g_workers[slot_index].client_address = client_address;
            g_workers[slot_index].client_len = client_len;
            queue_clear(&g_workers[slot_index].queue);

            Packet packet;
            memcpy(&packet.file_info, buffer, sizeof(FileInfo));
            queue_push(&g_workers[slot_index].queue, &packet);

            pthread_create(&g_workers[slot_index].thread, NULL, worker_main, &g_workers[slot_index]);
            pthread_detach(g_workers[slot_index].thread);
            pthread_mutex_unlock(&g_workers_mutex);
            continue;
        }

        pthread_mutex_unlock(&g_workers_mutex);

        if (slot_index < 0 || (size_t)bytes_received != sizeof(Frame)) {
            continue;  // pacote desconhecido ou fora de uma sessão ativa
        }

        Packet packet;
        memcpy(&packet.frame, buffer, sizeof(Frame));
        queue_push(&g_workers[slot_index].queue, &packet);
    }

    close(socketfd);
    return 0;
}

