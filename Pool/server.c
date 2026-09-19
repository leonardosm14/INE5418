/**
 * @file server.c
 * @author Leonardo Marques
 * @brief Echo TCP Server - with multiple threads
 * @date 2026-09-19
 * 
 * @copyright Copyright (c) 2026
 * 
 */

// Includes
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <errno.h>
#include <string.h>

#include <netinet/in.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <sys/socket.h>

#include <pthread.h>
#include <semaphore.h>

// Definitions
#include "defs.h"

// Threads
pthread_t threads[NUM_THREADS];
sem_t semaphore;
int client_queue[NUM_THREADS];
int queue_start;
int queue_end;
int queue_count;
pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t queue_not_empty = PTHREAD_COND_INITIALIZER;

void *echo(void *argument) {
    int client_sockfd;
    char message[SIZE_MESSAGE];
    ssize_t bytes_read;

    while (1) {
        pthread_mutex_lock(&queue_mutex);
        while (queue_count == 0) {
            pthread_cond_wait(&queue_not_empty, &queue_mutex);
        }

        client_sockfd = client_queue[queue_start];
        queue_start = (queue_start + 1) % NUM_THREADS;
        queue_count--;
        pthread_mutex_unlock(&queue_mutex);

        while ((bytes_read = read(client_sockfd, message, sizeof(message))) > 0) {
            ssize_t bytes_written = 0;

            while (bytes_written < bytes_read) {
                ssize_t result = write(client_sockfd, message + bytes_written,
                                       bytes_read - bytes_written);
                if (result < 0) {
                    break;
                }
                bytes_written += result;
            }
        }

        close(client_sockfd);
        sem_post(&semaphore);
    }
}

// Server logic
int main() {
    int server_sockfd, client_sockfd;
    socklen_t client_len;

    struct sockaddr_in server_address;
    struct sockaddr_in client_address;
    
    // Creates socket, attributes to a file descriptor
    server_sockfd = socket(AF_INET, SOCK_STREAM, 0);

    // Check if there was any error
    if (server_sockfd < 0) {
        printf("Socket creation error: %s", strerror(errno));
        return -1;
    }

    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = htonl(INADDR_ANY);
    server_address.sin_port = htons(PORT);

    // Binds the socket
    if (bind(server_sockfd, (struct sockaddr *)&server_address,
             sizeof(server_address)) < 0) {
        printf("Bind error: %s\n", strerror(errno));
        close(server_sockfd);
        return -1;
    }

    if (listen(server_sockfd, NUM_THREADS) < 0) {
        printf("Listen error: %s\n", strerror(errno));
        close(server_sockfd);
        return -1;
    }

    if (sem_init(&semaphore, 0, NUM_THREADS) != 0) {
        printf("Semaphore initialization error: %s\n", strerror(errno));
        close(server_sockfd);
        return -1;
    }

    for (int thread_index = 0; thread_index < NUM_THREADS; thread_index++) {
        if (pthread_create(&threads[thread_index], NULL, echo, NULL) != 0) {
            printf("Thread creation error\n");
            close(server_sockfd);
            return -1;
        }
    }

    while(1) {
        printf("server waiting\n");
        if (sem_wait(&semaphore) != 0) {
            printf("Semaphore wait error: %s\n", strerror(errno));
            continue;
        }

        client_len = sizeof(client_address);
        client_sockfd = accept(server_sockfd, (struct sockaddr *)&client_address,
                               &client_len);
        if (client_sockfd < 0) {
            printf("Accept error: %s\n", strerror(errno));
            sem_post(&semaphore);
            continue;
        }

        pthread_mutex_lock(&queue_mutex);
        client_queue[queue_end] = client_sockfd;
        queue_end = (queue_end + 1) % NUM_THREADS;
        queue_count++;
        pthread_cond_signal(&queue_not_empty);
        pthread_mutex_unlock(&queue_mutex);
    }
}
