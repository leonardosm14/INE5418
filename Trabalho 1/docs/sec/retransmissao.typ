= Retransmissão, Garantia de Entrega e Concorrência

== Retransmissão e garantia de entrega

Como descrito na seção anterior, o protocolo opera sob a lógica Stop-and-Wait @geeksforgeeks_stop_wait_arq: o cliente envia um quadro por vez e aguarda, por até `ACK_TIMEOUT` (5 segundos), a confirmação (ACK) correspondente do servidor antes de enviar o próximo. Caso o tempo limite expire, ou o servidor responda com um ACK negativo (`status = 0`, indicando quadro corrompido ou fora de ordem), o cliente retransmite o mesmo quadro, até um limite de `MAX_RETRIES` (3) tentativas, encerrando a transferência com erro caso o limite seja atingido.

A validação de integridade ocorre em duas camadas: cada quadro carrega um checksum CRC32 do seu próprio conteúdo, verificado pelo servidor antes de gravá-lo em disco; e o arquivo como um todo carrega um checksum CRC32 calculado sobre todos os seus bytes, enviado previamente na estrutura `FileInfo` e conferido pelo servidor ao final da recepção do último quadro. Isso garante que, mesmo que todos os quadros individuais sejam validados, uma eventual inconsistência na montagem do arquivo final ainda seja detectada.

Para lidar com a perda do próprio ACK (e não do quadro), o servidor mantém em memória o último ACK enviado. Se o mesmo número de quadro for recebido novamente, o servidor entende que o cliente não recebeu a confirmação anterior, reenvia o ACK já calculado, sem gravar o conteúdo duas vezes no arquivo -- evitando duplicação de dados.

Em caso de interrupção do processo cliente (encerramento abrupto, falha de rede prolongada, etc.), a retomada é possível porque o servidor nunca grava diretamente no arquivo final: enquanto a transferência está em andamento, os dados são persistidos em um arquivo de staging, nomeado com o prefixo `.partial_` seguido do nome original. Ao reiniciar o envio do mesmo arquivo, o cliente recalcula a `FileInfo` normalmente e a reenvia; o servidor, por sua vez, verifica se já existe um `.partial_<nome>` em disco e, a partir do seu tamanho, calcula quantos quadros já foram persistidos com sucesso (`last_successful_frame`). O servidor responde o ACK inicial informando esse índice, e o cliente passa a enviar apenas os quadros restantes, a partir dali. Somente quando todos os quadros são recebidos e o checksum do arquivo completo confere, o arquivo de staging é renomeado para seu destino final -- de forma que um arquivo corrompido ou incompleto nunca fica visível com o nome definitivo, e a retomada nunca duplica os bytes já gravados.

#figure(
  ```
Cliente                                     Servidor
  |---- FileInfo (nome, nFrames, csum) -------->|
  |<----------------- ACK(frame 0) -------------|
  |---- Frame 0 ------------------------------->|
  |<----------------- ACK(frame 0) -------------|
  |---- Frame 1 ------------------------------->|
  |              X  (pacote perdido)            |
  |            --- timeout (5s) ---             |
  |---- Frame 1 (retransmissão) --------------->|
  |<----------------- ACK(frame 1) -------------|
  |---- Frame 2 ------------------------------->|
  X   processo cliente encerra (crash)          |
   .
   . (usuário reinicia o cliente, mesmo arquivo)
   .
  |---- FileInfo (nome, nFrames, csum) -------->|
  |             servidor encontra               |
  |             .partial_<nome> com 2 frames    |
  |<--------- ACK(frame = 2, retomar aqui) -----|
  |---- Frame 2 (a partir da retomada) -------->|
  |<----------------- ACK(frame 2) -------------|
  |                   ...                       |
  |---- Frame N-1 (último) -------------------->|
  |<----- ACK(frame N-1, csum do arquivo) ------|
  |        servidor salva arquivo final         |
  ```,
  kind: "image",
  supplement: "Figura",
  caption: [Retransmissão de quadro perdido e retomada após falha do cliente],
) <retransmissao_falha>

A @retransmissao_falha ilustra o caso de uso descrito: o quadro 1 é perdido na rede e retransmitido após o timeout; em seguida, o processo cliente é encerrado antes de concluir o envio do quadro 2. Ao ser reiniciado pelo usuário, o cliente reenvia apenas a `FileInfo`, e o servidor -- com base no arquivo de staging já existente -- orienta a retomada a partir do quadro 2, sem repetir os quadros 0 e 1 já confirmados.

== Transmissão por clientes concorrentes

O servidor é single-processo, porém multi-thread: uma thread principal (dispatcher) concentra o `recvfrom` do socket UDP e distribui os pacotes recebidos para um pool fixo de `NUM_WORKER_THREADS` (4) threads trabalhadoras, cada uma responsável por, no máximo, uma sessão de transferência por vez.

A identificação da sessão é feita pelo par IP/porta de origem do pacote (`find_active_slot`). Quando chega um pacote de um endereço ainda não conhecido, e cujo tamanho corresponde a uma `FileInfo`, o dispatcher aloca uma vaga livre no pool (`find_free_slot`), cria uma thread dedicada para aquele cliente e passa a encaminhar os pacotes seguintes dessa origem para a fila de pacotes dessa thread (`Queue`, protegida por mutex e variável de condição). Dessa forma, cada cliente concorrente é atendido por uma thread e um arquivo de staging próprios, sem interferência entre transferências simultâneas. Se todas as vagas do pool estiverem ocupadas, novas sessões são recusadas até que uma thread libere seu slot.

Como múltiplos clientes podem enviar arquivos com o mesmo nome, o servidor evita sobrescrita ao finalizar a transferência: `build_unique_destination_path` verifica se já existe um arquivo com aquele nome no diretório final e, em caso de colisão, insere um sufixo numérico (e.g. `arquivo(1).txt`) antes de mover o arquivo de staging para seu destino definitivo.

#figure(
  ```
Cliente A           Servidor (dispatcher)            Cliente B
   |---- FileInfo A ------->|                                |
   |                  cria Worker 1 (fila A)                 |
   |<------- ACK ---------- |                                |
   |                        |<--------- FileInfo B ----------|
   |                  cria Worker 2 (fila B)                 |
   |                        |----------- ACK --------------->|
   |---- Frame 0 A -------->|                                |
   | enfileira em fila A    |                                |
   |                        |<---------- Frame 0 B ----------|
   |                        | enfileira em fila B            |
   |             Worker 1 grava .partial_A (fila A)          |
   |             Worker 2 grava .partial_B (fila B)          |
   |<------- ACK 0 A -------|----------- ACK 0 B ----------->|
   |                        |                                |
   |         ... segue independente até o fim ...            |
  ```,
  kind: "image",
  supplement: "Figura",
  caption: [Duas transferências concorrentes atendidas por threads e filas independentes],
) <concorrencia>

A @concorrencia mostra dois clientes enviando arquivos ao mesmo tempo: o dispatcher cria uma thread e uma fila para cada sessão assim que recebe a respectiva `FileInfo`, e cada worker processa sua fila de forma independente, sem bloquear ou aguardar a outra sessão.