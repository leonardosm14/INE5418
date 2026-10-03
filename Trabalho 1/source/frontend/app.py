import argparse
from pathlib import Path

from flask import Flask, abort, jsonify, render_template, send_from_directory

app = Flask(__name__)
PARTIAL_PREFIX = '.partial_'  # mesmo prefixo usado pelo backend C para arquivos em transferencia


# Retorna o status de transferencia de um arquivo
def get_file_status(file_path):
    if file_path.name.startswith(PARTIAL_PREFIX):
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
    return render_template('server.html', files=list_files())


@app.route('/files', methods=['GET'])
def get_files():
    return jsonify(list_files())


# Resolve um nome de arquivo disponivel (nao parcial) dentro do diretorio configurado
def resolve_available_file(filename):
    if filename.startswith(PARTIAL_PREFIX):
        abort(404)

    directory = app.config['FILES_DIRECTORY']
    file_path = directory / filename

    if not file_path.is_file():
        abort(404)

    return directory, filename


@app.route('/download/<path:filename>')
def download_file(filename):
    directory, filename = resolve_available_file(filename)
    return send_from_directory(directory, filename, as_attachment=True)


@app.route('/view/<path:filename>')
def view_file(filename):
    directory, filename = resolve_available_file(filename)
    return send_from_directory(directory, filename, as_attachment=False)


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

    configure_directory(args.directory)
    app.run(host='0.0.0.0', port=5000)
