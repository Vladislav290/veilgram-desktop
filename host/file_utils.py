"""file_utils of exteraGram, for the desktop."""
import os

import host


def get_plugins_dir():
    return host.plugins_dir


def get_cache_dir():
    return ensure_dir_exists(os.path.join(host.plugins_dir, ".cache"))


def get_files_dir():
    return ensure_dir_exists(os.path.join(host.plugins_dir, ".files"))


get_images_dir = get_videos_dir = get_audios_dir = get_documents_dir = get_files_dir


def ensure_dir_exists(path):
    os.makedirs(path, exist_ok=True)
    return path


def list_dir(path, recursive=False, include_files=True, include_dirs=False, extensions=None):
    found = []
    for folder, dirs, files in os.walk(path):
        if include_dirs:
            found += [os.path.join(folder, d) for d in dirs]
        if include_files:
            found += [os.path.join(folder, f) for f in files
                      if not extensions or f.lower().endswith(tuple(extensions))]
        if not recursive:
            break
    return found


def read_file(path):
    with open(path, encoding="utf-8") as file:
        return file.read()


def write_file(path, content):
    ensure_dir_exists(os.path.dirname(os.path.abspath(path)))
    with open(path, "w", encoding="utf-8") as file:
        file.write(content)


def delete_file(path):
    try:
        os.remove(path)
        return True
    except OSError:
        return False