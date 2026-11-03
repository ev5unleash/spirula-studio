#!/usr/bin/env python3
"""Create DERIVED, privacy-redacted documentary snapshots; never execute evidence.

Only the supplied private and repository roots are read. Only history/, evidence/
and provenance/history-manifest.json below --output are written. Originals and
ZIPs are never modified. CLI roots are deliberately not persisted in the manifest.
"""
import argparse
import base64
from collections import Counter
import hashlib
import json
from pathlib import Path, PurePosixPath
import os
import re
import stat
import zipfile

MAX_DEPTH = 8
MAX_FILES = 30000
MAX_FILE = 8 * 1024 * 1024
MAX_TOTAL = 256 * 1024 * 1024
MAX_ARCHIVE = 64 * 1024 * 1024
TEXT_EXT = {'.json', '.md', '.txt', '.py', '.cpp', '.h', '.hpp', '.c', '.cs', '.slang', '.comp', '.cmake', '.sh', '.cmd', '.bat', '.ps1', '.patch', '.diff', '.ini', '.toml', '.yaml', '.yml'}
RAW_NAME = re.compile(r'(?:raw[-_]?response|(?:astra|opus|fable).*(?:raw|invocation)|(?:provider|session)[-_]?(?:stream|log)|stderr|stdout|cmakecache|compile_commands|credentials|cookie|\.env(?:\.|$))', re.I)
SKIP_DIR = re.compile(r'^(?:\.git|__pycache__|node_modules|cache|caches|checkpoints?|models?|images?|datasets?|frames?|splats?|dumps?)$', re.I)
SENSITIVE_KEY = re.compile(r'(?:password|passwd|secret|api[_-]?key|access[_-]?token|refresh[_-]?token|bearer|credential|cookie|private[_-]?key|session[_-]?(?:id|uuid|key)|machine[_-]?(?:id|guid|name)|host(?:name|_name)|computer(?:name|_name)|user(?:name|_name|_sid)|account[_-]?sid|device[_-]?(?:id|uuid|luid)|adapter[_-]?(?:id|uuid|luid)|(?:command|cmdline|image|path).*(?:base64|b64|utf16)|(?:base64|b64|utf16).*(?:command|cmdline|image|path))', re.I)
ENCODED_KEY = re.compile(r'(?:command|cmdline|image|path|exe).*(?:u16|encoded|base64|b64|utf[_-]?16)|(?:u16|encoded|base64|b64|utf[_-]?16).*(?:command|cmdline|image|path|exe)', re.I)
DRIVE = re.compile(r'(?i)\b[a-z]:[\\/][^\s\x00<>"\'`|\[\]{}(),;]*')
UNC = re.compile(r'\\\\[^\s\x00<>"\'`|\[\]{}(),;]+')
IP = re.compile(r'(?<![\w.])(?:\d{1,3}\.){3}\d{1,3}(?::\d{1,5})?(?![\w.])')
UUID = re.compile(r'(?i)[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}')
POSIX_HOME = re.compile(r'/(?:home|Users|mnt|media|Volumes)/[^/\s]+(?:/[^\s<>"\'`|\[\]{}(),;]*)?')
ENCODED = re.compile(r'(?<![A-Za-z0-9+/])[A-Za-z0-9+/]{48,}={0,2}(?![A-Za-z0-9+/])')


def sha(data):
    return hashlib.sha256(data).hexdigest()


