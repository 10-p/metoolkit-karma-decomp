#!/usr/bin/env python3
"""
gen_prelude.py — generate the per-object prelude skeleton for a Karma object.

The prelude is the one hand-written part of recovering an object. Everything it
needs is machine-readable, and the two mistakes that are easy to make by hand —
guessing a static's value, and guessing a C++ mangled name — are exactly the two
things this tool reads straight out of the binary.

It emits:
  * `#include` suggestions, by finding which metoolkit header declares each import
  * extern declarations for imports, with the demangled signature as a comment and
    a KD_MANGLED() asm label for C++ ones (the raw name, verbatim, never inferred)
  * definitions for file-scope statics, with values READ from .data/.rodata
  * explicit TODO markers for .bss statics, whose values come from a C++ static
    constructor rather than from the section bytes

Output is a starting point, not a finished file: anything marked TODO needs a
human. But nothing it emits is a guess.
"""
import argparse
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import dwarf_structs
import kd_paths                                             # noqa: E402

# libc / compiler-runtime imports that need no declaration from us.
IGNORED_IMPORTS = {
    '__gxx_personality_v0', '__cxa_pure_virtual', '_Unwind_Resume',
    '__divdi3', '__udivdi3', '__fixunssfdi', '_GLOBAL_OFFSET_TABLE_',
    'memcpy', 'memset', 'malloc', 'free', 'calloc', 'realloc', 'abort', 'exit',
    'printf', 'fprintf', 'sprintf', 'snprintf', 'sqrtf', 'sqrt', 'fabs', 'fabsf',
    'stderr', 'stdout',
    # MSVC's x87 run time, called by the revisions lifted out of MSVC binaries (kd_compat.h maps it to asin).
    '_CIasin',
}

# Imports whose C shape is FIXED BY THE ITANIUM C++ ABI, so it is read off the
# mangled name rather than looked up in kd_protos*.h — which has no entry for
# any of them, because they are the runtime's, not MathEngine's.
#
# WITHOUT THIS THE FALLBACK BELOW EMITS `extern int f()`, AND THAT IS NOT
# HARMLESS OFF i386. On i386 cdecl a call to `int f()` and a call to
# `void f(void *)` assemble to the same three instructions, so every gate in
# this project reads green. On wasm32 a function's signature is part of its
# TYPE: wasm-ld sees `(i32) -> i32` here against libc++'s `(i32) -> void`,
# warns "function signature mismatch", and REPLACES THE CALL WITH A TRAPPING
# STUB. `CxSmallSort::Delete()` — the broad-phase space's destructor, squarely
# on the engine's path — then dies with `RuntimeError: unreachable` the first
# time a space is torn down. Reproduced end to end in a two-file test before
# this table was written; see HANDOVER.md §6c.
#
# `{n}` is the C identifier; the KD_MANGLED asm name carries the real symbol.
ITANIUM_ABI_FUNCS = {
    '_Znwj':  'void *{n}(unsigned int)',    # operator new(unsigned int)
    '_Znaj':  'void *{n}(unsigned int)',    # operator new[](unsigned int)
    '_ZdlPv': 'void {n}(void *)',           # operator delete(void *)
    '_ZdaPv': 'void {n}(void *)',           # operator delete[](void *)
}


def run(*cmd):
    return subprocess.run(cmd, capture_output=True, text=True).stdout


def demangle(name):
    out = run('c++filt', name).strip()
    return out if out else name


def nm_rows(obj):
    """(value, size, kind, name) for every symbol; size may be None."""
    rows = []
    for line in run('nm', '--print-size', '--defined-only', obj).splitlines():
        p = line.split()
        if len(p) == 4:
            rows.append((int(p[0], 16), int(p[1], 16), p[2], p[3]))
        elif len(p) == 3:
            rows.append((int(p[0], 16), None, p[1], p[2]))
    return rows


def undefined(obj):
    names = []
    for line in run('nm', '--undefined-only', obj).splitlines():
        p = line.split()
        if p and p[-1] not in IGNORED_IMPORTS:
            names.append(p[-1])
    return sorted(set(names))


_data_decl_cache = {}
_dies_cache = {}


def _dies(obj):
    """readelf per static adds up — four DWARF lookups now run over the same
    object. Same parse, memoised for the life of the process."""
    if obj not in _dies_cache:
        _dies_cache[obj] = dwarf_structs.parse(obj)
    return _dies_cache[obj]


def extern_data_declaration(corpus, name):
    """`extern void *poolstack[3];` for an imported DATA symbol, from DWARF.

    An undefined symbol that is a VARIABLE has no prototype in kd_protos.h —
    that header is functions only — so it used to fall through to
    `/* TODO: declare X */` and the object failed to compile. keaMemory, the
    solver's allocator, imports four of them (`pool_ptr`, `pool_max`,
    `poolstack`, `poolstack_ptr`) and failed on nothing else.

    The type is not guessed. The object that DEFINES the symbol carries a
    DW_TAG_variable DIE for it with a full type chain, and dwarf_structs
    already renders that as a C declarator. `poolstack` comes back as
    `void *poolstack[3]`, which is the array `keaPushPoolFrame` indexes.

    THE SIZE CHECK IS THE POINT. A declaration that disagrees with the shipped
    object about how big a symbol is does not fail to compile — it silently
    reads or writes the wrong number of bytes at link time, which is the class
    of defect this project treats as worse than not compiling. So the DWARF
    declarator is accepted only when the type's size matches the `st_size` the
    defining object records, and a mismatch returns None (the caller emits the
    TODO, as before). Returns None rather than a guess whenever the defining
    object cannot be found, carries no DWARF, or names no such variable."""
    key = (corpus, name)
    if key in _data_decl_cache:
        return _data_decl_cache[key]
    _data_decl_cache[key] = None
    if not corpus or not os.path.isdir(corpus):
        return None

    # Find the object that defines `name` as an OBJECT (data), not a function.
    owner = size = None
    for fn in sorted(os.listdir(corpus)):
        if not fn.endswith('.o'):
            continue
        path = os.path.join(corpus, fn)
        for line in run('readelf', '-sW', path).splitlines():
            p = line.split()
            # num: value size type bind vis ndx name
            if len(p) >= 8 and p[3] == 'OBJECT' and p[6] != 'UND' and p[7] == name:
                owner, size = path, int(p[2])
                break
        if owner:
            break
    if not owner:
        return None

    dies = dwarf_structs.parse(owner)
    ref = None
    for die in dies.values():
        if die['tag'] != 'DW_TAG_variable':
            continue
        if die['attrs'].get('DW_AT_name') != name:
            continue
        t = die['attrs'].get('DW_AT_type')
        m = re.search(r'<0x([0-9a-f]+)>', t) if t else None
        if m:
            ref = int(m.group(1), 16)
        break
    if ref is None:
        return None

    decl = dwarf_structs.declarator(dies, ref, name)
    got = dwarf_structs.type_size(dies, ref)
    if got is None or got != size:
        return None
    _data_decl_cache[key] = (f'extern {decl};', os.path.basename(owner), size)
    return _data_decl_cache[key]


