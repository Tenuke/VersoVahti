"""Shared output location for document build scripts."""
import json
import os
from pathlib import Path
from tempfile import gettempdir

_config = json.loads(Path(__file__).with_name('project-paths.json').read_text(encoding='utf-8'))
BUILD_ROOT = Path(os.environ.get('VERSOVAHTI_BUILD_ROOT') or
                  (_config['buildRoot'] if os.name == 'nt' else Path(gettempdir()) / 'versovahti/irrigation'))

def build_path(name):
    directory = BUILD_ROOT / name
    directory.mkdir(parents=True, exist_ok=True)
    return directory
