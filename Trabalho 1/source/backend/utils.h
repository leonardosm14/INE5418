/**
 * @file utils.h
 * @author Leonardo Marques
 * @brief Arquivo de definições úteis para o client e servidor (backend)
 * @date 05-10-2026
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include <math.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>

#ifndef BACKEND_UTILS_H_
#define BACKEND_UTILS_H_

#define PORT 1100
#define MAX_SIZE_FILE_BYTES (1024LL * 1024LL * 1024LL)  // 1GiB
#define MAX_UDP_PAYLOAD 32768
#define MAX_FILENAME_SIZE 256
#define ACK_TIMEOUT 5  // Timeout após envio do pacote de 5s para receber ACK
#define MAX_RETRIES 3
#define SERVER_FOLDER "../../server_files/"  // Path onde ficam os dados do servidor recebidos

typedef struct {
    int number;
    int size;
    char content[MAX_UDP_PAYLOAD];
    unsigned int checksum;
} Frame;

typedef struct {
    char filename[MAX_FILENAME_SIZE];
    off_t size;
    unsigned int checksum;
    int number_of_frames;
} File;

typedef struct {
    int frame_number;
    int status;
    unsigned int frame_checksum;
    unsigned int file_checksum;
} Ack;

// Atualiza o checksum CRC32 com um bloco de dados
static unsigned int crc32_update(unsigned int crc32, const unsigned char *data, int length) {
    crc32 = ~crc32;

    for (int i = 0; i < length; ++i) {
        crc32 ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            if ((crc32 & 1U) != 0U) {
                crc32 = (crc32 >> 1U) ^ 0xedb88320U;
            } else {
                crc32 >>= 1U;
            }
        }
    }

    return ~crc32;
}

// Computa o checksum CRC32 de um buffer em memória
static unsigned int compute_crc32_from_buffer(const void *data, int length) {
    return crc32_update(0U, (const unsigned char *)data, length);
}

// Computa o checksum CRC32 de um arquivo inteiro
static unsigned int compute_crc32_from_file(FILE *file) {
    unsigned char buffer[4096];
    off_t current_position = ftello(file);
    unsigned int crc32 = 0U;

    if (current_position == (off_t)-1) {
        perror("Error reading file position.");
        exit(EXIT_FAILURE);
    }

    if (fseeko(file, 0, SEEK_SET) != 0) {
        perror("Error resetting file position.");
        exit(EXIT_FAILURE);
    }

    while (!feof(file)) {
        int bytes_read = fread(buffer, 1, sizeof(buffer), file);
        if (bytes_read > 0) {
            crc32 = crc32_update(crc32, buffer, bytes_read);
        }

        if (ferror(file)) {
            perror("Error reading file for checksum.");
            exit(EXIT_FAILURE);
        }
    }

    clearerr(file);
    if (fseeko(file, current_position, SEEK_SET) != 0) {
        perror("Error restoring file position.");
        exit(EXIT_FAILURE);
    }

    return crc32;
}

// Cria uma estrutura de ACK para resposta do protocolo
static Ack create_ack(int frame_number, int status, unsigned int frame_checksum,
                      unsigned int file_checksum) {
    Ack ack;
    ack.frame_number = frame_number;
    ack.status = status;
    ack.frame_checksum = frame_checksum;
    ack.file_checksum = file_checksum;
    return ack;
}

// Auxiliar para extrair nome do arquivo
char* extract_filename(char argv_name[]) {
    char* pos = strrchr(argv_name, '/');

    if (pos == NULL) {
        return argv_name;
    }

    return pos + 1;
}

// Cria socket e retorna file descriptor
int open_socket_udp(void) {
    int sockfd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (sockfd == -1) {
        perror("UDP Socket creation error.");
        exit(EXIT_FAILURE);
    }

    return sockfd;
}

#endif  // BACKEND_UTILS_H_
