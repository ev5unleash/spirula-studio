#!/usr/bin/env python3
"""Package or inspect historical source; never execute it or grant readiness."""
import argparse
import hashlib
import io
import json
import os
from pathlib import Path, PurePosixPath
import re
import stat
import subprocess
import zipfile

BASE = '5d60cf7dffac7850b9f6d99076e075a0d7284de1'
REPORT = ('reference/python/README.md', 'reference/python/quality_gate.py',
          'docs/notes/multi-gpu-training-camera-parallel-gate.md')
ROOTS = {'src', 'cmake', 'tools', 'viewer', 'reference', 'assets', 'LICENSES'}
TOP = {'CMakeLists.txt', 'build_develop.bash', 'build_develop.bat',
       'pyproject.toml', 'LICENSE', '.gitattributes'}
PRIVATE = re.compile(rb'(?i)(?:[a-z]:[\\/](?:users|home)[\\/]|'
                     rb'/home/[a-z0-9_.-]+/|/Users/[a-z0-9_.-]+/|'
                     rb'spirula-private|\\\\[a-z0-9_.-]{2,}\\[a-z0-9_.-]{2,}|'
                     rb'\b(?:10|192\.168)\.(?:\d{1,3}\.){1,2}\d{1,3}\b|'
                     rb'\b(?:api[_-]?key|password|access_token|secret)'
                     rb'\s*[:=]\s*[\"\'][^\"\'\s]{8,})')
# Deliberate synthetic telemetry fixture, not an observed host address.
SAFE_LITERAL = {
    'src/sfm/tests/sfm_telemetry_test.cpp': [b'10.00.14.27'],
    'tools/check_winmacro.py': [rb'\\x80-\U0010ffff'],
}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def git(repo, *args):
    env = os.environ.copy()
    env.update(GIT_NO_LAZY_FETCH='1', GIT_NO_REPLACE_OBJECTS='1',
               GIT_ALLOW_PROTOCOL='', GIT_TERMINAL_PROMPT='0')
    return subprocess.check_output(
        ['git', '--no-pager', '--no-optional-locks', '--no-lazy-fetch',
         '--no-replace-objects', '-c', 'protocol.allow=never',
         '-c', 'credential.helper=', '-c', 'core.fsmonitor=false',
         '-C', str(repo), *args], stderr=subprocess.PIPE, env=env)


def safe_name(name):
    p = PurePosixPath(name)
    if (not name or '\\' in name or ':' in name or '\x00' in name or
            p.is_absolute() or any(x in ('', '.', '..') for x in name.split('/')) or
            any(x.lower() == '.git' for x in p.parts) or
            any(x.endswith((' ', '.')) for x in p.parts) or
            any(re.fullmatch(r'(?i)(con|prn|aux|nul|com[1-9]|lpt[1-9])(?:\..*)?', x)
                for x in p.parts)):
        raise ValueError('unsafe relative path: ' + repr(name))
    return name


def validate_namespace(names):
    namespace = {}
    for name in names:
        parts = safe_name(name).split('/')
        for length in range(1, len(parts) + 1):
            prefix = '/'.join(parts[:length])
            kind = 'file' if length == len(parts) else 'directory'
            key = prefix.casefold()
            prior = namespace.get(key)
            if prior is not None and prior != (prefix, kind):
                raise ValueError('case alias or file/directory collision: ' + prefix)
            namespace[key] = (prefix, kind)


def selected(name):
    return (not name.lower().endswith(('.md', '.markdown')) and
            (name.split('/')[0] in ROOTS or name in TOP))


def privacy(name, data):
    for match in PRIVATE.finditer(data):
        if match.group() not in SAFE_LITERAL.get(name, []):
            raise ValueError('private-value candidate in ' + name +
                             ' at byte ' + str(match.start()))


