/**
 * @file crc32.h
 * @author Leonardo Marques
 * @brief CRC32 - modelo criptográfico para verificação de checksum
 * @date 05-10-2026
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include <stdio.h>
#include <stdlib.h>

#ifndef BACKEND_CRC32_H_
#define BCRC32END_ACK_H_

// Atualiza o checksum CRC32 com um bloco de dados
// Ref: https://wiki.osdev.org/CRC32
static unsigned int crc32_update(unsigned int crc32, const unsigned char *data, int length) {
    crc32 = ~crc32;

    for (int i = 0; i < length; ++i) {
        crc32 ^= data[i];
        for (int bit = 0; bit < 8; ++bit) {
            if ((crc32 & 1) != 0) {
                crc32 = (crc32 >> 1) ^ 0xedb88320U;
            } else {
                crc32 >>= 1;
            }
        }
    }
    // return(crc32 ^ 0xffffffff);
    return ~crc32;
}

// Computa o checksum CRC32 de um arquivo inteiro
static unsigned int compute_crc32_from_file(FILE *file) {
    unsigned char buffer[4096];
    off_t current_position = ftello(file);
    unsigned int crc32 = 0;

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

#endif  // BACKEND_CRC32_H_
