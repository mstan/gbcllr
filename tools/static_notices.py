"""Code statically linked into the shipped Windows program, found by its bytes; fail closed.

Ported by approach from ndsrecomp tools/nds_tools/static_notices.py (main).

* Toolchain libraries. The GCC driver links the MinGW-w64 startup objects and
  libgcc/libgcc_eh into every MinGW program. Other toolchain libraries are
  attributed only when the program carries their marker bytes or defines one
  of their COFF symbols. A symbol that also has an ``__imp_`` entry is an
  import thunk of a bundled DLL, not static code, and is not evidence.
* Third-party code. tools/notices/static/SOURCES.json names every library
  family the scan knows, the reviewed component(s) of each family with their
  source pins and the licence texts that cover them. A family found in the
  program with no matching reviewed component, a changed source pin, a
  missing or changed text, or an expected component the scan cannot see
  stops packaging. A program that is not a readable PE image stops packaging.
"""
import hashlib
import json
from pathlib import Path
import re

CATALOG = Path(__file__).resolve().parent / 'notices' / 'static'

ALWAYS_LINKED_GCC = ('libgcc.a', 'libgcc_eh.a')
# (library, archive below the toolchain prefix, marker bytes, COFF symbol pattern)
STATIC_LIBRARIES = (
    ('winpthreads', 'lib/libwinpthread.a', (b'mingw-w64-libraries/winpthreads/src/',),
     r'^(pthread_(create|join|mutex_lock|once|cond_wait|key_create)|nanosleep|clock_gettime)$'),
    ('libstdc++', 'lib/libstdc++.a', (b'St9exception', b'N9__gnu_cxx'),
     r'^(_ZNSt|_ZNKSt|_ZSt|_ZN9__gnu_cxx|__cxa_(throw|begin_catch|guard_acquire))'),
    ('libgomp', 'lib/libgomp.a', (b'OMP_NUM_THREADS', b'GOMP_'), r'^GOMP_'),
    ('libquadmath', 'lib/libquadmath.a', (), r'^quadmath_'),
    ('libatomic', 'lib/libatomic.a', (),
     r'^__atomic_(load|store|exchange|compare_exchange|fetch_add)_(1|2|4|8|16)$'),
)


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def lf_sha256(path):
    """SHA-256 with CRLF folded to LF, so a checkout's line endings do not matter."""
    return hashlib.sha256(Path(path).read_bytes().replace(b'\r\n', b'\n')).hexdigest()


def pe_image(data, relative):
    """Raise unless data is a PE image this scan can read."""
    if len(data) < 0x40 or data[:2] != b'MZ':
        raise ValueError(f'Refusing packaging, cannot read program {relative}: not a PE image')
    header = int.from_bytes(data[0x3c:0x40], 'little')
    if header + 24 > len(data) or data[header:header + 4] != b'PE\0\0':
        raise ValueError(f'Refusing packaging, cannot read program {relative}: damaged PE header')


def coff_symbols(data):
    """Defined external COFF symbol names of a PE image (empty when stripped)."""
    try:
        header = int.from_bytes(data[0x3c:0x40], 'little')
        if data[:2] != b'MZ' or data[header:header + 4] != b'PE\0\0':
            return set()
        pointer = int.from_bytes(data[header + 12:header + 16], 'little')
        count = int.from_bytes(data[header + 16:header + 20], 'little')
        strings = pointer + 18 * count
        if not pointer or not count or strings + 4 > len(data):
            return set()
        result, index = set(), 0
        while index < count:
            entry = data[pointer + 18 * index:pointer + 18 * index + 18]
            section = int.from_bytes(entry[12:14], 'little', signed=True)
            if entry[16] == 2 and section > 0:
                if entry[:4] == b'\0\0\0\0':
                    start = strings + int.from_bytes(entry[4:8], 'little')
                    end = data.find(b'\0', start)
                    name = data[start:end if end >= 0 else len(data)]
                else:
                    name = entry[:8].split(b'\0', 1)[0]
                result.add(name.decode('latin-1'))
            index += 1 + entry[17]
        return result
    except (IndexError, ValueError):
        return set()


