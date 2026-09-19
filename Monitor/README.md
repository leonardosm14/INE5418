## Monitor UDP Server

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

3. The server will start to print the average of the values received in the last second. Each time a client is initialized, it sends 100 random numbers.