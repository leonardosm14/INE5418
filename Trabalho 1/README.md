# Trabalho 1 - Transferência de Arquivos Distribuída

**Aluno**: Leonardo de Sousa Marques

Este trabalho apresenta um serviço de transferência de arquivos via UDP com o protocolo *Stop-and-Wait*, composto por três programas independentes: cliente, servidor de upload e servidor web.

- O **cliente** lê um arquivo local, calcula seu checksum (CRC32) e o envia ao servidor de upload em frames de até 32 KB, aguardando confirmação (ACK) de cada um antes de enviar o próximo.

- O **servidor de upload** recebe conexões de múltiplos clientes simultaneamente (pool de threads), valida cada frame recebido e grava o arquivo em disco. Caso o cliente seja interrompido no meio de uma transferência, uma nova tentativa retoma a partir do último frame confirmado, em vez de reiniciar do zero.

- O **servidor web** expõe uma API REST (`GET /files`) que lista os arquivos presentes no diretório do servidor de upload, indicando se cada um está disponível ou ainda em transferência, além de uma página HTML simples para visualizar/baixar os arquivos.

## Compilação

### Cliente e servidor de upload (C)

```bash
cd "source/backend"
gcc client.c -o client
gcc -pthread server.c -o server
```

## Execução

### Servidor de upload

```bash
cd "source/backend"
./server [porta] [diretório]
```

- `porta` (opcional): porta UDP para escutar. Padrão: `1100`.
- `diretório` (opcional): pasta onde os arquivos recebidos são salvos. Padrão:
  `../../server_files/`.

### Cliente

```bash
cd "source/backend"
./client <endereço IP do servidor> <caminho do arquivo> [porta]
```

- `porta` (opcional): deve ser a mesma porta configurada no servidor. Padrão: `1100`.

Exemplo:

```bash
./client "127.0.0.1" "/caminho/para/arquivo"
```

O repositório oferece alguns arquivos de teste, presentes na pasta `files`:

```bash
./client "127.0.0.1" "../../files/cat.jpg"
```

### Servidor web

```bash
cd "source/frontend"
pip3 install -r requirements.txt # Instala o Flask
python3 app.py <diretório de arquivos>
```

Exemplo (apontando para a pasta usada pelo servidor de upload):

```bash
python3 app.py "../../server_files/"
```

O servidor web fica disponível em `http://localhost:5000/` (listagem em HTML) e
`http://localhost:5000/files` (listagem em JSON).

## Testes

Testes automatizados (Python) estão em `tests/`. Cada teste compila o cliente e o
servidor, sobe um servidor de upload local e executa o cenário descrito, verificando o resultado (código de saída e/ou checksum do arquivo recebido).

- **`simple_transfer.py`**: transfere um arquivo do cliente para o servidor e confere se o arquivo final no servidor é idêntico (mesmo hash) ao arquivo original.
- **`duplicate_filename.py`**: envia dois arquivos com o mesmo nome e confere que o servidor não sobrescreve o primeiro, salvando o segundo com um nome alternativo.
- **`resume_transfer.py`**: inicia o envio de um arquivo, interrompe o cliente no meio da transferência e dispara uma nova tentativa, verificando que a retransmissão continua a partir do último frame confirmado (sem reiniciar do zero) e que o arquivo final resultante é idêntico ao original.

Para rodar esses três testes:

```bash
cd tests
make
```

### Teste de estresse

Há também um teste de estresse, `stress.py`, que sobe `N+1` clientes simultâneos
(onde `N` é o número de worker threads do servidor, `NUM_WORKER_THREADS` em
`source/backend/utils/utils.h`) transferindo arquivos de 1 GiB cada, para verificar o comportamento do pool de threads sob concorrência (as `N` primeiras transferências devem completar com sucesso em paralelo, enquanto a excedente é descartada por falta de workers livres). Ele **não está incluído no `make`** por ser bem mais demorado e exigir mais recursos (disco e tempo) que os demais — pode ser executado manualmente com:

```bash
cd tests
python3 stress.py
```

## Documentação

O relatório detalhado referente ao trabalho está presente em `docs/relatorio.pdf`. Os arquivos em formato `.typ` utilizados para sua compilação e imagens utilizadas também estão disponíveis.