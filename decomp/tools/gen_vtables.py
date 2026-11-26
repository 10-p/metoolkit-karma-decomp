#!/usr/bin/env python3
"""
gen_vtables.py — re-emit an object's C++ ABI data (vtable, typeinfo, type string)
as plain C.

Recovering a polymorphic class's METHODS is not enough. gcc also emits three
COMDAT data objects per class, and anything that constructs the class references
them:

    _ZTS<class>   the type string, e.g. "9keaMatrix"
    _ZTI<class>   the typeinfo:  { &__cxxabiv1::__class_type_info vtable + 8,
                                   &_ZTS<class> [, &_ZTI<base>] }
    _ZTV<class>   the vtable:    { 0, &_ZTI<class>, &method0, &method1, ... }

Ghidra's decompiler output contains none of that — it decompiles code, not
COMDAT data — so the recovered object linked with correct method symbols and
still failed with "undefined reference to keaMatrix::writebackMatrixChol()"
from whoever built the vtable.

Everything needed is in the object: the layout is fixed by the Itanium ABI, the
slot contents are relocation records, and the type string is section bytes. So
this reads them and writes the equivalent C.

Emitted as `weak` because the originals are COMDAT: several objects may define
the same vtable and the linker must be free to keep one.
"""
import argparse
import os
import re
import subprocess
import sys


def run(*cmd):
    return subprocess.run(cmd, capture_output=True, text=True).stdout


def cxx_sections(obj):
    """Section names holding C++ ABI data, keyed by kind."""
    out = run('readelf', '-S', '--wide', obj)
    found = {'ZTV': {}, 'ZTI': {}, 'ZTS': {}}
    for m in re.finditer(r'(\.gnu\.linkonce\.[dr]\._ZT([VIS])(\S+))', out):
        found[f'ZT{m.group(2)}'][m.group(3)] = m.group(1)
    return found


def section_data(obj, section):
    tmp = f'/tmp/.kd_vt_{os.getpid()}.bin'
    r = subprocess.run(['objcopy', '-O', 'binary', f'--only-section={section}', obj, tmp],
                       capture_output=True)
    if r.returncode != 0 or not os.path.exists(tmp):
        return b''
    data = open(tmp, 'rb').read()
    os.unlink(tmp)
    return data


def section_relocs(obj, section):
    rel = {}
    for line in run('objdump', '-r', f'--section={section}', obj).splitlines():
        p = line.split()
        if len(p) >= 3 and re.match(r'^[0-9a-f]{8}$', p[0]):
            rel[int(p[0], 16)] = p[2]
    return rel


# An Itanium-ABI constructor or destructor VARIANT: C1 complete, C2 base, C3
# allocating; D0 deleting, D1 complete, D2 base. gcc emits each as its own
# function under the SAME demangled name.
_VARIANT_WORD = {'C2': 'ctor_base', 'C3': 'ctor_allocating',
                 'D0': 'dtor_deleting', 'D1': 'dtor_complete', 'D2': 'dtor_base'}


def structor_kind(mangled):
    """'C1'...'D2' for `_ZN <source-name>+ <ctor-dtor-name> E ...`, else None.
    The source names are length-prefixed, so they are READ, not searched: a
    method called `getC1` must not look like a constructor."""
    if not mangled.startswith('_ZN'):
        return None
    i, names = 3, 0
    while i < len(mangled) and mangled[i].isdigit():
        j = i
        while j < len(mangled) and mangled[j].isdigit():
            j += 1
        i = j + int(mangled[i:j])
        names += 1
    kind = mangled[i:i + 2]
    if names and kind in ('C1', 'C2', 'C3', 'D0', 'D1', 'D2') and mangled[i + 2:i + 3] == 'E':
        return kind
    return None


