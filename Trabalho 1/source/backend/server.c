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

#include <netinet/in.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <sys/socket.h>

// Definições e úteis
#include "utils/utils.h"
#include "utils/ack.h"
#include "utils/crc32.h"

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

// Recebe as infos iniciais do arquivo e responde com ACK
File receive_file_info(int sockfd, struct sockaddr_in *client_address, socklen_t *client_len) {
    File file_info;
    ssize_t bytes_received = recvfrom(sockfd, &file_info, sizeof(file_info), 0,
                                      (struct sockaddr *)client_address, client_len);

    if (bytes_received != sizeof(file_info)) {
        perror("File information was not received.");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    Ack ack = create_ack(-1, 1, 0, file_info.checksum);
    send_ack(sockfd, client_address, *client_len, &ack);
    return file_info;
}

// Verifica se o checksum do frame recebido confere
bool is_frame_checksum_valid(const Frame *frame) {
    return frame->checksum == crc32_update(0,
                                           (const unsigned char *)frame->content,
                                           frame->size);
}

// Recebe os frames do arquivo, valida e grava cada um deles
void receive_file_and_ack(int sockfd, FILE *file, int number_of_frames,
                          struct sockaddr_in *client_address, socklen_t *client_len,
                          unsigned int expected_file_checksum) {
    Frame frame;
    unsigned int file_checksum = 0;
    Ack last_ack = create_ack(-1, 1, 0, 0);

    for (int expected_frame = 0; expected_frame < number_of_frames;) {
        ssize_t bytes_received = recvfrom(sockfd, &frame, sizeof(frame), 0,
                                          (struct sockaddr *)client_address, client_len);

        if (bytes_received != sizeof(frame)) {
            perror("Frame was not received.");
            close(sockfd);
            exit(EXIT_FAILURE);
        }

        if (frame.number == last_ack.frame_number && last_ack.frame_number >= 0 &&
            frame.size >= 0 && frame.size <= MAX_UDP_PAYLOAD && is_frame_checksum_valid(&frame)) {
            send_ack(sockfd, client_address, *client_len, &last_ack);
            continue;
        }

        if (frame.number == expected_frame && frame.size >= 0 &&
            frame.size <= MAX_UDP_PAYLOAD && is_frame_checksum_valid(&frame)) {
            if ((int)fwrite(frame.content, 1, (unsigned int)frame.size, file) != frame.size) {
                perror("Error writing frame.");
                close(sockfd);
                exit(EXIT_FAILURE);
            }

            file_checksum = crc32_update(file_checksum,
                                         (const unsigned char *)frame.content,
                                         frame.size);

            printf("Frame %d/%d received (%d bytes).\n",
                   frame.number + 1, number_of_frames, frame.size);

            last_ack = create_ack(frame.number, 1, frame.checksum,
                                  expected_frame == number_of_frames - 1 ? file_checksum : 0);
            send_ack(sockfd, client_address, *client_len, &last_ack);
            ++expected_frame;
            continue;
        }

        Ack nack = create_ack(expected_frame, 0, 0, 0);
        send_ack(sockfd, client_address, *client_len, &nack);
    }

    if (number_of_frames == 0) {
        file_checksum = crc32_update(0, (const unsigned char *)"", 0);
    }

    if (file_checksum != expected_file_checksum) {
        fprintf(stderr, "Checksum mismatch after receiving file.\n");
        close(sockfd);
        exit(EXIT_FAILURE);
    }
}

// Ponto de entrada
int main(void) {
    // Abre socket UDP
    int socketfd = open_socket_udp();
    struct sockaddr_in server_address;

    // Configura o servidor
    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = htonl(INADDR_ANY);
    server_address.sin_port = htons(PORT);

    // Bind do servidor
    bind_server(socketfd, server_address);

    // Servidor em Loop
    while(1) {
        printf("Server waiting (quit=press q).\n");
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address);
        File file_info = receive_file_info(socketfd, &client_address, &client_len);

        if (file_info.number_of_frames < 0 || file_info.size < 0 ||
            file_info.number_of_frames > MAX_SIZE_FILE_BYTES / MAX_UDP_PAYLOAD) {
            fprintf(stderr, "Invalid file information received.\n");
            close(socketfd);
            return EXIT_FAILURE;
        }

        char file_path[sizeof(SERVER_FOLDER) + MAX_FILENAME_SIZE];
        snprintf(file_path, sizeof(file_path), "%s%s", SERVER_FOLDER, file_info.filename);
        FILE *output_file = fopen(file_path, "wb");
        if (output_file == NULL) {
            perror("Error opening output file.");
            close(socketfd);
            return EXIT_FAILURE;
        }

        receive_file_and_ack(socketfd, output_file, file_info.number_of_frames,
                            &client_address, &client_len, file_info.checksum);
        fclose(output_file);
    }
    close(socketfd);
    return 0;
}
