"""
Teste de estresse: sobe N+1 arquivos de 1 GiB simultaneamente, onde N é o
número de worker threads do servidor (NUM_WORKER_THREADS em utils/utils.h).

Comportamento esperado:
    - As N primeiras transferências completam com sucesso em paralelo;
    - A (N+1)-ésima é descartada pelo dispatcher (todos os workers ocupados)
      e falha após esgotar suas tentativas de reenvio, a menos que algum
      worker libere a vaga a tempo.
"""

from __future__ import annotations

import sys

from utils import EXECUTABLES, TMP_DIR, compile_all, create_large_file, read_worker_count, run_clients, running_server

TEST_FILE = TMP_DIR / "arquivo_1gb.bin"

def main() -> int:
    create_large_file(TEST_FILE, "1G")
    try:
        compile_all()

        num_workers = read_worker_count()
        num_clients = num_workers + 1
        print(f"Disparando {num_clients} clientes contra um pool de {num_workers} workers...")

        with running_server():
            exit_codes = run_clients(EXECUTABLES / "client", "127.0.0.1", TEST_FILE, num_clients)
    finally:
        TEST_FILE.unlink(missing_ok=True)

    successes = sum(1 for code in exit_codes if code == 0)
    print(f"{successes}/{num_clients} transferências concluídas com sucesso.")

    if successes < num_workers:
        print(f"FALHA: esperava ao menos {num_workers} transferências bem-sucedidas.", file=sys.stderr)
        return 1

    print("OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())