"""
Teste de colisão de nome: envia o mesmo arquivo três vezes e confere que cada
cópia extra é salva com sufixo "(n)" crescente, sem sobrescrever as anteriores.
"""

from __future__ import annotations
import sys

from utils import *

TEST_FILE = FILES_DIR / "abc.txt"
NUM_SENDS = 3


def main() -> int:
    if not TEST_FILE.is_file():
        print(f"Arquivo de teste não encontrado: {TEST_FILE}", file=sys.stderr)
        return 1

    destinations = [SERVER_FILES_DIR / TEST_FILE.name] + [
        SERVER_FILES_DIR / indexed_filename(TEST_FILE.name, index) for index in range(1, NUM_SENDS)
    ]
    for destination in destinations:
        destination.unlink(missing_ok=True)

    compile_all()

    with running_server():
        exit_codes = [run_client(EXECUTABLES / "client", "127.0.0.1", TEST_FILE) for _ in range(NUM_SENDS)]

    if any(code != 0 for code in exit_codes):
        print("FALHA: algum cliente terminou com erro.", file=sys.stderr)
        return 1

    for destination in destinations:
        if not destination.is_file():
            print(f"FALHA: esperava um arquivo distinto em {destination}.", file=sys.stderr)
            return 1
        if hash_file(destination) != hash_file(TEST_FILE):
            print(f"FALHA: conteúdo de {destination} difere do original.", file=sys.stderr)
            return 1

    print("OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
