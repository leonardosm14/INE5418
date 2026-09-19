/**
 * @file server.c
 * @author Leonardo Marques
 * @brief Calculator TCP Server
 * @date 2026-09-18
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

// Perform operation (+, -, *, /)
void operation(const Calculator* calc, double* result) {
    switch (calc->operation) {
        case ADD:
            *result = calc->a + calc->b;
            return;
        case SUBTRACT:
            *result = calc->a - calc->b;
            return;
        case MULTIPLY:
            *result = calc->a * calc->b;
            return;
        case DIVIDE:
            *result = calc->a / calc->b;
            return;
        default:
            return;
    }
}

// Server logic
int main() {
    int server_sockfd, client_sockfd;
    int client_len;

    struct sockaddr_in server_address;
    struct sockaddr_in client_address;

    Calculator calculator;
    double result = 0.0;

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
    bind(server_sockfd, (struct sockaddr *)&server_address, sizeof(server_address));
    listen(server_sockfd, 5);

    while(1) {
        printf("server waiting\n");
        client_len = sizeof(client_address);
        client_sockfd = accept(server_sockfd,(struct sockaddr *)&client_address, &client_len);

        memset(&calculator, 0, sizeof(Calculator));
        read(client_sockfd, &calculator, sizeof(Calculator));

        operation(&calculator, &result);

        write(client_sockfd, &result, sizeof(result));
        close(client_sockfd);
    }
}
