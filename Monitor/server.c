/**
 * @file server.c
 * @author Leonardo Marques
 * @brief Monitor UDP Server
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

#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/select.h>

// Definitions
#include "defs.h"

// Server logic
int main() {
    int server_sockfd;
    int random;
    int measurements_last_second = 0;
    long long total_measurements = 0;
    long long total_sum = 0;

    struct sockaddr_in server_address, client_address;

    // Creates socket, attributes to a file descriptor
    server_sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    // Check if there was any error
    if (server_sockfd < 0) {
        printf("UDP Socket creation error: %s", strerror(errno));
        return -1;
    }

    server_address.sin_family = AF_INET;
    server_address.sin_addr.s_addr = htonl(INADDR_ANY);
    server_address.sin_port = htons(PORT);

    // Binds the socket
    if (bind(server_sockfd, (struct sockaddr *)&server_address,
             sizeof(server_address)) < 0) {
        printf("UDP socket bind error: %s\n", strerror(errno));
        close(server_sockfd);
        return -1;
    }

    printf("server waiting\n");
    while(1) {
        fd_set readfds;
        struct timeval timeout = {SERVER_SLEEP, 0};

        FD_ZERO(&readfds);
        FD_SET(server_sockfd, &readfds);

        int ready = select(server_sockfd + 1, &readfds, NULL, NULL, &timeout);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            printf("Error waiting for datagrams: %s\n", strerror(errno));
            break;
        }

        if (ready == 0) {
            double average = total_measurements == 0
                                 ? 0.0
                                 : (double)total_sum / total_measurements;
            printf("Measurements in the last second: %d; average: %.2f\n",
                   measurements_last_second, average);
            measurements_last_second = 0;
            continue;
        }

        socklen_t client_len = sizeof(client_address);
        int n = recvfrom(server_sockfd, &random, sizeof(random), 0,
                         (struct sockaddr*)&client_address, &client_len);
        if (n == sizeof(random)) {
            measurements_last_second++;
            total_measurements++;
            total_sum += random;
        }
    }

    close(server_sockfd);

    return 0;
}