class Exporter:
    def __init__(self, args):
        self.args = args
        self.out = Path(args.output).resolve()
        if os.name == 'nt':
            self.out = Path('\\\\?\\' + str(self.out))
        self.records = []
        self.exclusions = []
        self.archives = []
        self.redactions = Counter()
        self.total = 0
        self.scanned = 0
        self.destinations = set()
        self.content_paths = {}
        self.families = Counter()
        self.usernames = {p.name for root in (args.private_root, args.investigation_root, args.report_root) for p in Path(root).parents if p.parent.name.lower() in {'users', 'home'}}
        self.hostnames = {value for key in ('COMPUTERNAME', 'HOSTNAME') if (value := os.environ.get(key)) and len(value) > 3}

    def label(self, value):
        # Logical names contain no original host/user/session/device identifiers.
        return self.clean_text(str(value), Counter()).replace('<', '_').replace('>', '_')

    def clean_text(self, text, counts):
        def sub(pattern, replacement, category):
            nonlocal text
            text, n = pattern.subn(replacement, text)
            counts[category] += n
        # Windows event XML can be nested inside JSON strings with literal
        # Unicode-escaped delimiters; redact identity elements, not diagnostics.
        xml_open = r'(?:<|\\+u003c|&lt;)'
        xml_close = r'(?:>|\\+u003e|&gt;)'
        sub(re.compile(
            r'(' + xml_open + r'(?P<identity_tag>Computer|ComputerName|MachineName|HostName|SessionID|UserSID)'
            + xml_close + r').*?(' + xml_open + r'/(?P=identity_tag)' + xml_close + r')',
            re.I | re.S), r'\1REDACTED_HOST_OR_SESSION_ID\3', 'embedded_xml_identity')
        sub(DRIVE, '<HOST_PATH>', 'absolute_host_path')
        sub(UNC, '<UNC_PATH>', 'unc_path')
        sub(POSIX_HOME, '<HOST_PATH>', 'posix_home_path')
        sub(IP, '<IP_ADDRESS>', 'ip_address')
        sub(re.compile(r'(?i)(?<![a-z0-9:])(?:fe80:[0-9a-f:%]+|::1)(?![a-z0-9:])'), '<IP_ADDRESS>', 'ipv6_address')
        sub(UUID, '<IDENTITY>', 'uuid_identity')
        sub(re.compile(r'(?i)\b(?:GPU-[0-9a-f]{8}(?:-[0-9a-f]{4}){3}-[0-9a-f]{12}|S-1-\d+(?:-\d+){2,}|PCI\\[^\s"\']+)'), '<DEVICE_OR_ACCOUNT_ID>', 'device_account_identity')
        for name in self.usernames:
            if len(name) > 2:
                sub(re.compile(r'(?i)\b' + re.escape(name) + r'\b'), '<USER>', 'username')
        for name in self.hostnames:
            sub(re.compile(r'(?i)\b' + re.escape(name) + r'\b'), '<HOST>', 'hostname')
        sub(re.compile(r'(?i)((?:password|passwd|api[_-]?key|access[_-]?token|secret)\s*[:=]\s*)(?:["\'][^"\'\r\n]+["\']|[^\s,;]+)'), r'\1<REDACTED>', 'credential_assignment')
        sub(re.compile(r'(?i)(authorization\s*:\s*bearer\s+)\S+'), r'\1<REDACTED>', 'bearer_credential')
        def encoded(match):
            token = match.group()
            # Hex digests are evidence identifiers, not base64 command payloads.
            # Credential-bearing fields are already removed independently.
            if re.fullmatch(r'(?i)[0-9a-f]{64}|[0-9a-f]{96}|[0-9a-f]{128}', token):
                return token
            try:
                raw = base64.b64decode(token, validate=True)
                candidates = []
                for codec in ('utf-8', 'utf-16-le'):
                    try:
                        candidates.append(raw.decode(codec))
                    except UnicodeError:
                        continue
                if any(DRIVE.search(s) or UNC.search(s) or POSIX_HOME.search(s) or re.search(r'(?i)(?:password|secret|api.key|session.id|GPU-)', s) for s in candidates):
                    counts['encoded_sensitive_value'] += 1
                    return '<ENCODED_SENSITIVE_VALUE>'
            except (ValueError, UnicodeError):
                pass
            return token
        text = ENCODED.sub(encoded, text)
        return text

    def clean_json(self, value, counts):
        if isinstance(value, dict):
            result = {}
            for key, item in value.items():
                clean_key = self.clean_text(key, counts)
                if clean_key != key:
                    clean_key += ':key-sha256:' + sha(key.encode())[:16]
                if clean_key in result:
                    raise ValueError('Redacted dictionary key collision')
                if SENSITIVE_KEY.search(key) or ENCODED_KEY.search(key) or (
                    isinstance(item, str) and key.lower() in {'host', 'computer', 'machine', 'user', 'session', 'sid', 'login'}
                ):
                    counts['sensitive_field'] += 1
                    result[clean_key] = '<REDACTED_SENSITIVE_FIELD>'
                else:
                    result[clean_key] = self.clean_json(item, counts)
            return result
        if isinstance(value, list):
            return [self.clean_json(x, counts) for x in value]
        if isinstance(value, str):
            if re.match(r'(?i)^(?:[a-z]:[\\/]|\\\\|/(?:home|Users|mnt|media|Volumes)/)', value) and not re.search(r'[\r\n]|\s-{1,2}[A-Za-z]', value):
                counts['opaque_absolute_path_value'] += 1
                return '<HOST_PATH>'
            return self.clean_text(value, counts)
        return value

    def exclude(self, logical, reason, size=None, original_sha=None):
        item = {'source': self.label(logical), 'reason': reason}
        if size is not None:
            item['bytes'] = size
        if original_sha:
            item['original_sha256'] = original_sha
        else:
            item['original_sha256'] = None
            item['hash_status'] = 'NOT_COMPUTED_FOR_EXCLUDED_PAYLOAD_OR_DIRECTORY'
        self.exclusions.append(item)

    def emit(self, data, logical, destination, archive_sha=None):
        if len(data) > MAX_FILE:
            self.exclude(logical, 'per_file_size_bound', len(data))
            return
        try:
            text = data.decode('utf-8-sig')
        except UnicodeDecodeError:
            self.exclude(logical, 'non_utf8_or_binary', len(data))
            return
        if '\x00' in text:
            self.exclude(logical, 'binary_nul', len(data))
            return
        counts = Counter()
        malformed_json = False
        if logical.lower().endswith('.json'):
            try:
                text = json.dumps(self.clean_json(json.loads(text), counts), separators=(',', ':'), ensure_ascii=False) + '\n'
            except (ValueError, RecursionError):
                # Preserve intentionally truncated parser-fault witnesses as
                # inert text, never present them as a valid portable JSON seal.
                malformed_json = True
                destination += '.txt'
                text = self.clean_text(text, counts)
        else:
            text = self.clean_text(text, counts)
        rendered = text.encode('utf-8')
        digest = sha(rendered)
        inventory = logical.lower().endswith('.json') and (
            Path(logical).name in {'source.json', 'source-snapshot.json', 'source-inventory.json'}
            or re.search(r'(?:source[-_.](?:before|after)|(?:before|after)[-_.]source)', logical.lower())
        )
        duplicate = self.content_paths.get(digest) if archive_sha or inventory else None
        if not duplicate and self.total + len(rendered) > MAX_TOTAL:
            raise RuntimeError('Export total byte bound exceeded; increase deliberate bound, do not silently omit a campaign')
        dest = self.label(destination)
        if len(dest) > 180:
            parts = PurePosixPath(dest).parts
            dest = '/'.join(parts[:2]) + '/long-paths/' + sha(dest.encode())[:16] + '-' + parts[-1][-80:]
        if duplicate:
            dest = duplicate
        else:
            if dest in self.destinations:
                raise RuntimeError('Duplicate portable destination: ' + dest)
            self.destinations.add(dest)
            target = self.out / dest
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(rendered)
            self.content_paths.setdefault(digest, dest)
            self.total += len(rendered)
        record = {'source': self.label(logical), 'portable_path': dest, 'original_sha256': sha(data), 'derived_sha256': digest, 'original_bytes': len(data), 'derived_bytes': len(rendered), 'rendering': 'DERIVED_REDACTED_NOT_ORIGINAL_SEAL', 'redactions': {k: v for k, v in counts.items() if v}}
        if malformed_json:
            record['source_format'] = 'MALFORMED_JSON_PRESERVED_AS_ARCHIVAL_TEXT'
        if duplicate:
            record['duplicate_of'] = duplicate
        if archive_sha:
            record['source_archive_sha256'] = archive_sha
        self.records.append(record)
        # Repeated archive source text is bound above without a second payload.
        self.redactions.update(counts)

    def archive(self, path, logical, destination):
        if path.stat().st_size > MAX_ARCHIVE:
            self.exclude(logical, 'compressed_archive_size_bound', path.stat().st_size)
            return
        digest = sha(path.read_bytes())
        archive = {'source': self.label(logical), 'original_sha256': digest, 'expanded_text_only': True, 'members': 0, 'uncompressed_bytes': 0}
        with zipfile.ZipFile(path) as z:
            seen = set()
            for info in z.infolist():
                name = info.filename
                p = PurePosixPath(name)
                normalized = name.casefold()
                if name.startswith(('/', '\\')) or '\\' in name or ':' in name or '..' in p.parts or normalized in seen or stat.S_ISLNK(info.external_attr >> 16):
                    raise RuntimeError('Unsafe or duplicate archive member in ' + self.label(logical))
                seen.add(normalized)
                if info.is_dir():
                    continue
                archive['members'] += 1
                archive['uncompressed_bytes'] += info.file_size
                self.scanned += 1
                if self.scanned > MAX_FILES:
                    raise RuntimeError('Archive count/expansion bound exceeded: ' + self.label(logical))
                member = logical + '!' + name
                reason = self.selection_reason(p, info.file_size)
                if p.suffix.lower() == '.md' and 'docs' in p.parts:
                    reason = 'archived_repository_docs_selected_history_separate'
                if reason:
                    original_sha = sha(z.read(info)) if info.file_size <= MAX_FILE and reason.startswith(('historical_', 'archived_repository_docs')) else None
                    self.exclude(member, reason, info.file_size, original_sha)
                    continue
                if archive.get('selected_uncompressed_bytes', 0) + info.file_size > MAX_ARCHIVE:
                    raise RuntimeError('Selected archive expansion bound exceeded: ' + self.label(logical))
                archive['selected_uncompressed_bytes'] = archive.get('selected_uncompressed_bytes', 0) + info.file_size
                data = z.read(info)  # ZIP CRC is checked by zipfile; no extraction/execution.
                compact = 'evidence/' + logical.split('/')[0] + '/archive-text/' + sha(logical.encode())[:12] + '/' + sha(name.encode())[:12] + '-' + self.helper_name(p.name)[-90:]
                self.emit(data, member, compact, digest)
        self.archives.append(archive)

    @staticmethod
    def helper_name(name):
        return name + '.txt' if Path(name).suffix.lower() in {'.py', '.cmd', '.bat', '.ps1', '.sh'} else name

    def selection_reason(self, relative, size):
        if len(relative.parts) > MAX_DEPTH:
            return 'depth_bound'
        if any(SKIP_DIR.match(x) for x in relative.parts[:-1]):
            return 'payload_or_cache_directory'
        if RAW_NAME.search(relative.name):
            return 'raw_provider_log_build_cache_or_secret_name'
        if re.search(r'\.source[-_.](?:before|after)\.json$', relative.name, re.I):
            return 'historical_redundant_per_call_source_inventory_selected_campaign_inventories_preserved'
        if relative.suffix.lower() in {'.patch', '.diff'}:
            return 'historical_diff_excluded_source_overlay_separate'
        if relative.suffix.lower() in {'.cpp', '.h', '.hpp', '.c', '.cs', '.cu', '.cuh', '.slang', '.comp', '.spv'}:
            return 'historical_native_generated_source_latest_overlay_separate'
        if relative.suffix.lower() not in TEXT_EXT:
            return 'raw_stream_payload_binary_or_unsupported_extension'
        if size > MAX_FILE:
            return 'per_file_size_bound'
        return None

    def campaign(self, root):
        campaign = root.name
        self.families[campaign] += 0
        def walk(directory, depth=0):
            if depth > MAX_DEPTH:
                self.exclude(campaign + '/' + directory.relative_to(root).as_posix(), 'depth_bound_directory')
                return
            for path in sorted(directory.iterdir()):
                relative = path.relative_to(root)
                logical = campaign + '/' + relative.as_posix()
                if path.is_symlink():
                    self.exclude(logical, 'symlink_not_followed')
                elif path.is_dir():
                    if SKIP_DIR.match(path.name):
                        self.exclude(logical, 'payload_or_cache_directory_not_walked')
                    else:
                        walk(path, depth + 1)
                elif path.is_file():
                    self.scanned += 1
                    if self.scanned > MAX_FILES:
                        raise RuntimeError('File count bound exceeded')
                    before = len(self.records)
                    if path.suffix.lower() == '.zip':
                        self.archive(path, logical, 'evidence/' + logical)
                    else:
                        reason = self.selection_reason(relative, path.stat().st_size)
                        if reason:
                            original_sha = sha(path.read_bytes()) if path.stat().st_size <= MAX_FILE and reason.startswith('historical_') else None
                            self.exclude(logical, reason, path.stat().st_size, original_sha)
                        else:
                            self.emit(path.read_bytes(), logical, 'evidence/' + campaign + '/' + self.helper_name(relative.as_posix()))
                    self.families[campaign] += len(self.records) - before
        walk(root)

    def run(self):
        private = Path(self.args.private_root)
        investigation = Path(self.args.investigation_root)
        report = Path(self.args.report_root)
        # Public CLI accepts only fresh namespaces: never recursively delete a
        # caller's existing content, including partial prior export attempts.
        plain_output = Path(self.args.output).resolve()
        for source in (private, investigation, report):
            if source.resolve().is_relative_to(plain_output):
                raise ValueError('Output must not contain an input root')
        for source in (private, investigation):
            if plain_output.is_relative_to(source.resolve()):
                raise ValueError('Output must not be inside recursively walked input roots')
        for namespace in ('history', 'evidence', 'provenance/history-manifest.json'):
            owned = self.out / namespace
            if owned.exists() or owned.is_symlink():
                raise ValueError('Fresh export namespaces required; existing output is never removed')
        notes = {}
        for path in sorted((investigation / 'docs/notes').glob('*.md')):
            if path.name.startswith(('multi-gpu-', 'training-', 'device-job-')):
                notes[path.name] = path
        for path in sorted((report / 'docs/notes').glob('*.md')):
            if path.name.startswith(('device-job-', 'distributed-dataset-', 'remote-worker-')) or path.name == 'multi-gpu-training-camera-parallel-gate.md':
                notes[path.name] = path
        for name in ('testing.md', 'build.md', 'codegen.md', 'backends.md', 'architecture.md', 'training-resume.md', 'datasets.md'):
            guide = investigation / 'docs' / name
            if guide.is_file():
                notes[name] = guide
            else:
                self.exclude('investigation-repository/' + name, 'requested_guide_not_present')
        for name, path in sorted(notes.items()):
            origin = 'report-repository/' if path.is_relative_to(report) else 'investigation-repository/'
            self.emit(path.read_bytes(), origin + name, 'history/repository/' + name)
        master = private / 'multi-gpu-autonomous-master-plan.md'
        self.emit(master.read_bytes(), 'authority/' + master.name, 'history/authority/' + master.name)
        for path in sorted(private.iterdir()):
            if path.is_dir() and not path.is_symlink():
                self.campaign(path)
            elif path.is_file() and path != master:
                reason = self.selection_reason(Path(path.name), path.stat().st_size)
                if reason:
                    self.exclude('private-root/' + path.name, reason, path.stat().st_size)
                else:
                    self.emit(path.read_bytes(), 'private-root/' + path.name, 'evidence/private-root/' + self.helper_name(path.name))
        manifest = {'schema': 'spirula-portable-history-1', 'purpose': 'Historical inspection only; no activation, execution, source admission, CPU/GPU or seal authority', 'rendering': 'DERIVED: original hashes identify private originals; derived hashes identify these portable bytes. Original internal references/seals are not revalidated by redaction.', 'bounds': {'max_depth': MAX_DEPTH, 'max_scanned_files': MAX_FILES, 'max_file_bytes': MAX_FILE, 'max_derived_bytes': MAX_TOTAL, 'max_archive_expanded_bytes': MAX_ARCHIVE}, 'counts': {'files': len(self.records), 'derived_bytes': self.total, 'scanned_files_and_members': self.scanned, 'excluded_entries': len(self.exclusions), 'archives': len(self.archives)}, 'campaign_files': dict(self.families), 'redaction_counts': {k: v for k, v in self.redactions.items() if v}, 'redaction_policy': ['Absolute host paths, UNC hosts, home paths and IP addresses are replaced, not mapped back to originals.', 'UUID/session/device/account identities and personal usernames are removed; historical numeric PID observations remain scientific closure evidence, not live identity proof.', 'Credential fields and encoded command/image/path fields are replaced, including recognized UTF-16/UTF-8 base64 sensitive payloads.', 'Logical relative names, scientific metrics/statuses/configuration and original SHA256 values are preserved where compatible with privacy.'], 'unresolved_external_classes': ['Datasets, images, videos, calibration/reconstruction payloads and learned models/weights are NOT INCLUDED; original identity hashes do not supply asset availability or permission.', 'Checkpoints, native binaries, toolchain/build caches and large/raw metric/provider/session/JSONL/log streams are NOT INCLUDED; summaries cannot reconstruct per-sample traces.', 'Host paths are opaque placeholders, not portable locator mappings. Internal private file references, historical authority/ownership/device bindings and original seals are NOT independently verifiable from derived copies.', 'Archived helper text is inspection-only; it is neither imported nor executed and grants no replay authority.', 'Entries excluded by explicit bounds or unsupported format remain unavailable; refer to the per-entry exclusions and campaign coverage.'], 'archives': self.archives, 'files': self.records, 'exclusions': self.exclusions}
        manifest['counts']['source_records'] = len(self.records)
        manifest['counts']['files'] = len(self.destinations)
        manifest['campaign_coverage'] = [
            {'campaign': self.label(name), 'source_records': count,
             'status': 'SELECTED_EVIDENCE_INCLUDED' if count else 'ZERO_SELECTED_EVIDENCE',
             'zero_reason': None if count else 'Only excluded payload/cache/unsupported/size-bounded entries; see exclusions'}
            for name, count in self.families.items()
        ]
        target = self.out / 'provenance/history-manifest.json'
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + '\n', encoding='utf-8')
        print(json.dumps({'counts': manifest['counts'], 'redaction_counts': manifest['redaction_counts'], 'campaigns': len(self.families), 'manifest': 'provenance/history-manifest.json'}, indent=2))


