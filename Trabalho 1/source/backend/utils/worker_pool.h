/**
 * @file worker_pool.h
 * @author Leonardo Marques
 * @brief Pool de threads do servidor - estruturas e fila de pacotes por sessão de cliente
 * @date 05-10-2026
 * 
 * @copyright Copyright (c) 2026
 * 
 */

#include <stdbool.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/types.h>

#include "utils.h"

#ifndef BACKEND_WORKER_POOL_H_
#define BACKEND_WORKER_POOL_H_

#define SESSION_QUEUE_CAPACITY 16  // Pacotes enfileirados por sessão antes do worker processá-los

// Pacote repassado do dispatcher (thread principal) para a thread worker de uma sessão
typedef union {
    FileInfo file_info;
    Frame frame;
} Packet;

// Fila circular thread-safe de pacotes de uma sessão
typedef struct {
    Packet items[SESSION_QUEUE_CAPACITY];
    int head;
    int tail;
    int count;
    pthread_mutex_t mutex;
    pthread_cond_t not_empty;
} Queue;

// Representa uma sessão de transferência atendida por uma thread do pool
typedef struct {
    int id;
    bool in_use;
    int sockfd;
    struct sockaddr_in client_address;
    socklen_t client_len;
    Queue queue;
    pthread_t thread;
} WorkerSlot;

static WorkerSlot g_workers[NUM_WORKER_THREADS];
static pthread_mutex_t g_workers_mutex = PTHREAD_MUTEX_INITIALIZER;

static void queue_init(Queue *queue) {
    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
    pthread_mutex_init(&queue->mutex, NULL);
    pthread_cond_init(&queue->not_empty, NULL);
}

// Insere um pacote na fila da sessão; descarta o pacote se a fila estiver cheia
static void queue_push(Queue *queue, const Packet *packet) {
    pthread_mutex_lock(&queue->mutex);

    if (queue->count < SESSION_QUEUE_CAPACITY) {
        queue->items[queue->tail] = *packet;
        queue->tail = (queue->tail + 1) % SESSION_QUEUE_CAPACITY;
        ++queue->count;
        pthread_cond_signal(&queue->not_empty);
    }

    pthread_mutex_unlock(&queue->mutex);
}

// Descarta quaisquer pacotes remanescentes de uma sessão anterior
static void queue_clear(Queue *queue) {
    pthread_mutex_lock(&queue->mutex);
    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
    pthread_mutex_unlock(&queue->mutex);
}

// Retira (bloqueando, com timeout) o próximo pacote da fila da sessão;
// retorna false se nenhum pacote chegar dentro de timeout_sec (sessão abandonada)
static bool queue_pop(Queue *queue, Packet *packet, int timeout_sec) {
    struct timespec deadline;
    clock_gettime(CLOCK_REALTIME, &deadline);
    deadline.tv_sec += timeout_sec;

    pthread_mutex_lock(&queue->mutex);

    while (queue->count == 0) {
        if (pthread_cond_timedwait(&queue->not_empty, &queue->mutex, &deadline) == ETIMEDOUT) {
            pthread_mutex_unlock(&queue->mutex);
            return false;
        }
    }

    *packet = queue->items[queue->head];
    queue->head = (queue->head + 1) % SESSION_QUEUE_CAPACITY;
    --queue->count;

    pthread_mutex_unlock(&queue->mutex);
    return true;
}

static bool addresses_match(const struct sockaddr_in *a, const struct sockaddr_in *b) {
    return a->sin_addr.s_addr == b->sin_addr.s_addr && a->sin_port == b->sin_port;
}

// Procura a sessão ativa correspondente ao endereço do cliente
static int find_active_slot(const struct sockaddr_in *client_address) {
    for (int i = 0; i < NUM_WORKER_THREADS; ++i) {
        if (g_workers[i].in_use && addresses_match(&g_workers[i].client_address, client_address)) {
            return i;
        }
    }
    return -1;
}

// Procura uma vaga livre no pool para atender uma nova sessão
static int find_free_slot(void) {
    for (int i = 0; i < NUM_WORKER_THREADS; ++i) {
        if (!g_workers[i].in_use) {
            return i;
        }
    }
    return -1;
}

#endif  // BACKEND_WORKER_POOL_H_
