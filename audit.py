"""Check reviewed source paths, hashes and Git history without game files."""
from pathlib import Path
import os
import hashlib
import json
import re
import subprocess

ROOT = Path(__file__).resolve().parent
MANIFEST = 'publish-manifest.json'


def git(*args):
    return subprocess.check_output(['git', *args], cwd=ROOT)


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def files(raw, index=False):
    result = {}
    for row in raw.split(b'\0'):
        if not row:
            continue
        fields, name = row.decode().split('\t', 1)
        mode, kind, oid = fields.split()
        if index:
            require(oid == '0', 'Unmerged path')
            oid = kind
        require(mode in ('100644', '100755'), 'Unexpected file mode')
        result[name] = oid
    return result


def inspect(name, data):
    require(len(data) < 512000 and b'\0' not in data and b'\r' not in data,
            'Not short LF text: ' + name)
    text = data.decode('utf-8')
    require(re.fullmatch(r'[\w./-]+', name) and '..' not in name and
            not re.search(r'(^|/)(private|build|vendor|generated|roms|assets|saves|input)/', name, re.I) and
            (Path(name).suffix in {'.md','.py','.h','.hpp','.c','.cpp','.sh','.yml','.json','.lua'}
             or name in {'LICENSE','sound/emu2149-LICENSE','.gitignore','.gitattributes'}),
            'Not a source path: ' + name)
    require(not re.search(r'(?i)(?:[a-z]:[\\/]users[\\/]|/h[o]me/[^/ \n]+/|github_pat_\w{20,}|gh[pousr]_\w{24,}|-----BEGIN [A-Z ]*PRIVATE KEY-----|[A-Za-z0-9+/]{1024})', text),
            'Check for private or encoded data in ' + name)
    if name.startswith('.recomp'):
        metadata = json.loads(text)
        require(metadata['$schema'] == 'https://recomp.fyi/schema/v1.json' and
                all(metadata[k] for k in ('game','system','type','status')), 'Invalid metadata')
    elif name.endswith('.json'):
        json.loads(text)
    elif name.endswith('.py'):
        compile(text, name, 'exec')
    elif name.endswith('.sh') and os.name == 'posix':
        subprocess.run(['bash', '-n'], input=data, check=True)


seen = set()


def audit(tree):
    require(MANIFEST in tree, 'Missing source manifest')
    raw = git('cat-file', 'blob', tree[MANIFEST])
    inspect(MANIFEST, raw)
    expected = json.loads(raw)
    require(set(tree) == set(expected) | {MANIFEST} and MANIFEST not in expected,
            'File set differs from source manifest')
    for name, digest in expected.items():
        key = name, tree[name], digest
        if key not in seen:
            data = git('cat-file', 'blob', tree[name])
            inspect(name, data)
            require(hashlib.sha256(data).hexdigest() == digest, 'Review changes to ' + name)
            seen.add(key)


audit(files(git('ls-files', '-sz'), index=True))
commits = git('rev-list', '--all').decode().splitlines()
for commit in commits:
    audit(files(git('ls-tree', '-rz', commit)))
print(f'Source audit passed. Checked index and {len(commits)} commits.')
