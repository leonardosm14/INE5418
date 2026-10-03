"""
Funções e constantes compartilhadas pelos testes do cliente/servidor UDP.
"""

from __future__ import annotations

import hashlib
import re
import subprocess
import tempfile
import time
from contextlib import contextmanager
from pathlib import Path
from typing import Iterator

ROOT = Path(__file__).resolve().parent.parent
BACKEND = ROOT / "source" / "backend"
EXECUTABLES = BACKEND / "executables"
UTILS_HEADER = BACKEND / "utils" / "utils.h"
FILES_DIR = ROOT / "files"
SERVER_FILES_DIR = ROOT / "server_files"
TMP_DIR = Path(tempfile.gettempdir())
SERVER_STARTUP_DELAY_SEC = 0.5


def compile_source(source: Path, output: Path) -> None:
    subprocess.run(
        ["gcc", "-Wall", "-Wextra", "-pthread", str(source), "-o", str(output)],
        check=True,
    )


def compile_all() -> None:
    compile_source(BACKEND / "server.c", EXECUTABLES / "server")
    compile_source(BACKEND / "client.c", EXECUTABLES / "client")


def read_worker_count(utils_header: Path = UTILS_HEADER) -> int:
    match = re.search(r"#define\s+NUM_WORKER_THREADS\s+(\d+)", utils_header.read_text())
    if match is None:
        raise RuntimeError(f"NUM_WORKER_THREADS não encontrado em {utils_header}")
    return int(match.group(1))


def start_server(executable: Path = EXECUTABLES / "server") -> subprocess.Popen:
    process = subprocess.Popen([str(executable)], cwd=BACKEND)
    time.sleep(SERVER_STARTUP_DELAY_SEC)  # dá tempo do bind acontecer antes dos clientes
    return process


def stop_server(process: subprocess.Popen) -> None:
    process.terminate()
    process.wait(timeout=5)


@contextmanager
def running_server(executable: Path = EXECUTABLES / "server") -> Iterator[subprocess.Popen]:
    process = start_server(executable)
    try:
        yield process
    finally:
        stop_server(process)


def run_client(executable: Path, server_ip: str, file_path: Path) -> int:
    return subprocess.run([str(executable), server_ip, str(file_path)], cwd=BACKEND).returncode


def run_clients(executable: Path, server_ip: str, file_path: Path, count: int) -> list[int]:
    processes = [
        subprocess.Popen([str(executable), server_ip, str(file_path)], cwd=BACKEND)
        for _ in range(count)
    ]
    return [process.wait() for process in processes]


def hash_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as file:
        for chunk in iter(lambda: file.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def indexed_filename(filename: str, index: int) -> str:
    """Replica o esquema de colisão do servidor: insere "(n)" antes da extensão."""
    stem, dot, extension = filename.rpartition(".")
    if dot:
        return f"{stem}({index}).{extension}"
    return f"{filename}({index})"


def create_large_file(path: Path, size: str = "1G") -> None:
    """Cria um arquivo esparso de `size` sem ocupar espaço em disco real nem o repositório."""
    subprocess.run(["truncate", "-s", size, str(path)], check=True)
