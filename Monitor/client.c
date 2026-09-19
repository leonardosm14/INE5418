/**
 * @file client.c
 * @author Leonardo Marques
 * @brief Client connected to Monitor UDP server
 * @date 2026-09-19
 * 
 * @copyright Copyright (c) 2026
 * 
 */

// Includes
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>

#include <errno.h>
#include <string.h>

#include <arpa/inet.h>
#include <sys/socket.h>

// Definitions
#include "defs.h"

// Random number generator
int random_int(void) {
    // Generate random value between (MIN, MAX)
    int random = (rand() % (MAX - MIN + 1)) + MIN;
    return random;
}

// Client logic
int main() {
    int sockfd;
    struct sockaddr_in address;
    socklen_t len = sizeof(address);
    int random;

    // Seed the generator
    srand(time(NULL));

    // Creates socket, attributes to a file descriptor
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);

    // Check if there was any error
    if (sockfd < 0) {
        printf("UDP Socket creation error: %s", strerror(errno));
        return -1;
    }

    // UDP Socket configuration
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = inet_addr(IP);

    for (int i = 0; i < LOOP_MAX; ++i) {
        random = random_int();
        if (sendto(sockfd, &random, sizeof(random), MSG_CONFIRM,
                   (struct sockaddr*)&address, len) < 0) {
            printf("Error sending datagram: %s\n", strerror(errno));
            close(sockfd);
            return -1;
        }
        printf("Random value %d sent to server\n", random);
    }

    // Close connection
    close(sockfd);

    return 0;
}
