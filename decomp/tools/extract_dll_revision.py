#!/usr/bin/env python3
"""extract_dll_revision.py — lift a Karma revision out of a game DLL into an i386 ELF object the pipeline reads.

    extract_dll_revision.py <spec> <dll> -o <object.o>          # write the object
    extract_dll_revision.py <spec> <dll> --check <object.o>     # the round trip: is <object.o> that DLL's code?

WHY THIS EXISTS. Every object this project recovers is a member of MathEngine's shipped gcc archives
(`lab/allobj`), and every tool here — Ghidra's front end, `gen_prelude`, `ghidra_clean`, the gates — reads
an ELF relocatable. A Karma REVISION that exists in no archive cannot enter that pipeline as it is: Unreal II's
GlmLib.dll links its own `MdtSkeletal` (sin and cos of each half limit angle; the SDK's stores the cosine
alone) and its own `MdtBclAddSkeletal`, compiled by MSVC, and nothing else carries them. This tool cuts exactly
those functions out of the DLL and writes them as the ELF object a compiler would have produced from them: the
code bytes VERBATIM, every address in them turned back into the relocation it was linked from. The object is
then an ordinary input — Ghidra dumps it, the generator cleans the dump, and a gate links the same bytes as an
oracle (`test/standalone/glm_skeletal.sh`).

WHAT IS A RELOCATION HERE, AND HOW IT IS FOUND (none of it guessed):
  absolute words   the DLL's own base-relocation table (`.reloc`) lists every 32-bit field the loader
                   rebases; one inside a lifted function is an R_386_32. Its target is a lifted function
                   (-> that symbol), an import (-> the spec's name for that address), or read-only data
                   (-> a copy in `.rodata`, as many bytes as the instruction reads: flds 4, fldl 8, ...).
                   A target in writable data, or anywhere else, stops the tool: that would not be a constant.
  relative calls   `call`/`jmp`/`jcc` rel32 (llvm-objdump's decoding) whose target lies outside the function:
                   an R_386_PC32 against the callee, the -4 addend left in the field as gcc does.
The round trip (`--check`) re-links the object at the DLL's addresses and compares every byte with the DLL.

THE CALLING CONVENTION STAYS MSVC's. The lifted code is stdcall (it pops its own arguments, `ret 4`) and calls
its imports stdcall. The generator only reads it; an oracle that RUNS it calls it with
`__attribute__((stdcall))` and gives it stdcall thunks for its imports (see the gate).

THE SPEC, one entry per line ('#' comments):
  func   <address> <size> <name>     a function to lift (size: its bytes, without the padding after it)
  import <address> <name>            an address the lifted code calls or stores, and the symbol it becomes
  proto  <C declaration>             (read by gen_revision_protos.py, ignored here) a prototype for Ghidra
  library <Lib>                      (read by split_libraries.py) the product library the object belongs to
"""
import argparse
import os
import re
import struct
import subprocess
import sys


def read_spec(path):
    funcs, imports = [], {}
    for line in open(path):
        line = line.split('#', 1)[0].strip()
        if not line:
            continue
        f = line.split()
        if f[0] == 'func':
            funcs.append((int(f[1], 16), int(f[2], 0), f[3]))
        elif f[0] == 'import':
            imports[int(f[1], 16)] = f[2]
        elif f[0] in ('proto', 'library'):
            pass                                         # for gen_revision_protos.py / split_libraries.py
        else:
            sys.exit(f'extract_dll_revision: {path}: unknown entry {f[0]!r}')
    return funcs, imports


