/**
 * @brief TCP socket definitions
 * 
 */

#ifndef CALCULATOR_DEFS_H_
#define CALCULATOR_DEFS_H_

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

#endif  // CALCULATOR_DEFS_H_
