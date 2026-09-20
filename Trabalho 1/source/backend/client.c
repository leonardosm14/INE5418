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
#include "utils.h"

// Abre arquivo a partir do caminho dado
FILE* open_file(const char* file_path) {
    FILE* file = fopen(file_path, "rb");

    if (file == NULL) {
        perror("Erro ao abrir arquivo.");
        exit(EXIT_FAILURE);
    }

    return file;
}

// Computa tamanho do arquivo
off_t get_file_size(FILE *file) {
    fseeko(file, 0, SEEK_END);
    off_t file_size = ftello(file);
    fseeko(file, 0, SEEK_SET);
    return file_size;
}

void send_file(FILE* file, off_t file_size, int sockfd, struct sockaddr_in address) {
    if (file_size > MAX_UDP_PAYLOAD) {
        fprintf(stderr, "File is too large for a single UDP packet.\n");
        fclose(file);
        exit(EXIT_FAILURE);
    }

    char *contents = malloc((size_t)file_size);
    if (contents == NULL && file_size > 0) {
        perror("Error allocating file buffer.");
        fclose(file);
        exit(EXIT_FAILURE);
    }

    size_t bytes_read = fread(contents, 1, (size_t)file_size, file);
    if (bytes_read != (size_t)file_size) {
        perror("Error reading file.");
        free(contents);
        fclose(file);
        exit(EXIT_FAILURE);
    }

    ssize_t bytes_sent = sendto(sockfd, contents, bytes_read,
                                MSG_CONFIRM, (struct sockaddr*)&address, sizeof(address));

    if (bytes_sent < 0 || (size_t)bytes_sent != bytes_read) {
        perror("Error sending UDP packet.");
        free(contents);
        fclose(file);
        exit(EXIT_FAILURE);
    }

    free(contents);
    printf("File sent with success.\n");
    return;
}

// Ponto de entrada
int main(int argc, char* argv[]) {
    // Programa recebe obrigatoriamente o endereço IP e caminho do arquivo para upload (argc=3)
    if (argc != 3) {
        fprintf(stderr, "Erro: Número de argumentos incorreto.\n");
        fprintf(stderr, "Exemplo de uso: %s <endereço IP> <caminho do arquivo>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    // Abre arquivo e verifica tamanho
    FILE* file = open_file(argv[2]);
    off_t file_size = get_file_size(file);

    if (file_size > MAX_SIZE_FILE_BYTES) {
        fprintf(stderr, "File size of %ld bytes exceeds 1 GiB.", file_size);
        fclose(file);
        exit(EXIT_FAILURE);
    }

    // Abre socket UDP e configura o cliente
    int sockfd = open_socket_udp();
    struct sockaddr_in address;

    char* ip_addr = argv[1];
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = inet_addr(ip_addr);

    send_file(file, file_size, sockfd, address);
    fclose(file);

    return 0;
}