def structor_variants(obj):
    """{mangled: flattened C name (no `kd_`)} for the constructor/destructor
    variants of `obj` that share one demangled name — and ONLY those — plus
    `{short: (qualified name, [mangled, ...] in ADDRESS order)}` alongside.

    ★ THE SLOTS OF A VTABLE NAME VARIANTS, AND ONE C NAME FOR THREE FUNCTIONS
    IS A DOUBLE FREE. `CxSmallSort.o` defines D2, D1 and D0 — c++filt reads all
    three as `CxSmallSort::~CxSmallSort()` — and its table is { 0, &typeinfo,
    D1, D0 }: slot 0 the COMPLETE-object destructor, slot 1 the DELETING one.
    Flattened by name, both slots pointed at the one recovered destructor, the
    deleting D0. `CxSmallSort::Delete` calls slot 0 and then frees the object
    with MeMemoryAPI.destroy, so every McdSpaceDestroy freed the space twice
    (../proven.txt STRUCTOR-VARIANTS). UT2004 never destroys an McdSpace.

    The plain flattened name stays with the variant `real_symbol_of` in
    ghidra_clean already gives it — the first in `nm`'s default (name) order,
    D0 before D1 before D2 and C1 before C2 — so an object that recovers one
    function per name keeps every name it had. Every OTHER variant gets the
    ABI's word for it, `Foo__dtor_complete_Foo`. ghidra_clean emits a variant
    under that name only where the dump holds one body per variant; a table
    slot naming one it did not emit fails to COMPILE, loudly."""
    rows = []
    for line in run('nm', '--defined-only', '-n', obj).splitlines():
        p = line.split()
        if len(p) >= 3 and p[-2] in 'TtWw':
            rows.append(p[-1])
    if not rows:
        return {}, {}
    dem = run('c++filt', *rows).split('\n')
    groups = {}
    for mangled, d in zip(rows, dem):
        base = d.split('(')[0].strip()
        groups.setdefault(base, []).append(mangled)
    names, by_short = {}, {}
    for base, syms in groups.items():
        if len(syms) < 2 or not all(structor_kind(s) for s in syms):
            continue
        plain = min(syms)
        cls = re.sub(r'::[^:]*$', '', base)
        leaf = re.sub(r'.*::', '', base).lstrip('~')
        for s in syms:
            if s != plain:
                names[s] = (re.sub(r'[^A-Za-z0-9_]', '_', cls.replace('::', '__'))
                            + '__%s_%s' % (_VARIANT_WORD[structor_kind(s)], leaf))
        by_short[re.sub(r'.*::', '', base)] = (base, syms)
    return names, by_short