def dwarf_array_alias(obj, names, size, c_name, qual):
    """Give a byte-exact static the TYPE its DWARF says it has.

    The fallback for a static with real data emits its bytes, which is exact and
    carries no guess about the element type — and that is the right default. But
    it loses the shape, so code that indexes the table stops compiling:

        static const unsigned char McdSphereDebugDraw__sphereDraw[576] = {...};
        (int)McdSphereDebugDraw__sphereDraw[0][0]      /* subscripted value is
                                                          neither array nor
                                                          pointer nor vector */

    The DWARF says `const MeReal sphereDraw[24][2][3]` — 576 bytes, matching the
    symbol exactly. So keep the bytes, which cannot be wrong, and alias them at
    the declared type rather than re-rendering 144 floats and inviting a
    rounding question that does not need to exist:

        #define X (*(const MeReal (*)[24][2][3])(const void *)X_kdbytes)

    `X[0][0]` is then a `MeReal[3]` that decays to a pointer, which is what the
    code is doing with it. Returns None unless the element type is a plain named
    type and every dimension is known, so anything unusual keeps the bytes and
    the honest compile error."""
    dies = _dies(obj)
    # The ELF symbol for a function-local static is mangled
    # (`_ZZ18McdSphereDebugDrawE10sphereDraw`); DWARF names it `sphereDraw`. Try
    # both, and require exactly ONE size-matching DIE — two locals of the same
    # name in different functions would otherwise pick an arbitrary one.
    hits = []
    for die in dies.values():
        if die['tag'] != 'DW_TAG_variable':
            continue
        if die['attrs'].get('DW_AT_name') not in names:
            continue
        t = die['attrs'].get('DW_AT_type')
        m = re.search(r'<0x([0-9a-f]+)>', t) if t else None
        if not m:
            continue
        r = int(m.group(1), 16)
        if dwarf_structs.type_size(dies, r) == size:
            hits.append(r)
    if len(hits) != 1:
        return None
    ref = hits[0]

    # Peel qualifiers to the array itself.
    cur = ref
    for _ in range(8):
        d = dies.get(cur)
        if d is None:
            return None
        if d['tag'] == 'DW_TAG_array_type':
            break
        if d['tag'] not in ('DW_TAG_const_type', 'DW_TAG_volatile_type',
                            'DW_TAG_typedef'):
            return None
        t = d['attrs'].get('DW_AT_type')
        m = re.search(r'<0x([0-9a-f]+)>', t) if t else None
        cur = int(m.group(1), 16) if m else None
    else:
        return None

    dims = dwarf_structs.array_dims(dies, cur)
    if not dims or any(x is None for x in dims):
        return None
    t = dies[cur]['attrs'].get('DW_AT_type')
    m = re.search(r'<0x([0-9a-f]+)>', t) if t else None
    elem = dwarf_structs.type_name(dies, int(m.group(1), 16)) if m else None
    # The element type may carry its own `const` — `const MeReal x[24][2][3]`
    # puts it on the element, not the array. Accept that spelling and do not
    # also prepend the section's qualifier, so the cast reads `const MeReal`
    # rather than `const const MeReal`.
    em = re.fullmatch(r'(const\s+)?([A-Za-z_]\w*)', elem or '')
    if not em:
        return None
    elem = ('const ' + em.group(2)) if (em.group(1) or qual.strip() == 'const') \
           else em.group(2)
    shape = ''.join('[%d]' % n for n in dims)
    return (f'#define {c_name} '
            f'(*({elem} (*){shape})(const void *){c_name}_kdbytes)')


def dwarf_local_static_owner(obj, base, size):
    """Which function owns gcc's `nxt.0` — read from the DWARF, not guessed.

    A C function-local static gets no mangling from gcc 3.2: `static const int
    nxt[3]` inside `MeQuaternionFromTM` becomes the ELF symbol `nxt.0`, and the
    function's name appears nowhere in it. Ghidra does not have that problem —
    the DWARF DIE is a CHILD of the enclosing DW_TAG_subprogram — so it prints
    `MeQuaternionFromTM::nxt`, which ghidra_clean flattens to
    `MeQuaternionFromTM__nxt`.

    Without the same lookup the prelude defines `nxt_0`, the body references
    `MeQuaternionFromTM__nxt`, and the object fails on a name that IS declared,
    under a spelling nothing produces. The C++-mangled spelling
    (`_ZZ18McdSphereDebugDrawE10sphereDraw`) already resolves through demangle();
    this is the C half of the same thing.

    Requires exactly ONE size-matching hit: two functions with a local static of
    the same name would otherwise pick an arbitrary one, and the `.N`
    discriminator is not a reliable index into anything."""
    dies = _dies(obj)
    hits = []
    for d in dies.values():
        if d['tag'] != 'DW_TAG_subprogram':
            continue
        fn = d['attrs'].get('DW_AT_name')
        if not fn:
            continue
        stack = list(d['children'])
        while stack:
            c = stack.pop()
            if c['tag'] == 'DW_TAG_subprogram':
                continue                # a nested function owns its own locals
            if (c['tag'] == 'DW_TAG_variable'
                    and c['attrs'].get('DW_AT_name') == base):
                t = c['attrs'].get('DW_AT_type')
                m = re.search(r'<0x([0-9a-f]+)>', t) if t else None
                if m and dwarf_structs.type_size(dies, int(m.group(1), 16)) == size:
                    hits.append(fn)
            stack.extend(c['children'])
    return hits[0] if len(set(hits)) == 1 else None


def dwarf_scalar_alias(obj, names, size, c_name, qual):
    """The scalar half of dwarf_array_alias, and for the same reason.

    A four-byte static with real bytes in it renders as `static float x =
    1.1210387714598537e-44f`, which is byte-exact and type-wrong: the bytes are
    the integer 8. Nothing catches that until the code does something a float
    cannot do — `firstfd->next`, `output.style`, `nxt[i]` as an index — and by
    then the reading is already wrong rather than merely unspelled.

    Keep the bytes, which cannot be wrong, and alias them at the type the
    object's own DWARF declares. Declines on anything that is not a plain named
    type or a pointer to one, so an aggregate keeps the honest compile error."""
    dies = _dies(obj)
    hits = []
    for die in dies.values():
        if die['tag'] != 'DW_TAG_variable':
            continue
        if die['attrs'].get('DW_AT_name') not in names:
            continue
        t = die['attrs'].get('DW_AT_type')
        m = re.search(r'<0x([0-9a-f]+)>', t) if t else None
        if m and dwarf_structs.type_size(dies, int(m.group(1), 16)) == size:
            hits.append(int(m.group(1), 16))
    if len(hits) != 1:
        return None
    spelled = dwarf_structs.type_name(dies, hits[0])
    if not spelled:
        return None
    # `const int`, `struct MeProfileFrameData *`, `MeProfileLogModes_enum` — a
    # named type with at most one level of pointer. An array is dwarf_array_alias'
    # job and a bare `struct {...}` has no spelling to cast to.
    m = re.fullmatch(r'(const\s+|volatile\s+)*((?:struct|union|enum)\s+)?'
                     r'([A-Za-z_]\w*)\s*(\*?)', spelled.strip())
    if not m:
        return None
    inner = f'{m.group(2) or ""}{m.group(3)}{" " + m.group(4) if m.group(4) else ""}'
    if qual.strip() == 'const' or (m.group(1) or '').strip() == 'const':
        inner = 'const ' + inner
    return f'#define {c_name} (*({inner} *)(void *){c_name}_kdbytes)'


