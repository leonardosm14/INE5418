/**
 * @file crc32.h
 * @author Leonardo Marques
 * @brief Lógica para verificar retransmissão de arquivo com falha
 * @date 05-10-2026
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

#include "utils.h"
#include "crc32.h"

#ifndef BACKEND_RETRANSMISSION_H_
#define BACKEND_RETRANSMISSION_H_

#define SERVER_PATH_BUFFER_SIZE (MAX_FILENAME_SIZE + 256)

// Monta, em server_dir, o caminho completo do arquivo recebido
static void get_path_on_server(char file_path[], const char name[], const char* server_dir) {
    snprintf(file_path, SERVER_PATH_BUFFER_SIZE, "%s%s", server_dir, name);
}

// Nome usado para o arquivo em staging enquanto a transferência não termina;
// o prefixo evita que ele seja confundido com um arquivo já finalizado
static void get_partial_filename(char partial_name[], const char name[]) {
    snprintf(partial_name, SERVER_PATH_BUFFER_SIZE, ".partial_%s", name);
}

// Se o arquivo em disco já possui frames gravados de uma tentativa anterior,
// retorna o índice do próximo frame esperado, para a retransmissão continuar
// a partir dali em vez de reiniciar do zero
static int last_successful_frame(off_t expected_size, int expected_number_of_frames,
                                 const char *file_path) {
    FILE *f = fopen(file_path, "r");
    if (f == NULL) {
        return 0;
    }

    off_t existing_size = get_file_size(f);
    fclose(f);

    if (existing_size >= expected_size) {
        return expected_number_of_frames;
    }

    return get_num_of_frames(existing_size);
}

#endif  // BACKEND_RETRANSMISSION_H_