def defined_symbols(obj):
    """mangled -> flattened C name our recovered source defines it as."""
    rows = []
    for line in run('nm', '--defined-only', obj).splitlines():
        p = line.split()
        if len(p) >= 3 and p[-2] in 'TtWw':
            rows.append(p[-1])
    if not rows:
        return {}
    dem = run('c++filt', *rows).split('\n')
    variants, _ = structor_variants(obj)
    out = {}
    for mangled, d in zip(rows, dem):
        if mangled in variants:
            out[mangled] = 'kd_' + variants[mangled]
            continue
        base = d.split('(')[0].strip()
        # A destructor is `Foo::~Foo`. Replacing '::' first and then scrubbing
        # non-identifier characters turns the tilde into a third underscore —
        # `kd_CxSmallSort___CxSmallSort` — while ghidra_clean flattens the same
        # name to `kd_CxSmallSort__dtor_CxSmallSort`, so the vtable slot
        # referenced a function that does not exist. Use the same rule in both
        # places.
        flat = re.sub(r'\b([A-Za-z_]\w*)::~([A-Za-z_]\w*)', r'\1__dtor_\2', base)
        out[mangled] = 'kd_' + re.sub(r'[^A-Za-z0-9_]', '_', flat.replace('::', '__'))
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('object')
    ap.add_argument('-o', '--output', required=True)
    args = ap.parse_args()

    obj = args.object
    sect = cxx_sections(obj)
    if not any(sect.values()):
        open(args.output, 'w').write('/* no C++ ABI data in this object */\n')
        print(f'{args.output}: none')
        return

    defined = defined_symbols(obj)
    out, externs, n = [], set(), 0
    out.append('/* C++ ABI data (vtable / typeinfo / type string), re-emitted from the')
    out.append(' * original object by tools/gen_vtables.py. Layout is fixed by the Itanium')
    out.append(' * ABI; slot contents come from the relocation records. `weak` because the')
    out.append(' * originals are COMDAT. */')
    out.append('')

    # Which C++ ABI objects does THIS object define? A derived class's typeinfo
    # points at its base's, which normally lives in a different object
    # (keaMatrix_PcSparse references _ZTI9keaMatrix, defined in keaMatrix.o).
    # Referencing it without a declaration is an undeclared identifier.
    local_zti = set(sect['ZTI'])
    local_zts = set(sect['ZTS'])
    ext_abi = set()

    def abi_ref(kind, cls):
        """`kd_ZTI<cls>` / `kd_ZTS<cls>`, declaring it extern if not ours."""
        if kind == 'ZTI' and cls not in local_zti:
            ext_abi.add(('ZTI', cls))
        elif kind == 'ZTS' and cls not in local_zts:
            ext_abi.add(('ZTS', cls))
        return f'kd_{kind}{cls}'

    def cname(sym):
        """C identifier to use for a symbol referenced by a slot."""
        if sym in defined:
            return defined[sym]
        safe = 'kd_ext_' + re.sub(r'[^A-Za-z0-9_]', '_', sym)
        externs.add((safe, sym))
        return safe

    body = []
    for cls, s in sorted(sect['ZTS'].items()):
        data = section_data(obj, s)
        text = data.split(b'\0')[0].decode('ascii', 'replace')
        body.append(f'KD_WEAK_DATA const char kd_ZTS{cls}[]')
        body.append(f'    KD_MANGLED("_ZTS{cls}") = "{text}";')
        body.append('')
        n += 1

    for cls, s in sorted(sect['ZTI'].items()):
        rel = section_relocs(obj, s)
        entries = []
        for off in sorted(rel):
            sym = rel[off]
            if sym.startswith('_ZTVN10__cxxabiv1'):
                # Points 8 bytes into the abi's own type_info vtable.
                entries.append(f'(const void *)((const char *)&{cname(sym)}[0] + 8)')
            elif sym.startswith('_ZTS'):
                entries.append(f'(const void *){abi_ref("ZTS", sym[4:])}')
            elif sym.startswith('_ZTI'):
                entries.append(f'(const void *){abi_ref("ZTI", sym[4:])}')
            else:
                entries.append(f'(const void *)&{cname(sym)}')
        body.append(f'KD_WEAK_DATA const void *kd_ZTI{cls}[{len(entries)}]')
        body.append(f'    KD_MANGLED("_ZTI{cls}") = {{')
        body.append('        ' + ',\n        '.join(entries))
        body.append('    };')
        body.append('')
        n += 1

    for cls, s in sorted(sect['ZTV'].items()):
        data = section_data(obj, s)
        rel = section_relocs(obj, s)
        slots = (len(data) or (max(rel) + 4 if rel else 0)) // 4
        entries = []
        for i in range(slots):
            off = i * 4
            sym = rel.get(off)
            if sym is None:
                entries.append('(const void *)0')          # offset-to-top
            elif sym.startswith('_ZTI'):
                entries.append(f'(const void *){abi_ref("ZTI", sym[4:])}')
            else:
                entries.append(f'(const void *)&{cname(sym)}')
        body.append(f'KD_WEAK_DATA const void *kd_ZTV{cls}[{len(entries)}]')
        body.append(f'    KD_MANGLED("_ZTV{cls}") = {{')
        body.append('        ' + ',\n        '.join(entries))
        body.append('    };')
        body.append('')
        n += 1

    if ext_abi:
        out.append('/* C++ ABI objects defined in OTHER objects (a base class\'s'
                   ' typeinfo) */')
        for kind, cls in sorted(ext_abi):
            if kind == 'ZTS':
                out.append(f'extern const char kd_ZTS{cls}[] KD_MANGLED("_ZTS{cls}");')
            else:
                out.append(f'extern const void *kd_ZTI{cls}[] KD_MANGLED("_ZTI{cls}");')
        out.append('')

    if externs:
        out.append('/* symbols the tables point at that this object does not define */')
        for safe, sym in sorted(externs):
            if sym.startswith('_ZTVN10__cxxabiv1'):
                out.append(f'extern const void *{safe}[] KD_MANGLED("{sym}");')
            else:
                out.append(f'extern void {safe}(void) KD_MANGLED("{sym}");')
        out.append('')

    open(args.output, 'w').write('\n'.join(out + body) + '\n')
    print(f'{args.output}: {n} C++ ABI object(s)')


if __name__ == '__main__':
    main()