def dwarf_static_declaration(obj, name, size, as_name=None):
    """`MeFAssetCreateFromFile MeFAssetCreateFunc[1]` for a file-scope static.

    `as_name` renders the declarator under a different identifier — the `kd_`
    spelling an EXPORTED symbol is defined as — without touching the lookup,
    which is still by the symbol's real name.

    The fallback for a .data/.bss static is a guess from its BYTES, and for a
    four-byte slot of zeros that guess is `static float x = 0.0f;`. For a
    function-pointer hook — which is what a zeroed .data word usually is, since
    something installs it at run time — that is wrong in a way that stops the
    object compiling the moment the code calls through it:

        MeFAssetCreateFunc      declared  static float
        (*MeFAssetCreateFunc[0])(...)     "subscripted value is neither array
                                           nor pointer nor vector"

    The object's OWN DWARF says exactly what it is, array extent included, and
    that is the same source the imported-symbol path already uses. Restricted to
    ALL-ZERO bytes, so a static with a real initialiser keeps the byte-exact
    rendering and nothing is lost to a prettier type."""
    dies = _dies(obj)
    for die in dies.values():
        if die['tag'] != 'DW_TAG_variable':
            continue
        if die['attrs'].get('DW_AT_name') != name:
            continue
        t = die['attrs'].get('DW_AT_type')
        m = re.search(r'<0x([0-9a-f]+)>', t) if t else None
        if not m:
            return None
        ref = int(m.group(1), 16)
        if dwarf_structs.type_size(dies, ref) != size:
            return None
        return dwarf_structs.declarator(dies, ref, as_name or name)
    return None


def section_bytes(obj, section):
    tmp = os.path.join(kd_paths.SCRATCH, f'.kd_sect_{os.getpid()}.bin')
    r = subprocess.run(['objcopy', '-O', 'binary', f'--only-section={section}', obj, tmp],
                       capture_output=True)
    if r.returncode != 0 or not os.path.exists(tmp):
        return b''
    data = open(tmp, 'rb').read()
    os.unlink(tmp)
    return data


def section_relocs(obj, section):
    """{offset: symbol} for a section's relocation records."""
    out = run('objdump', '-r', f'--section={section}', obj)
    rel = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) >= 3 and re.match(r'^[0-9a-f]{8}$', p[0]):
            rel[int(p[0], 16)] = p[2]
    return rel


def text_symbol_at(obj, offset):
    """Which .text function starts at `offset`? (for R_386_32 against .text)"""
    best = None
    for value, size, kind, name in nm_rows(obj):
        if kind in 'tT' and value == offset:
            if best is None or kind == 'T':
                best = name
    return best


_reloc_off_cache = {}


def _relocated_range(obj, sect, value, size):
    """Does any relocation land in [value, value+size) of `sect`?"""
    key = (obj, sect)
    if key not in _reloc_off_cache:
        offs, cur = set(), None
        for line in run('readelf', '-rW', obj).splitlines():
            m = re.match(r"Relocation section '(\S+)'", line)
            if m:
                cur = m.group(1)[4:] if m.group(1).startswith('.rel') else m.group(1)
                continue
            m = re.match(r'([0-9a-f]{8})\s+\S+\s+R_386', line)
            if m and cur == sect:
                offs.add(int(m.group(1), 16))
        _reloc_off_cache[key] = offs
    return any(value <= o < value + size for o in _reloc_off_cache[key])


def exported_data_definition(obj, name, value, size, sect, data, c_name, sections):
    """Rebuild an EXPORTED data symbol as a C definition.

    These are globals the object publishes — MeMemoryAPI, MeDebugDrawAPI,
    MdtContactInvalidID. Dropping them makes the archive lose the symbol and
    every user of it fails to link, which is exactly what happened.

    Raw bytes are not enough: MeMemoryAPI is 24 bytes of ZEROES plus six
    R_386_32 relocations against .text, i.e. a table of function pointers whose
    targets live only in the relocation records. So read those too.

    A relocation can also point at a SECTION rather than a symbol, which is what
    the linker gets for a string or float constant that never had a name of its
    own. `(void *)&.rodata` is not C. The bytes are in the object and the addend
    says where, so the section is materialised alongside the table and the entry
    points into it. `sections` collects what has to be emitted.

    ★ AND THE SLOT TYPE IS NOT ALWAYS `void *`, WHICH IS AN LP64 DEFECT THIS
    EMITTED FOR THE PROJECT'S WHOLE LIFE. A symbol whose slots carry NO
    relocation is not a pointer table at all — it is plain data that happens to
    be 4 bytes wide per word:

        /* MstUniverseDefaultSizes — EXPORTED .rodata symbol, 36 bytes */
        void *kd_MstUniverseDefaultSizes[9] = { (void *)0x64u, (void *)0x1f4u, ... };

    `MstTypes.h` declares it `extern const MstUniverseSizes` — seven ints and
    two floats, THIRTY-SIX BYTES ON EVERY TARGET, with no pointer in it. As
    `void *[9]` that is 36 bytes at i386 and **72 at LP64**, so a consumer
    reading it as the struct takes field 0 from the low half of slot 0, field 1
    from the HIGH half — zero — field 2 from slot 1, and so on. Every other
    field reads 0. Measured: `CxSmallSort::New` received `nobj=0 npairs=0`,
    returned NULL, and `McdSpaceAxisSortCreate` wrote through it.

    `has_ptr` is the discriminator and it is authoritative rather than inferred:
    a slot holding a real address HAS a relocation in this object, one holding
    an integer has none. `readelf -r` says the same thing from outside
    (McdGjkBinarySubset 2, MstUniverseDefaultSizes 0).

    i386 stays byte-identical by construction — 4 * N either way, same bytes,
    same alignment, same section — which is the acceptance test."""
    entries, has_ptr = reloc_entries(obj, value, size, sect, data, sections,
                                     'kd_exp')
    n = len(entries)
    lines = [f'/* {name} — EXPORTED {sect} symbol, {size} bytes'
             + (', rebuilt from relocations */' if has_ptr else ' */')]
    # An asm label keeps our spelling from clashing with the public header's
    # declaration, exactly as for exported functions.
    if has_ptr:
        slot, init = 'void *', entries
    else:
        # No relocation in any slot: plain data, 4 bytes per word on every
        # target this builds for. See the header of this function.
        slot, init = 'MeU32 ', [e.replace('(void *)', '') for e in entries]
    lines.append(f'{slot}kd_{c_name}[{n}] KD_MANGLED("{name}") = {{')
    lines.append('    ' + ', '.join(init))
    lines.append('};')
    return '\n'.join(lines)


def reloc_entries(obj, value, size, sect, data, sections, prefix):
    """One C initialiser per 4-byte slot, with relocations APPLIED.

    A pointer table in `.data`/`.rodata` holds nothing useful in its bytes: the
    addresses only exist in the relocation records, and the bytes are addends.
    Emitting them raw produces a table of small integers that the code then
    dereferences.

    Factored out of exported_data_definition because file-scope STATICS need it
    too and did not have it — see static_reloc_definition."""
    rel = section_relocs(obj, sect)
    entries, has_ptr = [], False
    for off in range(value, value + (size or 0), 4):
        if off in rel:
            has_ptr = True
            addend = struct.unpack('<I', data[off:off + 4])[0] if off + 4 <= len(data) else 0
            target = rel[off]
            if target == '.text':
                fn = text_symbol_at(obj, addend)
                entries.append(f'(void *)&{fn}' if fn else f'/* .text+0x{addend:x} */ 0')
            elif target.startswith('.'):
                c = prefix + re.sub(r'\W', '_', target)
                sections[target] = c
                entries.append(f'(void *)&{c}[0x{addend:x}]')
            else:
                entries.append(f'(void *)&{target}')
        else:
            word = struct.unpack('<I', data[off:off + 4])[0] if off + 4 <= len(data) else 0
            entries.append(f'(void *)0x{word:x}u')
    return entries, has_ptr