def tree(repo):
    result = {}
    for row in git(repo, 'ls-tree', '-rz', BASE).split(b'\0'):
        if row:
            meta, path = row.split(b'\t', 1)
            mode, kind, blob = meta.decode().split()
            result[safe_name(path.decode())] = (mode, kind, blob)
    return result


def status_counts(repo, paths=()):
    rows = git(repo, 'status', '--porcelain=v1', '-z', '--', *paths).split(b'\0')
    counts = {'tracked_entries': 0, 'untracked_entries': 0}
    skip = False
    for row in rows:
        if not row:
            continue
        if skip:
            skip = False
            continue
        key = 'untracked_entries' if row.startswith(b'??') else 'tracked_entries'
        counts[key] += 1
        skip = row[:1] in (b'R', b'C') or row[1:2] in (b'R', b'C')
    return counts


def base_proof(repo):
    if git(repo, 'cat-file', '-t', BASE).strip() != b'commit':
        raise ValueError('required base commit unavailable')
    return {'commit': BASE,
            'tree': git(repo, 'rev-parse', BASE + '^{tree}').decode().strip(),
            'availability': 'local git cat-file commit and tree resolved; no network'}


def make_overlay(repo, names, base, archive):
    index = {}
    for row in git(repo, 'ls-files', '--stage', '-z').split(b'\0'):
        if row:
            meta, name = row.split(b'\t', 1)
            index[name.decode()] = meta.decode().split()[0]
    records, payload, inventory = [], {}, []
    for name in sorted(names):
        safe_name(name)
        prior = base.get(name)
        if prior and prior[1] != 'blob':
            raise ValueError('non-blob base input: ' + name)
        original = git(repo, 'cat-file', 'blob', prior[2]) if prior else None
        path = repo / name
        if path.is_symlink():
            raise ValueError('source link refused: ' + name)
        data = path.read_bytes() if path.is_file() else None
        mode = index.get(name, '100755' if path.exists() and os.name != 'nt'
                         and path.stat().st_mode & 0o111 else '100644')
        if mode not in ('100644', '100755'):
            raise ValueError('non-regular input: ' + name)
        if data is not None:
            privacy(name, data)
            inventory.append({'path': name, 'sha256': digest(data), 'mode': mode})
        if original == data and (prior is None or prior[0] == mode):
            continue
        rec = {'path': name, 'action': 'delete' if data is None else
               ('add' if prior is None else 'replace'),
               'base_git_blob': prior[2] if prior else None,
               'base_sha256': digest(original) if original is not None else None,
               'base_mode': prior[0] if prior else None,
               'result_sha256': digest(data) if data is not None else None,
               'result_mode': mode if data is not None else None,
               'result_bytes': len(data) if data is not None else 0}
        records.append(rec)
        if data is not None:
            payload[name] = (data, mode)
    archive.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(archive, 'x', compression=zipfile.ZIP_DEFLATED) as z:
        for name, (data, mode) in sorted(payload.items()):
            info = zipfile.ZipInfo(name, (1980, 1, 1, 0, 0, 0))
            info.create_system = 3
            info.external_attr = (stat.S_IFREG | int(mode[-3:], 8)) << 16
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, data)
    return {'archive': archive.name, 'archive_sha256': digest(archive.read_bytes()),
            'archive_bytes': archive.stat().st_size, 'zip_members': len(payload),
            'records': records, 'result_inventory': inventory,
            'source_head': git(repo, 'rev-parse', 'HEAD').decode().strip(),
            'dirty_status_counts': status_counts(repo)}


