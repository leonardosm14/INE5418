/**
 * @file client.c
 * @author Leonardo Marques
 * @brief Cliente - faz o envio de arquivos para o servidor (UDP).
 *        Faz uso da arquitetura Stop and Wait.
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

#include <netinet/in.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <sys/socket.h>

// Definições e úteis
#include "utils/utils.h"
#include "utils/ack.h"
#include "utils/crc32.h"

// Abre arquivo a partir do caminho dado
FILE* open_file(const char* file_path) {
    FILE* file = fopen(file_path, "rb");

    if (file == NULL) {
        perror("Erro ao abrir arquivo.");
        exit(EXIT_FAILURE);
    }

    return file;
}

// Configura o tempo limite de espera por ACK no socket
void configure_ack_timeout(int sockfd) {
    struct timeval timeout = {.tv_sec = ACK_TIMEOUT, .tv_usec = 0};

    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) < 0) {
        perror("Error configuring ACK timeout.");
        exit(EXIT_FAILURE);
    }
}

// Aguarda o recebimento de um ACK do servidor
bool wait_for_ack(int sockfd, Ack *ack) {
    ssize_t bytes_received = recvfrom(sockfd, ack, sizeof(*ack), 0, NULL, NULL);

    if (bytes_received != sizeof(*ack)) {
        if (bytes_received < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) {
            return false;
        }

        perror("Invalid ACK received.");
        exit(EXIT_FAILURE);
    }

    return true;
}

// Verifica se o ACK das infos do arquivo está correto
bool ack_matches_file_info(const Ack *ack, const File *file_info) {
    return ack->status == 1 && ack->frame_number >= 0 &&
           ack->file_checksum == file_info->checksum;
}

// Verifica se o ACK do frame recebido corresponde ao frame enviado
bool ack_matches_frame(const Ack *ack, const Frame *frame, bool is_last_frame,
                       unsigned int file_checksum) {
    if (ack->status != 1 || ack->frame_number != frame->number ||
        ack->frame_checksum != frame->checksum) {
        return false;
    }

    if (is_last_frame && ack->file_checksum != file_checksum) {
        return false;
    }

    return true;
}

// Cria frames de determinado tamanho, a partir de uma posição inicial
Frame create_frame(FILE *file, int frame_number, int remaining_bytes) {
    Frame frame;
    frame.number = frame_number;

    if (remaining_bytes < MAX_UDP_PAYLOAD)
        frame.size = remaining_bytes;
    else
        frame.size = MAX_UDP_PAYLOAD;

    int bytes_read = (int)fread(frame.content, 1, (unsigned int)frame.size, file);

    if (bytes_read != frame.size) {
        perror("Error reading file.");
        fclose(file);
        exit(EXIT_FAILURE);
    }

    frame.checksum = crc32_update(0U,
                                 (const unsigned char *)frame.content,
                                 frame.size);
    return frame;
}

// Envia dados do arquivo para controle do servidor; retorna o frame a partir do qual
// a transmissão deve começar (0 para uma transferência nova, >0 em caso de retomada)
int send_file_info(File file_info, int sockfd, struct sockaddr_in address) {
    for (int attempt = 0; attempt < MAX_RETRIES; ++attempt) {
        Ack ack;
        ssize_t bytes_sent = sendto(sockfd, &file_info, sizeof(file_info),
                                    MSG_CONFIRM, (struct sockaddr *)&address, sizeof(address));

        if (bytes_sent < 0 || bytes_sent != sizeof(file_info)) {
            perror("Error sending file information.");
            exit(EXIT_FAILURE);
        }

        if (wait_for_ack(sockfd, &ack) && ack_matches_file_info(&ack, &file_info)) {
            return ack.frame_number;
        }
    }

    fprintf(stderr, "ACK timeout while sending file information.\n");
    exit(EXIT_FAILURE);
}

// Envia cada frame do arquivo por vez, a partir de start_frame
void send_file(FILE *file, off_t file_size, int sockfd, struct sockaddr_in address,
               int num_of_frames, unsigned int file_checksum, int start_frame) {
    if (start_frame > 0) {
        printf("Resuming transfer from frame %d/%d.\n", start_frame + 1, num_of_frames);
        fseeko(file, (off_t)start_frame * MAX_UDP_PAYLOAD, SEEK_SET);
    }

    for (int i = start_frame; i < num_of_frames; ++i) {
        off_t remaining_bytes = file_size - (off_t)i * MAX_UDP_PAYLOAD;
        Frame frame = create_frame(file, i, remaining_bytes);

        printf("Sending frame %d/%d (%d bytes).\n", frame.number + 1, num_of_frames, frame.size);

        bool acknowledged = false;
        for (int attempt = 0; attempt < MAX_RETRIES; ++attempt) {
            Ack ack;
            ssize_t bytes_sent = sendto(sockfd, &frame, sizeof(frame),
                                        MSG_CONFIRM, (struct sockaddr *)&address, sizeof(address));

            if (bytes_sent < 0 || bytes_sent != sizeof(frame)) {
                perror("Error sending UDP frame.");
                fclose(file);
                exit(EXIT_FAILURE);
            }

            if (wait_for_ack(sockfd, &ack) &&
                ack_matches_frame(&ack, &frame, i == num_of_frames - 1, file_checksum)) {
                acknowledged = true;
                break;
            }

            if (ack.status == 0)
                continue;
        }

        if (!acknowledged) {
            fprintf(stderr, "ACK timeout for frame %d.\n", frame.number);
            fclose(file);
            exit(EXIT_FAILURE);
        }
    }

    printf("File sent with success.\n");
}

// Ponto de entrada
int main(int argc, char* argv[]) {
    // Programa recebe obrigatoriamente o endereço IP e caminho do arquivo, e opcionalmente a porta
    if (argc < 3 || argc > 4) {
        fprintf(stderr, "Erro: Número de argumentos incorreto.\n");
        fprintf(stderr, "Exemplo de uso: %s <endereço IP> <caminho do arquivo> [porta]\n", argv[0]);
        exit(EXIT_FAILURE);
    } else if (argc == 4) {
        PORT = atoi(argv[3]);
    }

    // Abre arquivo e verifica tamanho
    FILE* file = open_file(argv[2]);
    off_t file_size = get_file_size(file);

    if (file_size > MAX_SIZE_FILE_BYTES) {
        fprintf(stderr, "File size of %ld bytes exceeds 1 GiB.", file_size);
        fclose(file);
        exit(EXIT_FAILURE);
    }

    // Número de Frames a serem enviados
    int num_of_frames = get_num_of_frames(file_size);

    // Cria estrutura do arquivo, enviado para o servidor como forma de controle;
    File file_info;
    snprintf(file_info.filename, MAX_FILENAME_SIZE, "%s", extract_filename(argv[2]));
    file_info.size = file_size;
    printf("Reading file and computing checksum (this may take a while for large files)...\n");
    file_info.checksum = compute_crc32_from_file(file);
    file_info.number_of_frames = num_of_frames;

    // Abre socket UDP e configura o cliente
    int sockfd = open_socket_udp();
    configure_ack_timeout(sockfd);
    struct sockaddr_in address;

    char* ip_addr = argv[1];
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = inet_addr(ip_addr);

    // Primeiro envia infos, depois envia os dados (frames) a partir de onde parou
    int start_frame = send_file_info(file_info, sockfd, address);
    send_file(file, file_size, sockfd, address, num_of_frames, file_info.checksum, start_frame);
    fclose(file);

    return 0;
}
