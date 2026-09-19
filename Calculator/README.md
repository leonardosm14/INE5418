## Calculator Server

1. Compile the code for both client and server with GCC:

```sh
gcc server.c -o server
gcc client.c -o client
```

2. Start both of them on different terminal windows:

```sh
./server
./client
```

3. On the client side, the terminal will request for an integer for the operation, where:

- 0 = ADD
- 1 = SUBTRACT
- 2 = MULTIPLY
- 3 = DIVIDE

After that, the client must provide two double values.