def verify_portable_history(output):
    """Read/hash only the public packet; never inspect private inputs or execute."""
    root = Path(output)

    def require(condition, message):
        if not condition:
            raise ValueError(message)

    def require_plain(path):
        require(not path.is_symlink()
                and not getattr(path, 'is_junction', lambda: False)()
                and not (getattr(path.lstat(), 'st_file_attributes', 0) & 0x400),
                'Links/junctions are not permitted in history verification')

    require_plain(root)
    root = root.resolve()
    manifest_path = root / 'provenance/history-manifest.json'
    require_plain(root / 'provenance')
    require_plain(manifest_path)
    require(manifest_path.is_file() and manifest_path.stat().st_size <= MAX_ARCHIVE,
            'History manifest is missing or exceeds the bounded manifest size')
    manifest = json.loads(manifest_path.read_text(encoding='utf-8'))
    require(manifest.get('schema') == 'spirula-portable-history-1',
            'Unsupported history manifest schema')
    records = manifest['files']
    require(isinstance(records, list) and len(records) <= MAX_FILES,
            'Invalid or excessive source binding count')
    expected = {}
    folded = {}
    for entry in records:
        name = entry['portable_path']
        require(isinstance(name, str) and '\\' not in name and ':' not in name,
                'Unsafe portable path')
        path = PurePosixPath(name)
        require(not path.is_absolute() and len(path.parts) >= 2
                and path.parts[0] in {'history', 'evidence'}
                and all(part not in {'', '.', '..'} for part in name.split('/'))
                and path.as_posix() == name, 'Unsafe or noncanonical portable path')
        digest = entry['derived_sha256']
        size = entry['derived_bytes']
        require(isinstance(digest, str) and re.fullmatch(r'[0-9a-f]{64}', digest),
                'Invalid derived digest')
        require(type(size) is int and 0 <= size <= MAX_TOTAL,
                'Invalid derived byte count')
        require(name.casefold() not in folded or folded[name.casefold()] == name,
                'Case-colliding portable paths')
        folded[name.casefold()] = name
        if name in expected:
            require(expected[name] == (digest, size)
                    and entry.get('duplicate_of') == name,
                    'Conflicting or undeclared duplicate derived binding')
        else:
            require('duplicate_of' not in entry, 'Forward/unknown duplicate binding')
            expected[name] = (digest, size)
    require(sum(size for _, size in expected.values()) <= MAX_TOTAL,
            'Derived manifest inventory exceeds byte bound')
    actual = {}

    def walk(directory):
        require_plain(directory)
        require(directory.is_dir(), 'Missing portable namespace')
        for path in directory.iterdir():
            require_plain(path)
            if path.is_dir():
                walk(path)
            else:
                require(path.is_file(), 'Unsupported portable filesystem entry')
                require(len(actual) < MAX_FILES, 'Portable file count exceeds bound')
                actual[path.relative_to(root).as_posix()] = path

    for namespace in ('history', 'evidence'):
        walk(root / namespace)
    require(set(actual) == set(expected), 'Missing or unlisted history/evidence payloads')
    for name, path in actual.items():
        digest, size = expected[name]
        require(path.stat().st_size == size, 'Derived byte-size mismatch: ' + name)
        require(sha(path.read_bytes()) == digest, 'Derived SHA256 mismatch: ' + name)
    counts = manifest['counts']
    require(counts['files'] == len(expected)
            and counts['source_records'] == len(records)
            and counts['derived_bytes'] == sum(size for _, size in expected.values())
            and counts['excluded_entries'] == len(manifest['exclusions'])
            and counts['archives'] == len(manifest['archives']),
            'History manifest inventory/count mismatch')
    require(counts['derived_bytes'] <= MAX_TOTAL, 'Derived payload exceeds byte bound')
    print(json.dumps({'verification': 'PASS_DERIVED_HISTORY_INTEGRITY_ONLY',
                      'counts': counts,
                      'manifest_sha256': sha(manifest_path.read_bytes()),
                      'authority': 'No original seals, scientific qualification, historical replay or asset availability verified'},
                     indent=2))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--private-root')
    parser.add_argument('--investigation-root')
    parser.add_argument('--report-root')
    parser.add_argument('--output', required=True)
    parser.add_argument('--verify-only', action='store_true',
                        help='Read/hash the public packet only; no export, writes, private access or helper execution')
    args = parser.parse_args()
    if args.verify_only:
        verify_portable_history(args.output)
    else:
        if not all((args.private_root, args.investigation_root, args.report_root)):
            parser.error('Export requires --private-root, --investigation-root and --report-root')
        Exporter(args).run()


if __name__ == '__main__':
    main()
