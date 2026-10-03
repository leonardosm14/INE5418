= Testes

Os cenários descritos acima são validados por testes automatizados em Python, na pasta `tests/`. Cada teste compila o cliente e o servidor, sobe um servidor de upload local e executa o cenário descrito, verificando o resultado (código de saída e/ou checksum do arquivo recebido):

- `simple_transfer.py`: transfere um arquivo do cliente para o servidor e confere se o arquivo final é idêntico (mesmo hash) ao original;
- `duplicate_filename.py`: envia dois arquivos com o mesmo nome e confere que o servidor não sobrescreve o primeiro, salvando o segundo com um nome alternativo (@concorrencia);
- `resume_transfer.py`: inicia o envio de um arquivo, interrompe o cliente no meio da transferência e dispara uma nova tentativa, verificando que a retomada continua a partir do último frame confirmado (sem reiniciar do zero) e que o arquivo final é idêntico ao original (@retransmissao_falha).

Esses três testes são executados em conjunto com `make` dentro de `tests/`. Há ainda um teste de estresse, `stress.py`, que sobe `N + 1` clientes simultâneos (onde `N` é `NUM_WORKER_THREADS`) transferindo arquivos de 1 GiB cada, verificando que as `N` primeiras transferências completam com sucesso em paralelo, enquanto a excedente é descartada por falta de workers livres. Por ser mais demorado e exigir mais recursos de disco, esse teste não é incluído no `make`, sendo executado manualmente com `python3 stress.py`.

