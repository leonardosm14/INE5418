import argparse
from pathlib import Path

from flask import Flask, jsonify, render_template

app = Flask(__name__)
TRANSFER_SUFFIXES = {'.part', '.tmp', '.transfer'}


# Retorna o status de transferencia de um arquivo
def get_file_status(file_path):
    if file_path.suffix.lower() in TRANSFER_SUFFIXES:
        return 'em transferencia'
    return 'disponivel'


# Lista os arquivos disponiveis no diretorio configurado
def list_files():
    directory = app.config['FILES_DIRECTORY']
    files = []

    for file_path in sorted(directory.iterdir(), key=lambda path: path.name.lower()):
        if file_path.is_file():
            files.append({
                'name': file_path.name,
                'status': get_file_status(file_path),
            })

    return files


@app.route('/')
def index():
    return render_template('server.html')


@app.route('/files', methods=['GET'])
def get_files():
    return jsonify(list_files())


# Configura o diretorio recebido na inicializacao do servidor
def configure_directory(directory_path):
    directory = Path(directory_path).expanduser().resolve()

    if not directory.is_dir():
        raise ValueError(f'Diretorio invalido: {directory}')

    app.config['FILES_DIRECTORY'] = directory


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description='Servidor web de arquivos.')
    parser.add_argument('directory', help='Diretorio onde os arquivos estao armazenados')
    args = parser.parse_args()

    try:
        configure_directory(args.directory)
    except ValueError as error:
        parser.error(str(error))

    app.run(host='0.0.0.0', port=5000)