def toolchain_evidence(data):
    """{library: evidence} for optional toolchain libraries statically inside one PE."""
    symbols = coff_symbols(data)
    found = {}
    for library, _, markers, pattern in STATIC_LIBRARIES:
        evidence = [marker.decode('latin-1') for marker in markers if marker in data]
        evidence += sorted(s for s in symbols if re.search(pattern, s) and '__imp_' + s not in symbols)[:3]
        if evidence:
            found[library] = evidence[:3]
    return found


def load_catalog(root=CATALOG):
    return json.loads((Path(root) / 'SOURCES.json').read_text(encoding='utf-8'))


def _source_holds(check, engine):
    path = Path(engine) / check['path']
    if not path.is_file():
        return False
    if 'sha256_lf' in check and lf_sha256(path) != check['sha256_lf']:
        return False
    if 'contains' in check and check['contains'].encode('utf-8') not in path.read_bytes():
        return False
    return True


def third_party(data, relative, engine, catalog, catalog_root=CATALOG, *, image_format='pe', program_key=None):
    """[(component, entry, evidence)] for third-party code found in one PE; raises on any gap.

    Committed notice files are hash-checked here; staged ones by the caller.
    """
    if image_format=='pe':
        pe_image(data, relative)
    elif image_format=='elf':
        if len(data)<52 or data[:4]!=b'\x7fELF' or data[4] not in (1,2) or data[5] not in (1,2) or data[6]!=1:
            raise ValueError(f'Refusing packaging, cannot read ELF program {relative}')
        order='little' if data[5]==1 else 'big'
        expected=64 if data[4]==2 else 52
        at=52 if data[4]==2 else 40
        if len(data)<expected or int.from_bytes(data[at:at+2],order)!=expected or int.from_bytes(data[16:18],order) not in (2,3):
            raise ValueError(f'Refusing packaging, damaged ELF program {relative}')
    else:
        raise ValueError('Unsupported program format for static notice attribution')
    problems, found = [], []
    families = {}
    for name, patterns in catalog['families'].items():
        hits = [match.group(0).decode('latin-1') for p in patterns
                for match in [re.search(p.encode('latin-1'), data)] if match]
        if hits:
            families[name] = hits
    matched = set()
    for name, entry in catalog['components'].items():
        if not set(entry['families']) & families.keys():
            continue
        if not all(re.search(p.encode('latin-1'), data) for p in entry.get('evidence', ())):
            continue
        if not all(_source_holds(check, engine) for check in entry.get('source', ())):
            problems.append(f'{relative}: source of {name} differs from the reviewed version')
            continue
        for notice in entry['notices']:
            if 'file' in notice:
                source = Path(catalog_root) / notice['file']
                meta = catalog['texts'].get(notice['file'])
                if meta is None or not source.is_file() or sha256(source) != meta['sha256']:
                    problems.append(f'{relative}: committed notice differs from its provenance: {notice["file"]}')
        matched.update(entry['families'])
        found.append((name, entry, sorted({hit for family in entry['families'] for hit in families.get(family, [])})[:3]))
    for family in sorted(families.keys() - matched):
        problems.append(f'{relative}: contains {family} code ({families[family][0]}) '
                        'with no reviewed component and notice (unreviewed version or unknown library)')
    for name in catalog.get('release_programs', {}).get(program_key or Path(relative).name, ()):
        if name not in {component for component, _, _ in found}:
            problems.append(f'{relative}: expected component {name} not detected '
                            '(evidence no longer visible; update the catalog markers)')
    if problems:
        raise ValueError('Refusing packaging, static code notices are incomplete:\n  ' + '\n  '.join(problems))
    return found
