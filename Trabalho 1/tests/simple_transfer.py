"""
Teste simples: um único cliente envia cat.jpg para o servidor e confere que
o arquivo chega intacto (mesmo hash do original).
"""

from __future__ import annotations
import sys

from utils import *

TEST_FILE = FILES_DIR / "cat.jpg"

def main() -> int:
    if not TEST_FILE.is_file():
        print(f"Arquivo de teste não encontrado: {TEST_FILE}", file=sys.stderr)
        return 1

    destination = SERVER_FILES_DIR / TEST_FILE.name
    destination.unlink(missing_ok=True)

    compile_all()

    with running_server():
        exit_code = run_client(EXECUTABLES / "client", "127.0.0.1", TEST_FILE)

    if exit_code != 0:
        print("FALHA: cliente terminou com erro.", file=sys.stderr)
        return 1

    if not destination.is_file():
        print(f"FALHA: arquivo não encontrado em {destination}.", file=sys.stderr)
        return 1

    if hash_file(TEST_FILE) != hash_file(destination):
        print("FALHA: conteúdo recebido difere do arquivo original.", file=sys.stderr)
        return 1

    print("OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
