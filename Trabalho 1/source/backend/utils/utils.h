/**
 * @file utils.h
 * @author Leonardo Marques
 * @brief Arquivo de definições úteis para o client e servidor (backend)
 * @date 05-10-2026
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>

#ifndef BACKEND_UTILS_H_
#define BACKEND_UTILS_H_

#define MAX_SIZE_FILE_BYTES (1024LL * 1024LL * 1024LL)  // 1GiB
#define MAX_UDP_PAYLOAD 32768
#define MAX_FILENAME_SIZE 256
#define MAX_RETRIES 3
#define NUM_WORKER_THREADS 4  // Número de threads no pool do servidor
#define SESSION_IDLE_TIMEOUT_SEC 20  // Após esse tempo sem frames, o worker libera a sessão (> MAX_RETRIES * ACK_TIMEOUT do cliente)

// Podem ser sobrescritos
static int PORT = 1100;
static const char* SERVER_FOLDER = "../../server_files/";  // Path onde ficam os dados do servidor recebidos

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
} FileInfo;

// Auxiliar para extrair nome do arquivo
char* extract_filename(char argv_name[]) {
    char* pos = strrchr(argv_name, '/');

    if (pos == NULL) {
        return argv_name;
    }

    return pos + 1;
}

// Computa tamanho do arquivo
off_t get_file_size(FILE *file) {
    fseeko(file, 0, SEEK_END);
    off_t file_size = ftello(file);
    fseeko(file, 0, SEEK_SET);
    return file_size;
}

// Computa número de frames necessários para transmitir (arredondado para cima)
int get_num_of_frames(off_t file_size) {
    int num_frames = (file_size + MAX_UDP_PAYLOAD - 1) / MAX_UDP_PAYLOAD;
    return num_frames;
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

// Normaliza SERVER_FOLDER (garante '/' final, com ou sem barra passada pelo usuário) e
// cria o diretório e seus pais caso ainda não existam
void prepare_server_folder(const char *folder) {
    static char normalized_folder[PATH_MAX];
    size_t folder_len = strlen(folder);

    if (folder_len >= sizeof(normalized_folder) - 1) {
        fprintf(stderr, "Erro: Caminho da pasta de arquivos muito longo.\n");
        exit(EXIT_FAILURE);
    }

    snprintf(normalized_folder, sizeof(normalized_folder), "%s", folder);
    if (folder_len > 0 && normalized_folder[folder_len - 1] != '/') {
        normalized_folder[folder_len] = '/';
        normalized_folder[folder_len + 1] = '\0';
    }

    for (char *path_end = normalized_folder + 1; *path_end != '\0'; ++path_end) {
        if (*path_end != '/') {
            continue;
        }

        *path_end = '\0';
        if (mkdir(normalized_folder, 0755) != 0 && errno != EEXIST) {
            perror("Error creating output directory.");
            exit(EXIT_FAILURE);
        }
        *path_end = '/';
    }

    SERVER_FOLDER = normalized_folder;
}

#endif  // BACKEND_UTILS_H_
