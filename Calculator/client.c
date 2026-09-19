/**
 * @file client.c
 * @author Leonardo Marques
 * @brief Client connected to Calculator TCP server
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

// Client logic
int main() {
    int sockfd;
    int len;
    struct sockaddr_in address;
    int connection_result;

    Calculator calculator;
    double result = 0.0;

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

    // Get data
    printf("Select your operation (0=add, 1=sub, 2=mult, 3=div): ");
    int op;
    scanf("%d", &op);
    calculator.operation = (Operation)op;

    printf("Enter the first value (double): ");
    scanf("%lf", &calculator.a);

    printf("Enter the second value (double): ");
    scanf("%lf", &calculator.b);

    // Send to server
    write(sockfd, &calculator, sizeof(Calculator));
    read(sockfd, &result, sizeof(result));
    printf("Operation Result: %lf\n", result);

    // Close connection
    close(sockfd);

    return 0;
}