def export(args):
    root = args.output
    if (root / 'provenance/source-manifest.json').exists():
        raise ValueError('refusing to replace an existing snapshot')
    base = tree(args.investigation)
    current = {x.decode() for x in git(args.investigation, 'ls-files', '-co',
                                     '--exclude-standard', '-z').split(b'\0') if x}
    names = {x for x in set(base) | current if selected(x)}
    proof = base_proof(args.investigation)
    if base_proof(args.report)['tree'] != proof['tree']:
        raise ValueError('base trees disagree')
    overlays = {}
    overlays['investigation'] = make_overlay(args.investigation, names, base,
                                            root / 'source/investigation-overlay.zip')
    overlays['report'] = make_overlay(args.report, REPORT, tree(args.report),
                                      root / 'source/report-checkout-overlay.zip')
    overlays['report']['dirty_status_counts'] = status_counts(args.report, REPORT)
    overlays['report']['status_scope'] = 'three original report edits only; generated report outputs excluded'
    manifest = {'schema': 1, 'base': proof, 'authority': 'historical unqualified source only',
                'selection': {'roots': sorted(ROOTS), 'top_files': sorted(TOP),
                              'excluded': 'Markdown/docs, context/policy, CI, protocol-fixture private outputs; no Git history or toolchain outputs',
                              'retained': 'repository-owned build assets and synthetic test fixtures, including binary inputs'},
                'privacy': {'source_redactions': 0,
                            'synthetic_literal_allowlist': {k: [v.decode() for v in vs]
                                                          for k, vs in SAFE_LITERAL.items()}},
                'excluded_paths': sorted(x for x in set(base) | current if not selected(x)),
                'overlays': overlays}
    out = root / 'provenance/source-manifest.json'
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(manifest, indent=2) + '\n', encoding='utf-8')
    for label, overlay in overlays.items():
        print(label, overlay['archive_bytes'], overlay['zip_members'], overlay['archive_sha256'])
    print('base', proof['commit'], proof['tree'])


def zip_payload(data):
    result, folded = {}, set()
    with zipfile.ZipFile(io.BytesIO(data)) as z:
        for info in z.infolist():
            name = safe_name(info.filename)
            key = name.casefold()
            mode = info.external_attr >> 16
            if (key in folded or info.is_dir() or info.flag_bits & 1 or
                    stat.S_IFMT(mode) not in (0, stat.S_IFREG)):
                raise ValueError('duplicate, linked, encrypted or non-file ZIP member: ' + name)
            folded.add(key)
            result[name] = (z.read(info), mode & 0o777)
    return result


def load(args):
    m = json.loads(args.manifest.read_text(encoding='utf-8'))
    if m['schema'] != 1 or m['base']['commit'] != BASE:
        raise ValueError('wrong manifest schema/base')
    proof = base_proof(args.base_repo)
    if proof['tree'] != m['base']['tree']:
        raise ValueError('wrong base tree')
    base = tree(args.base_repo)
    o = m['overlays'][args.overlay]
    data = (args.manifest.parent.parent / 'source' / safe_name(o['archive'])).read_bytes()
    if digest(data) != o['archive_sha256'] or len(data) != o['archive_bytes']:
        raise ValueError('archive digest/size mismatch')
    payload = zip_payload(data)
    records = o['records']
    names = [safe_name(r['path']) for r in records]
    if len({n.casefold() for n in names}) != len(names):
        raise ValueError('duplicate manifest record')
    expected = {r['path'] for r in records if r['action'] != 'delete'}
    if set(payload) != expected or len(payload) != o['zip_members']:
        raise ValueError('ZIP inventory differs from manifest')
    inv = {safe_name(x['path']): x for x in o['result_inventory']}
    if len(inv) != len(o['result_inventory']):
        raise ValueError('duplicate result inventory')
    scope = {n for n in base if selected(n)} if args.overlay == 'investigation' else set(REPORT)
    computed = {}
    for n in scope:
        if n in base:
            mode, kind, blob = base[n]
            if kind != 'blob' or mode not in ('100644', '100755'):
                raise ValueError('non-regular base input: ' + n)
            computed[n] = {'path': n, 'sha256': digest(git(args.base_repo, 'cat-file', 'blob', blob)), 'mode': mode}
    for rec in records:
        n = rec['path']
        if args.overlay == 'investigation' and not selected(n) or args.overlay == 'report' and n not in REPORT:
            raise ValueError('out-of-scope record: ' + n)
        prior = base.get(n)
        if rec['base_git_blob'] != (prior[2] if prior else None) or rec['base_mode'] != (prior[0] if prior else None):
            raise ValueError('base blob/mode mismatch: ' + n)
        old = git(args.base_repo, 'cat-file', 'blob', prior[2]) if prior else None
        if rec['base_sha256'] != (digest(old) if old is not None else None):
            raise ValueError('base hash mismatch: ' + n)
        action = rec['action']
        if action == 'delete':
            if prior is None or rec['result_sha256'] is not None or rec['result_mode'] is not None or rec['result_bytes'] != 0:
                raise ValueError('invalid deletion: ' + n)
            computed.pop(n, None)
        else:
            if action != ('replace' if prior else 'add'):
                raise ValueError('invalid action: ' + n)
            b, mode = payload[n]
            if digest(b) != rec['result_sha256'] or len(b) != rec['result_bytes'] or rec['result_mode'] not in ('100644', '100755') or mode != int(rec['result_mode'][-3:], 8):
                raise ValueError('result hash/size/mode mismatch: ' + n)
            privacy(n, b)
            computed[n] = {'path': n, 'sha256': digest(b), 'mode': rec['result_mode']}
    if computed != inv:
        raise ValueError('exact result inventory mismatch')
    merged = set(base)
    for n, (mode, kind, _) in base.items():
        if kind != 'blob' or mode not in ('100644', '100755'):
            raise ValueError('non-regular base object: ' + n)
    for rec in records:
        if rec['action'] == 'delete':
            merged.remove(rec['path'])
        else:
            merged.add(rec['path'])
    validate_namespace(merged)
    return o, payload


