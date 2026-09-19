/**
 * @brief TCP socket definitions
 * 
 */

#ifndef ECHO_DEFS_H_
#define ECHO_DEFS_H_

#define IP "127.0.0.1"
#define PORT 1100
#define SIZE_MESSAGE 1024

typedef enum {
    ADD,
    SUBTRACT,
    MULTIPLY,
    DIVIDE
} Operation;

typedef struct {
    double a;
    double b;
    Operation operation;
} Calculator;

#endif  // ECHO_DEFS_H_