def static_reloc_definition(obj, name, value, size, sect, data, c_name, sections):
    """A file-scope static that is a POINTER TABLE, rebuilt from relocations.

    THIS ONE CRASHED A REAL BUILD, which is why it is worth the words.
    MeFileSearch's `MeDefaultFileLocations` is `const char *[22]`, the list of
    directory prefixes every metoolkit file open searches. Its 88 bytes of
    `.rodata` are 21 relocation addends —

        00000000 01000000 0c000000 1a000000 ...

    — string-table OFFSETS, not addresses. Emitted raw, as
    `static const unsigned char MeDefaultFileLocations[88]`, the search loop
    walks 0, 1, 0xc, 0x1a ... as if they were `char *`, hands them to the file
    opener, and the engine segfaults inside `fread` while loading its `.ka`
    assets — before a match starts, with a backtrace pointing at shipped code.

    The exported-data path has done this correctly since the `.ka` cluster
    landed; the statics path never did, because a static that is a pointer table
    had not come up. Only ONE object in the corpus is affected in a build
    (MeFileSearch); MeAssetDBXMLIO has four such statics and is quarantined,
    version.o has one and has no dump.

    Nothing is guessed: the target and addend both come from the relocation
    records, exactly as for the exported case."""
    entries, has_ptr = reloc_entries(obj, value, size, sect, data, sections,
                                     'kd_rel')
    if not has_ptr:
        return None                      # not a pointer table; keep the bytes
    qual = 'const ' if sect == '.rodata' else ''
    head = [f'/* {name}  ({sect}+0x{value:x}, {size} bytes) — POINTER TABLE,',
            ' * rebuilt from this object\'s relocation records. The bytes alone are',
            ' * addends and dereferencing them segfaults; see static_reloc_definition. */']
    # Prefer the DWARF's own declaration and give it the relocated initialiser.
    # The two halves fix different things and BOTH are needed: MeAssetDBXMLIO's
    # `MeFAssetCreateFunc` is a function-pointer hook, so a `void *` table makes
    # `(*MeFAssetCreateFunc[0])(...)` "called object is not a function", while
    # the DWARF declaration on its own has no initialiser and leaves the hook
    # NULL — compiling, and then calling through it.
    decl = dwarf_static_declaration(obj, name, size)
    if decl:
        return '\n'.join(head + [f'static {qual}{decl} = {{',
                                 '    ' + ', '.join(entries), '};'])
    return '\n'.join(head + [f'static {qual}void *{c_name}[{len(entries)}] = {{',
                             '    ' + ', '.join(entries), '};'])


def declared_names(umbrella, include_dir):
    """Every function name the umbrella declares, AFTER preprocessing.

    Grepping header text is not enough: metoolkit declares whole families
    through macros. McdBox.h contains only

        MCD_DECLARE_GEOMETRY_TYPE(McdBox);

    which expands to McdBoxGetBSphere, McdBoxGetMassProperties and friends. A
    textual search finds none of them, so the prelude re-declares them with
    simplified types and the translation unit fails with "conflicting types".

    One preprocessor run over the umbrella settles it for every object; the
    result is cached because it does not change between objects."""
    if not umbrella or not os.path.exists(umbrella):
        return set()
    # Keyed on every header beside the umbrella, not on the umbrella alone: it includes MdtSkeletalGlm.h from
    # there, and an edit to that file must not be answered from a cache made before it.
    d = os.path.dirname(os.path.abspath(umbrella))
    stamp = max(os.path.getmtime(os.path.join(d, f)) for f in os.listdir(d) if f.endswith('.h'))
    cache = os.path.join(kd_paths.SCRATCH, f'.kd_declared_{stamp:.0f}.txt')
    if os.path.exists(cache):
        return set(open(cache).read().split())
    inc = include_dir or ''
    args = ['gcc', '-m32', '-E', '-P', '-DLINUX', '-x', 'c', umbrella,
            '-I' + os.path.dirname(umbrella), '-I' + inc]
    for d in ('McdCommon', 'McdPrimitives', 'McdFrame', 'MeGlobals',
              'MdtBcl', 'MdtKea', 'Mst', 'MeApp'):
        args.append('-I' + os.path.join(inc, d))
    out = subprocess.run(args, capture_output=True, text=True).stdout
    names = set(re.findall(r'\b([A-Za-z_]\w*)\s*\(', out))
    try:
        open(cache, 'w').write('\n'.join(sorted(names)))
    except OSError:
        pass
    return names


def _split_top(text):
    """Split a parameter list at top-level commas."""
    out, depth, cur = [], 0, ''
    for ch in text:
        if ch in '([':
            depth += 1
        elif ch in ')]':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur)
            cur = ''
        else:
            cur += ch
    out.append(cur)
    return [x.strip() for x in out]


def dwarf_type_size(obj, name):
    """Bytes of the named aggregate, from this object's own DWARF, or None."""
    dies = _dies(obj)
    for die in dies.values():
        if die['tag'] not in ('DW_TAG_structure_type', 'DW_TAG_class_type',
                              'DW_TAG_union_type', 'DW_TAG_typedef'):
            continue
        if die['attrs'].get('DW_AT_name') != name:
            continue
        if die['tag'] == 'DW_TAG_typedef':
            ref = re.search(r'<0x([0-9a-f]+)>', die['attrs'].get('DW_AT_type', ''))
            return dwarf_structs.type_size(dies, int(ref.group(1), 16)) if ref else None
        bs = die['attrs'].get('DW_AT_byte_size')
        return int(bs.split()[0]) if bs else None
    return None


def real_aggregate_types(proto, dem, obj):
    """`kd_agg92` back to `MdtKeaConstraints`, from the DEMANGLED signature.

    `kd_aggNN` is gen_protos' opaque stand-in for an aggregate passed BY VALUE,
    and it exists because kd_protos.h is FLAT — it declares no typedefs, because
    Ghidra's C parser rejects metoolkit's headers (HANDOVER.md 5). A prelude is
    not flat: it is compiled in a translation unit that already has kd_types.h
    and kd_karma.h, so the stand-in buys nothing there and costs something real.

    What it costs is `collapse_outgoing_aggregate_copy`. That pass replaces
    Ghidra's word-by-word marshalling with the SOURCE aggregate, and the source
    has its true type — so against a `kd_agg92` parameter the collapsed call is
    "incompatible type for argument 2" and the pass cannot be used at all.
    `MdtWorld` was only ever collapsible because ITS callee,
    MdtKeaAddConstraintForces, is declared by a PUBLIC header with the real
    types and the stand-in is used only to SIZE the parameter.
    `keaFunctions::checkPrintDebugInput` is a C++ method with no public
    declaration, and it is what keeps the solver DRIVER from compiling.

    The real names are in the demangling, positionally:

        proto  int checkPrintDebugInput(void *, kd_agg92, kd_agg76, void *, int)
        dem    keaFunctions::checkPrintDebugInput(MdtKeaConstraints,
                   MdtKeaParameters, MdtKeaBody const* const*, int)

    with the extra leading `void *` being `this`. THE SIZE CHECK IS WHAT MAKES
    THE POSITIONAL MATCH SAFE: the name taken from the demangling must be a type
    this object's own DWARF gives exactly NN bytes. A misalignment by one
    parameter therefore does not silently produce a call with the wrong stack —
    it fails the check and the whole substitution declines, leaving the
    stand-ins and the error that goes with them."""
    if 'kd_agg' not in proto:
        return proto
    m = re.match(r'^(.*?)\(([^()]*)\)\s*;?\s*$', proto.strip(), re.S)
    d = re.match(r'^.*?\((.*)\)\s*(?:const\s*)?$', dem.strip(), re.S)
    if not (m and d):
        return proto
    pp, dp = _split_top(m.group(2)), _split_top(d.group(1))
    if dp == ['']:
        dp = []
    if len(pp) == len(dp) + 1:
        dp = [None] + dp                      # `this`
    elif len(pp) != len(dp):
        return proto
    for i, t in enumerate(pp):
        agg = re.fullmatch(r'kd_agg(\d+)', t)
        if not agg:
            continue
        real = dp[i]
        if not real or not re.fullmatch(r'[A-Za-z_]\w*', real):
            return proto
        if dwarf_type_size(obj, real) != int(agg.group(1)):
            return proto
        pp[i] = real
    return '%s(%s);' % (m.group(1), ', '.join(pp))


