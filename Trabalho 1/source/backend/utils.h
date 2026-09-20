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
#include <stdio.h>

#ifndef BACKEND_UTILS_H_
#define BACKEND_UTILS_H_

#define PORT 1100
#define MAX_SIZE_FILE_BYTES (1024LL * 1024LL * 1024LL)  // 1GiB
#define MAX_UDP_PAYLOAD 65507U
#define ACK_TIMEOUT 5  // Timeout após envio do pacote de 5s para receber ACK

typedef struct {
    int number;
    int size;
    char* md5_hash;
} Frame;

typedef struct {
    char* name;
    int number_of_frames;
} File;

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
