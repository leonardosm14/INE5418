## Echo Server

1. Compile the code for both client and server with GCC:

```sh
gcc server.c -o server
gcc client.c -o client
```

2. Start the server:

```sh
./server
```

3. Start five or more clients (on different windows):

```sh
./client
```

4. Notice that since the number of threads is set to 4, once the fifth client is initialized, its echo will not return immediately because it must wait for one of the four threads to become free.