def anonymous_struct_typedefs(umbrella, include_dir):
    """Names that are a typedef of an aggregate with NO tag of the same name.

    `MdtKea.h` writes `typedef struct { ... } MdtKeaDebugDataRequest;`, so in a
    translation unit that includes it `MdtKeaDebugDataRequest` is complete and
    `struct MdtKeaDebugDataRequest` is an incomplete type that shares nothing
    with it but a spelling. gcc 3.2 nevertheless puts that name on the STRUCT
    DIE, so dwarf_structs renders the declarator as `struct MdtKeaDebugDataRequest *`
    and the object fails on "invalid use of undefined type".

    The two facts that settle it are both in the preprocessed headers, which is
    the same source declared_names() already runs: the name appears after a
    `typedef`, and NO `struct X {`/`union X {` defines a tag of that name. Where
    a tag IS defined — everything kd_types.h emits — the `struct` spelling is
    correct and is left alone. Returns the set of names for which the keyword
    must be dropped; anything not in it keeps whatever DWARF said."""
    if not umbrella or not os.path.exists(umbrella):
        return set()
    cache = os.path.join(kd_paths.SCRATCH, f'.kd_anontd_{os.path.getmtime(umbrella):.0f}.txt')
    if os.path.exists(cache):
        return set(open(cache).read().split())
    inc = include_dir or ''
    argv = ['gcc', '-m32', '-E', '-P', '-DLINUX', '-x', 'c', umbrella,
            '-I' + os.path.dirname(umbrella), '-I' + inc]
    for d in ('McdCommon', 'McdPrimitives', 'McdFrame', 'MeGlobals',
              'MdtBcl', 'MdtKea', 'Mst', 'MeApp'):
        argv.append('-I' + os.path.join(inc, d))
    out = subprocess.run(argv, capture_output=True, text=True).stdout
    # kd_types.h is not in the umbrella and is included by every generated .c,
    # so its tags count too.
    types_h = os.path.join(os.path.dirname(umbrella), 'kd_types.h')
    if os.path.exists(types_h):
        out += open(types_h, errors='ignore').read()
    tags = set(re.findall(r'\b(?:struct|union)\s+(\w+)\s*\{', out))
    tds = set(re.findall(r'\}\s*(\w+)\s*;', out))
    names = tds - tags
    try:
        open(cache, 'w').write('\n'.join(sorted(names)))
    except OSError:
        pass
    return names


def header_declaring(name, include_dir):
    """Which metoolkit header declares `name`? (cheap grep; good enough)"""
    if not include_dir:
        return None
    for root, _, files in os.walk(include_dir):
        for f in files:
            if not f.endswith('.h'):
                continue
            try:
                txt = open(os.path.join(root, f), errors='ignore').read()
            except OSError:
                continue
            # Match a data declaration too, not just a function: MeMemoryAPI is
            # `extern MeMemoryAPIStruct MeMemoryAPI;` and an anchor on `NAME(`
            # misses it entirely, which then reads as an undeclared import.
            if re.search(r'\b' + re.escape(name) + r'\s*[;(\[]', txt):
                return f
    return None


CTOR_RE = re.compile(r'void\s+__static_initialization_and_destruction_0\b.*?\n\{(.*?)\n\}',
                     re.S)
STORE_RE = re.compile(r'^\s*([A-Za-z_]\w*)((?:\.\w+|\[\d+\])*)\s*=\s*([^;]+);\s*$')


def ctor_initialisers(dump_path):
    """Recover .bss statics' values from the C++ static constructor.

    gcc puts a file-scope object with a non-trivial initialiser in .bss and
    fills it at load time from __static_initialization_and_destruction_0, so the
    section bytes are all zero and the real values only exist as stores in that
    function. Returns {name: [(subscript, value), ...]} plus a flag for anything
    that is not a plain constant store."""
    try:
        txt = open(dump_path, errors='ignore').read()
    except OSError:
        return {}, False
    m = CTOR_RE.search(txt)
    if not m:
        return {}, False
    out, messy = {}, False
    for line in m.group(1).split('\n'):
        line = line.strip()
        if not line or line.startswith(('if', '}', '{', 'return', '/*')):
            continue
        sm = STORE_RE.match(line)
        if not sm:
            messy = True
            continue
        name, subscript, value = sm.group(1), sm.group(2), sm.group(3).strip()
        # Only plain numeric constants are safe to turn into an initialiser.
        if not re.fullmatch(r'-?[0-9.]+(?:[eE][-+]?\d+)?[fF]?', value):
            messy = True
            continue
        out.setdefault(name, []).append((subscript, value))
    return out, messy


def chunk_of(data, off, size):
    """The section bytes a static occupies, or b'' if they are not there."""
    return data[off:off + size] if size and off + size <= len(data) else b''