class PE:
    def __init__(self, path):
        self.path = path
        d = self.d = open(path, 'rb').read()
        pe = struct.unpack_from('<I', d, 0x3c)[0]
        self.base = struct.unpack_from('<I', d, pe + 52)[0]
        n = struct.unpack_from('<H', d, pe + 6)[0]
        o = pe + 24 + struct.unpack_from('<H', d, pe + 20)[0]
        self.secs = []
        for i in range(n):
            name = d[o + 40 * i:o + 40 * i + 8].rstrip(b'\0').decode()
            vs, va, rs, raw = struct.unpack_from('<IIII', d, o + 40 * i + 8)
            ch = struct.unpack_from('<I', d, o + 40 * i + 36)[0]
            self.secs.append((name, self.base + va, max(vs, rs), raw, rs, ch))
        rva, size = struct.unpack_from('<II', d, pe + 24 + 96 + 5 * 8)
        self.relocs = set()
        p, end = self.off(self.base + rva), self.off(self.base + rva) + size
        while p < end:
            page, blk = struct.unpack_from('<II', d, p)
            if blk == 0:
                break
            for k in range((blk - 8) // 2):
                e = struct.unpack_from('<H', d, p + 8 + 2 * k)[0]
                if e >> 12 == 3:                          # IMAGE_REL_BASED_HIGHLOW
                    self.relocs.add(self.base + page + (e & 0xfff))
            p += blk

    def sec(self, a):
        for s in self.secs:
            if s[1] <= a < s[1] + s[2]:
                return s
        return None

    def off(self, a):
        s = self.sec(a)
        return s[3] + a - s[1]

    def read(self, a, n):
        return self.d[self.off(a):self.off(a) + n]


# Bytes an instruction reads from its memory operand, by mnemonic (AT&T, as llvm-objdump prints it).
OPSIZE = [(re.compile(r'^f\w*l$'), 8), (re.compile(r'^f\w*s$'), 4), (re.compile(r'^fi\w*l$'), 4),
          (re.compile(r'^(mov|add|sub|cmp|and|or|xor|test|push)l$'), 4)]


def operand_size(mnem):
    if mnem.startswith('fi') and mnem.endswith('l'):
        return 4
    for rx, n in OPSIZE:
        if rx.match(mnem):
            return n
    return None


def disassemble(pe, a, n):
    out = subprocess.run(['llvm-objdump', '-d', '--no-show-raw-insn', f'--start-address={a:#x}',
                          f'--stop-address={a + n:#x}', pe.path], capture_output=True, text=True, check=True).stdout
    ins = []
    for l in out.splitlines():
        m = re.match(r'\s*([0-9a-f]+):\s+(\S+)\s*(.*)$', l)
        if m and int(m.group(1), 16) >= a:
            ins.append((int(m.group(1), 16), m.group(2),
                        re.sub(r'<[^>]*>', '', m.group(3).split('#')[0]).strip()))
    return ins


def lift(spec, dllpath):
    funcs, imports = read_spec(spec)
    pe = PE(dllpath)
    starts = {a: name for a, _, name in funcs}
    text, rodata = bytearray(), bytearray()
    syms = []          # (name, section, value, size, is_func)
    rels = []          # (offset in .text, type, symbol name)
    placed = {}        # function start -> offset in .text
    for a, size, name in funcs:
        while len(text) % 16:
            text.append(0x90)
        placed[a] = len(text)
        text += pe.read(a, size)
        syms.append((name, '.text', placed[a], size, True))
    data = {}          # rodata address -> size
    for a, size, name in funcs:
        base = placed[a]
        ins = disassemble(pe, a, size)
        bounds = [i[0] for i in ins] + [a + size]
        for k, (ia, mnem, ops) in enumerate(ins):
            nxt = bounds[k + 1]
            # absolute words: the DLL's base relocations inside this instruction
            for r in sorted(x for x in pe.relocs if ia <= x < nxt):
                t = struct.unpack('<I', pe.read(r, 4))[0]
                at = base + r - a
                if t in starts:
                    rels.append((at, 'R_386_32', starts[t]))
                    struct.pack_into('<I', text, at, 0)
                elif t in imports:
                    rels.append((at, 'R_386_32', imports[t]))
                    struct.pack_into('<I', text, at, 0)
                else:
                    s = pe.sec(t)
                    if s is None or s[0] != '.rdata':
                        sys.exit(f'extract_dll_revision: {ia:#x} {mnem} {ops}: {t:#x} is not a lifted function, '
                                 f'an import or read-only data')
                    n = operand_size(mnem)
                    if n is None:
                        sys.exit(f'extract_dll_revision: {ia:#x}: no operand size for {mnem!r}')
                    data[t] = max(data.get(t, 0), n)
                    rels.append((at, 'R_386_32', t))          # resolved to .rodata below
            # relative branches leaving the function
            if re.match(r'^(call|jmp|j[a-z]+)l?$', mnem) and re.match(r'^0x[0-9a-f]+$', ops):
                t = int(ops, 16)
                if a <= t < a + size:
                    continue
                if nxt - ia < 5:
                    sys.exit(f'extract_dll_revision: {ia:#x}: a short branch out of the function')
                at = base + nxt - 4 - a
                if t in starts:
                    rels.append((at, 'R_386_PC32', starts[t]))
                elif t in imports:
                    rels.append((at, 'R_386_PC32', imports[t]))
                else:
                    sys.exit(f'extract_dll_revision: {ia:#x} {mnem} {t:#x}: the target is in no spec entry')
                struct.pack_into('<i', text, at, -4)
    # .rodata: each constant once, at its own alignment, named after its DLL address
    rpos = {}
    for t in sorted(data):
        n = data[t]
        while len(rodata) % n:
            rodata.append(0)
        rpos[t] = len(rodata)
        rodata += pe.read(t, n)
        # No symbol for it, as gcc emits none for its .LC constants: the relocation names the section and
        # the addend is the offset, so the pipeline reads the bytes the code reads and nothing else.
    out = []
    for at, typ, s in rels:
        if isinstance(s, int):
            struct.pack_into('<I', text, at, rpos[s])     # REL addend: the offset in .rodata
            out.append((at, typ, '.rodata'))
        else:
            out.append((at, typ, s))
    return pe, funcs, imports, bytes(text), bytes(rodata), syms, out, data, rpos


def write_elf(path, text, rodata, syms, rels, defined):
    # Sections: null, .text, .rodata, .rel.text, .symtab, .strtab, .shstrtab
    shnames = [b'', b'.text', b'.rodata', b'.rel.text', b'.symtab', b'.strtab', b'.shstrtab',
               b'.note.GNU-stack']
    shstr = b'\0'.join(shnames) + b'\0'
    shoff = {}
    p = 0
    for n in shnames:
        shoff[n] = p
        p += len(n) + 1
    strtab = bytearray(b'\0')
    def sname(s):
        o = len(strtab)
        strtab.extend(s.encode() + b'\0')
        return o
    sec_index = {'.text': 1, '.rodata': 2}
    symtab = [struct.pack('<IIIBBH', 0, 0, 0, 0, 0, 0)]
    symtab.append(struct.pack('<IIIBBH', 0, 0, 0, 3, 0, 1))      # section symbol .text  (STT_SECTION)
    symtab.append(struct.pack('<IIIBBH', 0, 0, 0, 3, 0, 2))      # section symbol .rodata
    index = {'.text': 1, '.rodata': 2}
    for name, sec, val, size, isf in syms:
        if not isf:                                                # local data labels
            index[name] = len(symtab)
            symtab.append(struct.pack('<IIIBBH', sname(name), val, size, 1, 0, sec_index[sec]))
    nlocal = len(symtab)
    for name, sec, val, size, isf in syms:
        if isf:
            index[name] = len(symtab)
            symtab.append(struct.pack('<IIIBBH', sname(name), val, size, (1 << 4) | 2, 0, sec_index[sec]))
    for _, _, s in rels:
        if s not in index:
            index[s] = len(symtab)
            symtab.append(struct.pack('<IIIBBH', sname(s), 0, 0, (1 << 4) | 0, 0, 0))
    rel = b''.join(struct.pack('<II', at, (index[s] << 8) | (1 if typ == 'R_386_32' else 2))
                   for at, typ, s in sorted(rels))
    symb = b''.join(symtab)
    blobs = [(b'.text', text, 1, 0x6, 0, 0, 16, 0), (b'.rodata', rodata, 1, 0x2, 0, 0, 8, 0),
             (b'.rel.text', rel, 9, 0, 4, 1, 4, 8), (b'.symtab', symb, 2, 0, 5, nlocal, 4, 16),
             (b'.strtab', bytes(strtab), 3, 0, 0, 0, 1, 0), (b'.shstrtab', shstr, 3, 0, 0, 0, 1, 0),
             (b'.note.GNU-stack', b'', 1, 0, 0, 0, 1, 0)]
    body = bytearray()
    offs = []
    pos = 52
    for _, data, *_ in blobs:
        while (pos + len(body)) % 16:
            body.append(0)
        offs.append(pos + len(body))
        body += data
    while (pos + len(body)) % 4:
        body.append(0)
    e_shoff = pos + len(body)
    hdr = b'\x7fELF' + bytes([1, 1, 1, 0]) + b'\0' * 8
    hdr += struct.pack('<HHIIIIIHHHHHH', 1, 3, 1, 0, 0, e_shoff, 0, 52, 0, 0, 40, len(blobs) + 1, 6)
    sh = [b'\0' * 40]
    for (n, data, typ, flags, link, info, align, ent), off in zip(blobs, offs):
        sh.append(struct.pack('<IIIIIIIIII', shoff[n], typ, flags, 0, off, len(data), link, info, align, ent))
    open(path, 'wb').write(hdr + bytes(body) + b''.join(sh))


def check(pe, funcs, imports, objpath, rpos, sizes):
    """Link <objpath> at the DLL's own addresses and compare every lifted byte with the DLL."""
    # Relocate by hand: the object is small and its relocation set is exactly what we wrote.
    obj = open(objpath, 'rb').read()
    e_shoff, = struct.unpack_from('<I', obj, 32)
    n, = struct.unpack_from('<H', obj, 48)
    sh = [struct.unpack_from('<IIIIIIIIII', obj, e_shoff + 40 * i) for i in range(n)]
    text = bytearray(obj[sh[1][4]:sh[1][4] + sh[1][5]])
    rod = obj[sh[2][4]:sh[2][4] + sh[2][5]]
    st = sh[5]
    strtab = obj[st[4]:st[4] + st[5]]
    syms = []
    sy = sh[4]
    for k in range(sy[5] // 16):
        nm, val, size, info, oth, shn = struct.unpack_from('<IIIBBH', obj, sy[4] + 16 * k)
        syms.append((strtab[nm:strtab.index(b'\0', nm)].decode(), val, size, shn))
    fpos = {name: val for name, val, size, shn in syms if shn == 1 and name}
    addr_of = {n: a for a, _, n in funcs}
    rodata_addr = {off: a for a, off in rpos.items()}      # the lift is deterministic: same layout
    for off, a in rodata_addr.items():
        if rod[off:off + sizes[a]] != pe.read(a, sizes[a]):
            print(f'  MISMATCH constant {a:#x}')
            return False
    def resolve(name):
        if name in addr_of:
            return addr_of[name]
        for a, nme in imports.items():
            if nme == name:
                return a
        raise KeyError(name)
    def text_addr(off):
        for a, size, name in funcs:
            if fpos[name] <= off < fpos[name] + size:
                return a + off - fpos[name]
        raise KeyError(off)
    rl = sh[3]
    for k in range(rl[5] // 8):
        at, info = struct.unpack_from('<II', obj, rl[4] + 8 * k)
        sname, sval, ssize, sshn = syms[info >> 8]
        add = struct.unpack_from('<i', text, at)[0]
        if sshn == 2 or sname == '':                           # against .rodata (section symbol)
            target = rodata_addr[add]
            add = 0
        else:
            target = resolve(sname)
        if info & 0xff == 1:
            v = target + add
        else:
            v = target + add - text_addr(at)
        struct.pack_into('<I', text, at, v & 0xffffffff)
    bad = 0
    for a, size, name in funcs:
        if bytes(text[fpos[name]:fpos[name] + size]) != pe.read(a, size):
            print(f'  MISMATCH {name} at {a:#x}')
            bad += 1
    print(f'extract_dll_revision --check: {len(funcs)} function(s), '
          f'{sum(s for _, s, _ in funcs)} bytes, {rl[5] // 8} relocation(s): '
          + f'{len(rpos)} constant(s): ' + ('IDENTICAL to the DLL' if not bad else f'{bad} MISMATCH(ES)'))
    return bad == 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('spec')
    ap.add_argument('dll')
    ap.add_argument('-o', '--out')
    ap.add_argument('--check')
    a = ap.parse_args()
    pe, funcs, imports, text, rodata, syms, rels, sizes, rpos = lift(a.spec, a.dll)
    if a.out:
        write_elf(a.out, text, rodata, syms, rels, [n for _, _, n in funcs])
        print(f'extract_dll_revision: {a.out}: {len(funcs)} function(s), {len(text)} bytes of code, '
              f'{len(rodata)} of constants, {len(rels)} relocation(s)')
        a.check = a.check or a.out
    if a.check:
        sys.exit(0 if check(pe, funcs, imports, a.check, rpos, sizes) else 1)


if __name__ == '__main__':
    main()
