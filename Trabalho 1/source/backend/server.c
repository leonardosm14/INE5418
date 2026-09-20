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
#include "utils.h"

void bind_server(int sockfd, struct sockaddr_in address) {
    int bind_result = bind(sockfd, (struct sockaddr *)&address, sizeof(address));

    if (bind_result < 0) {
        perror("UDP socket bind error.");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    return;
}

ssize_t receive_file_and_ack(int sockfd, char *file, size_t file_capacity) {
    struct sockaddr_in client_address;
    socklen_t client_len = sizeof(client_address);

    // Recebe arquivo do cliente
    ssize_t bytes_received = recvfrom(sockfd, file, file_capacity, 0,
                                     (struct sockaddr*)&client_address, &client_len);

    if (bytes_received == -1) {
        perror("Packet was not received.");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    printf("Arquivo de %ld bytes recebido.\n", bytes_received);

    // Envia ACK
    const char ack[] = "ACK";
    ssize_t send_result = sendto(sockfd, ack, sizeof(ack) - 1, MSG_CONFIRM,
                                (const struct sockaddr*)&client_address, client_len);

    if (send_result == -1) {
        perror("Error sending ACK.");
        close(sockfd);
        exit(EXIT_FAILURE);
    }

    return bytes_received;
}

void save_file(const char *contents, size_t contents_size) {
    FILE *file = fopen("test.txt", "wb");

    if (file == NULL) {
        perror("Error saving file.");
        exit(EXIT_FAILURE);
    }

    if (fwrite(contents, 1, contents_size, file) != contents_size) {
        perror("Error writing file.");
        fclose(file);
        exit(EXIT_FAILURE);
    }

    fclose(file);
    return;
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
    printf("Server connected.\n");

    // Recebe arquivo do cliente
    char file[MAX_UDP_PAYLOAD];
    ssize_t file_size = receive_file_and_ack(socketfd, file, sizeof(file));

    // Salva arquivo
    save_file(file, (size_t)file_size);

    close(socketfd);
    return 0;
}
