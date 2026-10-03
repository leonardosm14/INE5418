"""
Teste de retomada: interrompe o cliente no meio do envio de um arquivo grande e
confere que uma segunda execução retoma a partir do frame onde parou (em vez de
reiniciar do zero), terminando com o arquivo final correto.
"""

from __future__ import annotations

import subprocess
import sys
import time
from pathlib import Path

from utils import BACKEND, EXECUTABLES, SERVER_FILES_DIR, TMP_DIR, compile_all, create_large_file, hash_file, running_server

TEST_FILE = TMP_DIR / "arquivo_resume.bin"
PARTIAL_FILE = SERVER_FILES_DIR / f".partial_{TEST_FILE.name}"
FINAL_FILE = SERVER_FILES_DIR / TEST_FILE.name
MAX_UDP_PAYLOAD = 32768
MIN_PARTIAL_FRAMES = 10
MIN_PARTIAL_BYTES = MIN_PARTIAL_FRAMES * MAX_UDP_PAYLOAD
WAIT_TIMEOUT_SEC = 20


def wait_for_partial_growth(path: Path, min_size: int, timeout: float) -> int:
    """Espera o arquivo parcial existir e atingir min_size bytes, confirmando que a
    transferência realmente começou antes de ser interrompida."""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if path.is_file() and path.stat().st_size >= min_size:
            return path.stat().st_size
        time.sleep(0.05)
    raise TimeoutError(f"Arquivo parcial {path} não atingiu {min_size} bytes a tempo.")


def main() -> int:
    create_large_file(TEST_FILE, "2M")
    FINAL_FILE.unlink(missing_ok=True)
    PARTIAL_FILE.unlink(missing_ok=True)

    try:
        compile_all()

        with running_server():
            print("Iniciando envio e interrompendo o cliente no meio da transferência...")
            process = subprocess.Popen(
                [str(EXECUTABLES / "client"), "127.0.0.1", str(TEST_FILE)], cwd=BACKEND
            )
            try:
                partial_size = wait_for_partial_growth(PARTIAL_FILE, MIN_PARTIAL_BYTES, WAIT_TIMEOUT_SEC)
            finally:
                process.kill()
                process.wait(timeout=5)

            if partial_size >= TEST_FILE.stat().st_size:
                print("FALHA: cliente terminou antes de ser interrompido.", file=sys.stderr)
                return 1

            time.sleep(WAIT_TIMEOUT_SEC) # Espera a worker liberar
            print(f"Transferência interrompida com {partial_size} bytes já recebidos. Retomando...")
            resume_code = subprocess.run(
                [str(EXECUTABLES / "client"), "127.0.0.1", str(TEST_FILE)], cwd=BACKEND
            ).returncode

        if resume_code != 0:
            print("FALHA: cliente retomado terminou com erro.", file=sys.stderr)
            return 1

        if PARTIAL_FILE.exists():
            print(f"FALHA: arquivo parcial {PARTIAL_FILE} não foi finalizado.", file=sys.stderr)
            return 1

        if not FINAL_FILE.is_file():
            print(f"FALHA: esperava arquivo final em {FINAL_FILE}.", file=sys.stderr)
            return 1

        if hash_file(FINAL_FILE) != hash_file(TEST_FILE):
            print("FALHA: conteúdo final difere do original.", file=sys.stderr)
            return 1
    finally:
        TEST_FILE.unlink(missing_ok=True)

    print("OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
