"""Wrap generated manuals in a disposable Pages checkout, never in the source tree."""

from html import unescape
import json
from pathlib import Path
import re
import sys


def prepare(root):
    for folder in ('doc', 'libcups', 'cups-local', 'cups-sharing'):
        for path in (root / folder).glob('*.html'):
            source = path.read_text(encoding='utf-8')
            if source.startswith('---'):
                continue
            title = re.search(r'<title>(.*?)</title>', source, re.I | re.S)
            body = re.search(r'<body[^>]*>(.*)</body>', source, re.I | re.S)
            if not title or not body:
                print('Leaving standalone page intact:', path)
                continue
            name = unescape(title[1].strip())
            version = '2.x' if folder == 'doc' else '3.0'
            content = re.sub(r'<h1\b([^>]*)>.*?</h1>', r'<span\1></span>',
                             body[1], count=1, flags=re.I | re.S)
            path.write_text(
                f'---\nlayout: doc\ntitle: {json.dumps(name)}\n'
                f'series: "{version}"\nproject: {folder}\n---\n'
                '{% raw %}' + content + '{% endraw %}\n', encoding='utf-8')


if __name__ == '__main__':
    prepare(Path(sys.argv[1]))
