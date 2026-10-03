= Arquiteturas

Os requisitos propostos no enunciado são trabalhados especificamente nas pastas `source/backend` e `source/api`, que tratam das implementações do cliente e servidor para transferência de arquivos, e do servidor web para visualização de dados e seus status, respectivamente.

O backend é implementado na linguagem C, e faz uso de Berkeley sockets para transmissão UDP (User Datagram Protocol). O cliente e o servidor atuam sob uma lógica de transmissão Stop-and-Wait @geeksforgeeks_stop_wait_arq. Ou seja, o arquivo enviado pelo `client` é fragmentado em frames (quadros) de até 32 KiB (32768 B) -- caso o arquivo a ser enviado tenha tamanho inferior a esse limite, ele é encaminhado em um único frame. A fórmula que define o cálculo do número de frames é dada pela @num_frames. O tamanho máximo do arquivo que o cliente pode carregar para o servidor é 1 GiB.

#math.equation(
  block: true,
  $"N_FRAMES" = ceil("TAMANHO_ARQUIVO" / 32768)$
) <num_frames>

Antes de iniciar o envio do frame de fato, o cliente envia ao servidor os dados que ele deve esperar em relação ao arquivo, através da estrutura `FileInfo`, composta pelo nome do arquivo, número de frames, tamanho e checksum completo. Com isso, o servidor pode realizar o controle da transmissão. Em sequência, enviamos os quadros no formato da struct `Frame`, que contém seu identificador, tamanho, conteúdo (isto é, a sequência binária) e checksum. No recebimento das informações do arquivo e de cada frame, o servidor retorna um sinal de recebimento (ACK), através da struct `Ack`, confirmando o número do frame e seu checksum (ou sinalizando falha, através do campo `status`, quando o quadro recebido é inválido ou está fora de ordem). O checksum utilizado, tanto por frame quanto pelo arquivo completo, é calculado com o algoritmo CRC32.

== Compilação e execução

O cliente e o servidor de upload, por serem escritos em C, são compilados diretamente com `gcc` a partir de `source/backend`, sem dependências externas:

#figure(
  ```bash
cd source/backend
gcc client.c -o client
gcc -pthread server.c -o server
  ```,
  kind: "code",
  supplement: "Código",
  caption: [Compilação do cliente e do servidor de upload],
)

O servidor é executado informando, opcionalmente, a porta UDP e o diretório onde os arquivos recebidos serão salvos (`./server [porta] [diretório]`, com padrões `1100` e `../../server_files/`); o cliente é executado informando o endereço IP do servidor, o caminho do arquivo a enviar e, opcionalmente, a porta (`./client <IP> <arquivo> [porta]`).

== Servidor web

O servidor web, implementado em Python com o framework Flask em `source/api/app.py`, recebe como argumento o diretório de arquivos a observar (o mesmo utilizado pelo servidor de upload) e expõe o endpoint `GET /files`, que retorna em JSON a listagem de arquivos presentes nesse diretório, junto de seu status de transferência. Esse status é inferido a partir do próprio nome do arquivo em disco: enquanto a transferência não é concluída, o arquivo existe apenas como staging com o prefixo `.partial_` (conforme descrito na próxima seção), e é esse prefixo que o servidor web usa para reportar o status `em transferencia`; do contrário, o arquivo é reportado como `disponivel`. Além da API, o servidor web também disponibiliza uma página HTML (`/`) para visualizar a listagem, e rotas auxiliares (`/download/<arquivo>` e `/view/<arquivo>`) para baixar ou visualizar um arquivo já disponível.

#figure(
  ```bash
cd source/api
pip3 install -r requirements.txt
python3 app.py <diretório de arquivos>
  ```,
  kind: "code",
  supplement: "Código",
  caption: [Instalação de dependências e execução do servidor web],
)

Por padrão, o servidor web fica disponível em `http://localhost:5000/`, e a listagem em JSON em `http://localhost:5000/files`.