def render_value(data, off, size):
    """Best-effort literal for a static's initializer."""
    chunk = data[off:off + size] if size else b''
    if not chunk:
        return None, None
    if size == 4:
        f, = struct.unpack('<f', chunk)
        i, = struct.unpack('<i', chunk)
        return f'{f!r}f', f'float={f!r}  int={i}  bytes={chunk.hex()}'
    if size == 8:
        d, = struct.unpack('<d', chunk)
        return f'{d!r}', f'double={d!r}  bytes={chunk.hex()}'
    if size % 4 == 0 and size <= 64:
        floats = struct.unpack('<' + 'f' * (size // 4), chunk)
        return ('{ ' + ', '.join(f'{v!r}f' for v in floats) + ' }',
                f'as floats: {floats}  bytes={chunk.hex()}')
    return None, f'bytes={chunk.hex()}'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('object')
    ap.add_argument('-o', '--output')
    ap.add_argument('--include-dir', help='metoolkit include/ root, for #include hints')
    ap.add_argument('--dump', help='Ghidra .c dump, used to recover .bss statics '
                                   'from the C++ static constructor')
    ap.add_argument('--protos', help='kd_protos.h from tools/gen_protos.py, used to '
                                     'give C++-mangled imports a real signature')
    ap.add_argument('--corpus', help='directory of every archive member. An imported '
                                     'VARIABLE has no prototype in kd_protos.h, so its '
                                     'declaration is recovered from the DWARF of whichever '
                                     'object DEFINES it — and size-checked against that '
                                     "object's symbol table before being emitted.")
    ap.add_argument('--umbrella', help='kd_karma.h; headers it already includes are '
                                       'NOT re-included here. Several metoolkit '
                                       'headers (MeSet.h among them) have no include '
                                       'guard at all, so including one twice redefines '
                                       'everything in it.')
    ap.add_argument('--exports-out', help='write exported DATA symbols here instead of '
                                          'into the prelude. They initialise from function '
                                          'addresses, so they must be emitted AFTER the '
                                          'forward declarations, not before them.')
    args = ap.parse_args()

    obj = args.object
    rows = nm_rows(obj)
    ctor_inits, ctor_messy = ctor_initialisers(args.dump) if args.dump else ({}, False)
    # Does this object have a C++ static constructor at all? The .bss branch
    # below needs to tell "zero because the value is installed at load time"
    # from "zero because this is C and zero IS the value". The symbol table
    # answers it outright, and unlike the dump it is always available.
    has_ctor = any(re.search(r'__static_initialization_and_destruction|_GLOBAL__I', n)
                   for _v, _s, _k, n in rows)
    protos = {}
    if args.protos:
        # `float Foo(void *, int);` -> protos['Foo'] = the whole line
        for line in open(args.protos, errors='ignore'):
            m = re.match(r'\s*([\w \*]+?)\s*\b([A-Za-z_]\w*)\s*\(', line)
            if m:
                protos[m.group(2)] = line.strip()
    out = []
    w = out.append

    w(f'/*  Prelude for {os.path.basename(obj)} — generated by tools/gen_prelude.py.')
    w(' *')
    w(' *  Values below were READ from the object, not inferred. Anything the tool')
    w(' *  could not determine is marked TODO and needs a human.')
    w(' */')
    w('')

    # ---- imports ----------------------------------------------------------
    imports = undefined(obj)
    declared = declared_names(args.umbrella, args.include_dir)
    # Hoisted from the exported-data section below, because the IMPORT path
    # needs it too and never had it. `extern_data_declaration` reads the DWARF
    # of whichever object DEFINES the symbol, and gcc 3.2 puts the typedef name
    # on the struct DIE, so a `typedef struct {...} X;` comes back as
    # `struct X *` — an incomplete type that shares nothing with X but a
    # spelling. ReadWriteKeaInputToFile imports `gDebug` and fails on exactly
    # that: "invalid use of undefined type struct MdtKeaDebugDataRequest".
    # The two export paths have dropped the keyword since they were written;
    # this is the same substitution on the third path that needed it.
    anon_tds = anonymous_struct_typedefs(args.umbrella, args.include_dir)
    _ = protos  # parsed above; used for both mangled and plain imports
    hdrs = set()
    decls = []
    for name in imports:
        dem = demangle(name)
        if dem != name:                       # C++ mangled
            decls.append((name, dem, True))
        elif name in declared:
            pass                     # the umbrella already declares it
        else:
            h = header_declaring(name, args.include_dir)
            if h:
                hdrs.add(h)
            else:
                decls.append((name, dem, False))

    umbrella = set()
    if args.umbrella and os.path.exists(args.umbrella):
        umbrella = set(re.findall(r'#include\s+<([^>]+)>',
                                  open(args.umbrella, errors='ignore').read()))
    hdrs -= umbrella
    if hdrs:
        w('/* --- imports declared by headers the umbrella does not cover --- */')
        for h in sorted(hdrs):
            w(f'#include <{h}>')
        w('')

    if decls:
        w('/* --- imports needing an explicit declaration --- */')
        for name, dem, mangled in decls:
            w(f'/* {dem} */')
            if mangled:
                # The demangled form is `Ns::Foo(int, float&)`; the DWARF-derived
                # prototype database is keyed on the bare name.
                qualified = dem.split('(')[0].strip()
                short = re.sub(r'.*::', '', qualified)
                # ghidra_clean flattens `Foo::bar` to `Foo__bar` in the BODY, so
                # the declaration has to use the same spelling or the call is an
                # implicit declaration of an unrelated function and the object
                # fails to link. keaLCP_new lost seven keaLCPSolver methods this
                # way.
                cname = qualified.replace('::', '__')
                # THE MANGLED ENTRY FIRST, and the bare name only as a
                # fallback. `kd_protos*.h` carries every C++ function twice —
                # once under its short name and once under its ELF symbol (§5b)
                # — and the SHORT name is not unique. `Link::Remove()` and
                # `CxSmallSort::Remove(int)` both key on `Remove`, so McdSpace
                # was declared `void CxSmallSort__Remove(void *)` when the
                # defining object's DWARF says `bool (CxSmallSort *, int)`:
                # wrong in the return type AND the arity, which Ghidra then
                # copied into the call site by dropping an argument and the
                # result. The mangled name cannot collide — that is what
                # mangling is for.
                proto = protos.get(name) or protos.get(short)
                proto_key = short if protos.get(name) is None else name
                # A C++ symbol whose demangled name a PUBLIC header also
                # declares. McdConvexMesh.h expands
                # MCD_DECLARE_INTERSECT_INTERACTION(Sphyl, ConvexMesh) to
                # `MeBool McdSphylConvexMeshIntersect(McdModelPair *,
                # McdIntersectResult *)`, and the object imports the MANGLED
                # _Z27McdSphylConvexMeshIntersect... — so declaring ours under
                # the same C spelling is "conflicting types" and the object
                # fails. Only the mangled symbol exists in the library, so
                # deferring to the header's declaration would link against a
                # name that is not there.
                #
                # Declare under kd_ext_ and let the macro redirect the body. The
                # macro is emitted AFTER kd_karma.h, so the header's own
                # declaration is already parsed and unaffected.
                shadowed = cname in declared
                emit_name = ('kd_ext_' + cname) if shadowed else cname
                if name.startswith('_ZTV'):
                    # A vtable is DATA, not a function. The generic path below
                    # finds no prototype for `vtable for X` and emits a stub
                    # declaring it `extern int f()`, which is the one shape that
                    # makes the arithmetic the ABI describes — the ADDRESS POINT
                    # at +8, two words past the offset-to-top and typeinfo —
                    # impossible to write. Nothing here is inferred from the
                    # bytes: the Itanium ABI fixes the shape of every vtable,
                    # and the demangling says this symbol is one.
                    w('/* an Itanium-ABI vtable: pointer-sized words, address'
                      ' point at +8 */')
                    w(f'extern void *{re.sub(r"[^A-Za-z0-9_]", "_", cname)}[]')
                    w(f'    KD_MANGLED("{name}");')
                elif name.startswith('_ZTI') or name.startswith('_ZTS'):
                    # Same argument as the vtable above, for the other two
                    # Itanium ABI objects: `_ZTI` is a typeinfo (an array of
                    # pointers) and `_ZTS` its type-name string. Both are DATA,
                    # and the generic path types them `extern int f()` — a
                    # FUNCTION. On i386 that is inert because nothing calls
                    # them and an address is an address; on wasm32 a function's
                    # address is a table index and a datum's is a memory
                    # offset, so the two are not even the same number.
                    # gen_vtables.py already re-declares these correctly where
                    # it needs them; this stops the prelude contradicting it.
                    arr = 'const char' if name.startswith('_ZTS') else 'const void *'
                    w(f'/* an Itanium-ABI {"type name string" if name.startswith("_ZTS") else "typeinfo object"}: DATA, not a function */')
                    w(f'extern {arr} {re.sub(r"[^A-Za-z0-9_]", "_", cname)}[]')
                    w(f'    KD_MANGLED("{name}");')
                elif name in ITANIUM_ABI_FUNCS:
                    w('/* signature fixed by the Itanium C++ ABI, not inferred */')
                    w('extern ' + ITANIUM_ABI_FUNCS[name].format(
                        n=re.sub(r'[^A-Za-z0-9_]', '_', cname)))
                    w(f'    KD_MANGLED("{name}");')
                elif proto:
                    # The prelude is not flat, so it does not need gen_protos'
                    # opaque `kd_aggNN` stand-ins and is actively hurt by them.
                    proto = real_aggregate_types(proto, dem, obj)
                    decl = re.sub(r'\b' + re.escape(proto_key) + r'\s*\(',
                                  emit_name + '(', proto[:-1].strip(), count=1)
                    w(f'extern {decl}')
                    w(f'    KD_MANGLED("{name}");')
                    if shadowed:
                        w(f'#define {cname} {emit_name}')
                else:
                    w('/* TODO: fill in the C signature matching the demangled form above. */')
                    w(f'extern int {re.sub(r"[^A-Za-z0-9_]", "_", cname)}()')
                    w(f'    KD_MANGLED("{name}");')
            else:
                proto = protos.get(name)
                if proto:
                    w(f'extern {proto[:-1].strip()};')
                else:
                    # Not a function. An imported VARIABLE has no entry in
                    # kd_protos.h, so this used to be an unconditional TODO and
                    # the object failed to compile — keaMemory, the solver's
                    # allocator, failed on nothing else. Recover the declaration
                    # from the DWARF of whichever object defines it, size-checked
                    # against that object's symbol table.
                    dd = extern_data_declaration(args.corpus, name)
                    if dd:
                        decl, owner, size = dd
                        decl = re.sub(
                            r'\b(?:struct|union)\s+(\w+)\b',
                            lambda m: m.group(1) if m.group(1) in anon_tds else m.group(0),
                            decl)
                        w(f'/* {size} bytes, defined in {owner}; type from its DWARF */')
                        w(decl)
                    else:
                        w(f'/* TODO: declare {name} */')
            w('')

    # ---- file-scope statics ----------------------------------------------
    data = {s: section_bytes(obj, s) for s in ('.data', '.rodata', '.bss')}
    kind_to_section = {'d': '.data', 'r': '.rodata', 'b': '.bss',
                       'D': '.data', 'R': '.rodata', 'B': '.bss'}
    statics = [r for r in rows if r[2] in 'drb']
    # Uppercase kinds are GLOBAL data the object exports. They were being
    # skipped entirely, so the recovered object published no such symbol and
    # every reference to it failed to link.
    exported_data = [r for r in rows if r[2] in 'DRB']
    stat_sections = {}
    stat_start = len(out)
    if statics:
        w('/* --- file-scope statics --- */')
        if ctor_messy:
            w('/* NOTE: the static constructor contains stores the tool could not read as')
            w(' * plain constants. Re-check it by hand before trusting this section. */')
    for value, size, kind, name in sorted(statics, key=lambda r: (r[2], r[0])):
        sect = kind_to_section[kind]
        c_name = re.sub(r'[^A-Za-z0-9_]', '_', demangle(name))
        # Ghidra renders C++ function-local statics as `Func::var`; ghidra_clean
        # flattens that to `Func__var`. Match it here.
        dem = demangle(name)
        m = re.match(r'(.+)::(.+)$', dem)
        if m:
            # The owner may demangle WITH its parameter list —
            # `McdBatchUnflattenAggregate(McdBatchContext*, ...)::ct`. Ghidra
            # names such a static after the function alone, and this branch used
            # to assign c_name straight from the demangling, skipping the
            # sanitising pass the plain path does. McdBatch therefore emitted
            #   static float McdBatchUnflattenAggregate(McdBatchContext*, ...)__ct;
            # which is not a declaration, and took the object's other 13 errors
            # down with it. Drop the signature, then sanitise like everything
            # else. The nine other `::` statics in the corpus are already legal
            # identifiers, so for them this is the identity.
            owner = m.group(1)
            owner = owner[:owner.index('(')] if '(' in owner else owner
            c_name = re.sub(r'[^A-Za-z0-9_]', '_', f'{owner}__{m.group(2)}')
        # The C half of the same thing. gcc 3.2 does not mangle a local static
        # in a C translation unit — it emits `nxt.0`, with the function's name
        # nowhere in the symbol — but Ghidra reads the owner out of the DWARF
        # and still prints `MeQuaternionFromTM::nxt`. See
        # dwarf_local_static_owner; `base` is also the name the DWARF uses, so
        # the type lookups below have to ask for it too.
        base = re.sub(r'\.\d+$', '', dem)
        if base != dem:
            owner = dwarf_local_static_owner(obj, base, size)
            if owner:
                c_name = f'{owner}__{base}'
        if kind == 'b':
            w(f'/* {name}  ({sect}, {size} bytes) */')
            inits = ctor_inits.get(c_name) or ctor_inits.get(name)
            n = max(1, (size or 4)) // 4
            if inits:
                # Stores are `Name.v[0] = -1.0;` etc; index by position.
                vals = ['0.0f'] * n
                for i, (_, v) in enumerate(inits[:n]):
                    vals[i] = v if v.lower().endswith('f') else v + 'f'
                w(f'/* recovered from __static_initialization_and_destruction_0 */')
                w(f'static float {c_name}[{n}] = {{ ' + ', '.join(vals) + ' };')
            else:
                # No stores to recover. For a C translation unit that is not a
                # gap at all — there IS no static constructor, and .bss means
                # the value is zero at load. The DWARF type is then the whole
                # answer, and it is the difference between `firstfd->next`
                # compiling and `static float firstfd` swallowing 45 errors.
                # An object that DOES have a constructor keeps the TODO, since
                # there the zero really is a value the tool could not read.
                decl = (dwarf_static_declaration(obj, base, size)
                        if not has_ctor else None)
                if decl:
                    w('/* type from this object\'s DWARF; .bss and no static')
                    w(' * constructor in this object, so zero IS the value */')
                    w(f'static {decl};')
                else:
                    w('/* TODO: zero in the object — value comes from the C++ static constructor,')
                    w(' * which the tool could not read. Check')
                    w(' * __static_initialization_and_destruction_0 in the decompiled dump. */')
                    w(f'static float {c_name}[{n}]; /* TODO: initializer */')
            w('')
            continue
        lit, note = render_value(data.get(sect, b''), value, size or 0)
        w(f'/* {name}  ({sect}+0x{value:x}, {size} bytes) */')
        # A POINTER TABLE first: its bytes are relocation addends, so every
        # other rendering below — float, alias, raw bytes — is wrong in the same
        # way, and one of them crashed a real build. See static_reloc_definition.
        # Checked BEFORE the banner above is any use, so it carries its own.
        reloc_def = static_reloc_definition(obj, name, value, size, sect,
                                            data.get(sect, b''), c_name,
                                            stat_sections)
        if reloc_def:
            out.pop()                    # the generic one-line banner
            w(reloc_def)
            w('')
            continue
        # An all-zero slot carries no evidence of its own type, so prefer what
        # the DWARF says over a guess from the bytes. See
        # dwarf_static_declaration: this is what makes a zeroed function-pointer
        # hook come out as a function pointer rather than as a float.
        raw_bytes = chunk_of(data.get(sect, b''), value, size or 0)
        if size and raw_bytes and not any(raw_bytes):
            decl = dwarf_static_declaration(obj, name, size)
            if decl:
                qual0 = 'const ' if sect == '.rodata' else ''
                w(f'/* type from this object\'s DWARF; bytes are all zero */')
                w(f'static {qual0}{decl};')
                w('')
                continue
        # `const` only for .rodata. A .data static is writable by definition, and
        # several of them are file-scope scratch: IxCylinderCylinder keeps its
        # dot products there, and marking them const made ten assignments in
        # CylCylIntersect fail to compile.
        qual = 'const ' if sect == '.rodata' else ''
        # The bytes are exact either way; the DWARF adds the TYPE. Ask it BEFORE
        # falling back to the float rendering, because that rendering is a guess
        # and this is evidence — `nxt.0` is `const int nxt[3]` = {1,2,0} and
        # renders as {1.4e-45f, 2.8e-45f, 0.0f}, which stores the right bytes and
        # then reads them as zero the moment the code uses one as an index.
        # Only the ALIAS form is used, never a re-rendered literal, so the bytes
        # in the object remain the bytes in the recovery.
        cands = {name, dem, dem.split('::')[-1], base}
        alias = (dwarf_array_alias(obj, cands, size, c_name, qual)
                 or dwarf_scalar_alias(obj, cands, size, c_name, qual)) if size else None
        if alias:
            raw = chunk_of(data.get(sect, b''), value, size)
            w('/* bytes exact; type from this object\'s DWARF */')
            w(f'static {qual}unsigned char {c_name}_kdbytes[{len(raw)}] = {{ '
              + ', '.join('0x%02x' % b for b in raw) + ' };')
            w(alias)
            w('')
            continue
        if note:
            w(f'/* read from object: {note} */')
        if lit and size == 4:
            w(f'static {qual}float {c_name} = {lit};')
        elif lit:
            w(f'static {qual}float {c_name}[] = {lit};')
        elif chunk_of(data.get(sect, b''), value, size):
            # Too big for a float guess — McdGjk4Di is a 328-byte table of
            # simplex indices. Emit the bytes, which are exact and carry no
            # guess about the element type. If some object does use it as
            # something other than bytes the compiler says so, which is better
            # than a TODO nobody reads.
            raw = chunk_of(data.get(sect, b''), value, size)
            w(f'/* element type unknown; bytes are exact */')
            w(f'static {qual}unsigned char {c_name}[{len(raw)}] = {{ '
              + ', '.join('0x%02x' % b for b in raw) + ' };')
        else:
            w(f'/* TODO: {c_name} — tool could not render a literal */')
        w('')

    if stat_sections:
        # The unnamed constant pools a rebuilt pointer table indexes into —
        # gcc's `.rodata.str1.1` and friends. Spliced in ABOVE the statics
        # block rather than appended, because C needs the array declared before
        # the initialiser that takes its address.
        head = []
        for sname, cname in sorted(stat_sections.items()):
            raw = section_bytes(obj, sname)
            head.append(f'/* {sname}: {len(raw)} bytes, indexed by the tables below */')
            head.append(f'static const unsigned char {cname}[{max(len(raw), 1)}] = {{ '
                        + ', '.join('0x%02x' % b for b in raw) + ' };')
        head.append('')
        out[stat_start:stat_start] = head

    exp_out = []
    exp_sections = {}
    if exported_data:
        w2 = exp_out.append if args.exports_out else w
        prev_w = w
        w = w2
        w('/* --- exported data symbols --- */')
        for value, size, kind, name in sorted(exported_data, key=lambda r: (r[2], r[0])):
            sect = kind_to_section[kind]
            c_name = re.sub(r'[^A-Za-z0-9_]', '_', demangle(name))
            if kind == 'B':
                inits = ctor_inits.get(c_name) or ctor_inits.get(name)
                n = max(1, (size or 4)) // 4
                w(f'/* {name} — EXPORTED {sect} symbol, {size} bytes */')
                # A .bss symbol is all zeros, so its BYTES say nothing about its
                # type and the fallback below guesses `float[n]`. That guess is
                # what dead end 10 tripped over — a body that assigns a pointer
                # to it (`gDebug = &parameters.debug`) cannot be written against
                # an array at all. The object's own DWARF says what it is,
                # size-checked against the symbol table, exactly as the static
                # path already does.
                decl = None if inits else dwarf_static_declaration(
                    obj, name, size, as_name='kd_' + c_name)
                if decl:
                    decl = re.sub(
                        r'\b(?:struct|union)\s+(\w+)\b',
                        lambda m: m.group(1) if m.group(1) in anon_tds else m.group(0),
                        decl)
                    w(f'/* type from its DWARF */')
                    w(f'{decl} KD_MANGLED("{name}");')
                elif inits:
                    vals = ['0.0f'] * n
                    for i, (_, v) in enumerate(inits[:n]):
                        vals[i] = v if v.lower().endswith('f') else v + 'f'
                    w(f'float kd_{c_name}[{n}] KD_MANGLED("{name}") = {{ '
                      + ', '.join(vals) + ' };')
                else:
                    w(f'float kd_{c_name}[{n}] KD_MANGLED("{name}");')
            else:
                # A .data export whose bytes are ALL ZERO can have its DWARF
                # type instead of the byte blob, and be byte-exact anyway. The
                # blob exists because initialised data has to be reproduced
                # exactly; where there is nothing to reproduce, the blob only
                # costs the type — and the type is what lets the body's
                # references be renamed to this declaration at all
                # (fix_exported_data_name checks the definition, not the DWARF,
                # which is the McduDebugDraw lesson). `clockSpeed` is eight
                # zero bytes and MeProfile fails on nothing else.
                raw = data.get(sect, b'')
                # AND NO RELOCATION OVER IT. Zero BYTES do not mean zero VALUE:
                # `exported_data_definition` exists because MeMemoryAPI is 24
                # zero bytes plus six R_386_32 relocations, i.e. a table of
                # function pointers whose targets live only in the relocation
                # records. MeMessage's ten `.data` exports are the same shape —
                # `MeInfoShow` is zero bytes and one relocation against
                # `MeShowStderr` — so a typed zero-initialised declaration would
                # be byte-exact and VALUE-WRONG, and would move them to .bss
                # besides. check_symbol_bindings says exactly that: ".data ->
                # .bss but the shipped bytes are not zero — the initialiser is
                # LOST". `clockSpeed` has no relocation at all.
                zeros = bool(size) and value + size <= len(raw) and all(
                    b == 0 for b in raw[value:value + size]) \
                    and not _relocated_range(obj, sect, value, size)
                decl = dwarf_static_declaration(
                    obj, name, size, as_name='kd_' + c_name) if zeros else None
                if decl:
                    decl = re.sub(
                        r'\b(?:struct|union)\s+(\w+)\b',
                        lambda m: m.group(1) if m.group(1) in anon_tds else m.group(0),
                        decl)
                    w(f'/* {name} — EXPORTED {sect} symbol, {size} zero bytes */')
                    w(f'/* type from its DWARF; the bytes are all zero, so this '
                      f'is byte-exact */')
                    w(f'{decl} KD_MANGLED("{name}");')
                else:
                    w(exported_data_definition(obj, name, value, size, sect,
                                               data.get(sect, b''), c_name,
                                               exp_sections))
            w('')
        w = prev_w

    if exp_sections:
        # Emitted BEFORE the tables that index them, and read straight out of
        # the object — these are the unnamed constants gcc parked in .rodata.
        head = []
        for sname, cname in sorted(exp_sections.items()):
            raw = section_bytes(obj, sname)
            head.append(f'/* {sname}: {len(raw)} bytes, for the tables below */')
            head.append(f'static const unsigned char {cname}[{max(len(raw), 1)}] = {{ '
                        + ', '.join('0x%02x' % b for b in raw) + ' };')
        exp_out = head + [''] + exp_out

    if args.exports_out:
        open(args.exports_out, 'w').write('\n'.join(exp_out) + '\n')

    text = '\n'.join(out)
    if args.output:
        open(args.output, 'w').write(text)
        n_todo = text.count('TODO')
        print(f'{args.output}: {len(imports)} imports, {len(statics)} statics, '
              f'{n_todo} TODO(s) needing a human')
    else:
        print(text)


if __name__ == '__main__':
    main()
