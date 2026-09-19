/**
 * @file client.c
 * @author Leonardo Marques
 * @brief Client connected to Echo TCP server - with multiple threads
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

// Definitions
#include "defs.h"

// Client logic
int main() {
    int sockfd;
    struct sockaddr_in address;
    int connection_result;
    char message[SIZE_MESSAGE];
    ssize_t bytes_read;

    // Creates socket, attributes to a file descriptor
    sockfd = socket(AF_INET, SOCK_STREAM, 0);

    // Check if there was any error
    if (sockfd < 0) {
        printf("Socket creation error: %s", strerror(errno));
        return -1;
    }

    // TCP Socket configuration
    address.sin_family = AF_INET;
    address.sin_port = htons(PORT);
    address.sin_addr.s_addr = inet_addr(IP);

    // Connect to server
    connection_result = connect(sockfd, (struct sockaddr *)&address, sizeof(address));

    // Check if there was any connection errors
    if (connection_result < 0) {
        printf("Connection error: %s", strerror(errno));
        return -2;
    }

    // Get user text to echo
    printf("Write your message (max 1024 chars): ");
    fgets(message, SIZE_MESSAGE, stdin);

    // Send to server and signal that no more data will be sent
    write(sockfd, message, strlen(message));
    shutdown(sockfd, SHUT_WR);

    printf("Server Echo: ");
    while ((bytes_read = read(sockfd, message, sizeof(message) - 1)) > 0) {
        message[bytes_read] = '\0';
        printf("%s", message);
    }
    printf("\n");

    // Close connection
    close(sockfd);

    return 0;
}
