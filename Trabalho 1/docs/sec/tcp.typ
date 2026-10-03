= Implementação sobre TCP

Caso a transferência de arquivos pudesse ser feita sobre TCP em vez de UDP, diversos pontos da implementação atual deixariam de ser responsabilidade da aplicação, já que o próprio protocolo garante entrega confiável e ordenada de dados:

- *Retransmissão e controle de ACK*: toda a lógica manual de Stop-and-Wait -- envio de um quadro por vez, timeout, reenvio em caso de perda e `MAX_RETRIES` -- seria eliminada, pois o TCP já garante entrega ordenada e confiável dos bytes enviados, retransmitindo segmentos perdidos internamente;
- *Checksum por quadro*: o CRC32 calculado a cada `Frame` para detectar corrupção não seria mais necessário no nível de aplicação, já que o TCP possui seu próprio checksum de segmento; poderíamos manter apenas o checksum do arquivo completo como validação de integridade de ponta a ponta;
- *Fragmentação manual em quadros de 32 KiB*: como o TCP expõe uma abstração de stream contínuo de bytes, não haveria necessidade de numerar e controlar quadros individualmente -- o envio poderia ser feito em blocos de leitura de 32 KiB (respeitando a mesma limitação de memória), sem a necessidade de um ACK por bloco;
- *Identificação de sessões concorrentes*: atualmente o servidor identifica cada cliente manualmente pelo par IP/porta de origem, distribuindo pacotes para filas de threads dedicadas. Com TCP, cada `accept()` já retorna um socket próprio por conexão, simplificando o despacho para o pool de threads (bastaria uma thread por conexão aceita, sem a fila de pacotes e o roteamento manual por endereço).

Por outro lado, alguns aspectos da solução não seriam simplificados pela troca de protocolo, pois são particularidades do enunciado do trabalho e não da camada de transporte, como a retomada de transferências interrompidas.