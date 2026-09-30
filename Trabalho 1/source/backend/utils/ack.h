/**
 * @file ack.h
 * @author Leonardo Marques
 * @brief Ack - estrutura da mensagem de acknowledgment de um pacote (frame)
 * @date 05-10-2026
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include <stdio.h>

#ifndef BACKEND_ACK_H_
#define BACKEND_ACK_H_

#define ACK_TIMEOUT 5  // Timeout após envio do pacote de 5s para receber ACK

typedef struct {
    int frame_number;
    int status;
    unsigned int frame_checksum;
    unsigned int file_checksum;
} Ack;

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


#endif  // BACKEND_ACK_H_