def restore(args):
    o, payload = load(args)
    dest = args.destination
    if dest.exists() or dest.is_symlink() or not dest.parent.is_dir():
        raise ValueError('destination must not exist; parent must exist')
    # Object bytes bypass checkout filters, hooks and export attributes.
    base_payload = {}
    for name, (mode, kind, blob) in tree(args.base_repo).items():
        if kind != 'blob' or mode not in ('100644', '100755'):
            raise ValueError('non-regular base object: ' + name)
        base_payload[name] = (git(args.base_repo, 'cat-file', 'blob', blob),
                              int(mode[-3:], 8))
    for rec in o['records']:
        if rec['action'] == 'delete':
            base_payload.pop(rec['path'], None)
        else:
            base_payload[rec['path']] = payload[rec['path']]
    validate_namespace(base_payload)
    dest.mkdir()
    for name, (data, mode) in sorted(base_payload.items()):
        target = dest / name
        target.parent.mkdir(parents=True, exist_ok=True)
        with target.open('xb') as f:
            f.write(data)
        target.chmod(mode)
    print('restored', args.overlay, len(base_payload), 'files; source only, no execution')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    sub = p.add_subparsers(dest='command', required=True)
    e = sub.add_parser('export')
    e.add_argument('--investigation', required=True, type=Path)
    e.add_argument('--report', required=True, type=Path)
    e.add_argument('--output', required=True, type=Path)
    for command in ('verify', 'restore'):
        c = sub.add_parser(command)
        c.add_argument('--manifest', required=True, type=Path)
        c.add_argument('--base-repo', required=True, type=Path)
        c.add_argument('--overlay', choices=('investigation', 'report'), required=True)
        if command == 'restore':
            c.add_argument('--destination', required=True, type=Path)
    args = p.parse_args()
    try:
        if args.command == 'export':
            export(args)
        elif args.command == 'restore':
            restore(args)
        else:
            o, _ = load(args)
            print('verified', args.overlay, o['zip_members'], 'ZIP members; exact inventory and base')
    except (ValueError, OSError, KeyError, zipfile.BadZipFile, subprocess.CalledProcessError) as exc:
        p.exit(1, 'snapshot refused: ' + str(exc) + '\n')


if __name__ == '__main__':
    main()
