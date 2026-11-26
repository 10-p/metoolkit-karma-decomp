#!/usr/bin/env python3
"""fix_narrow_loads.py — widen the LOAD, not just the address arithmetic.

    fix_narrow_loads.py <kd_out/allobj> <kd_build> [metoolkit-root]

WHAT THIS IS AND WHY fix_ptrwidth.py IS NOT ENOUGH.

`fix_ptrwidth.py` widens the CASTS clang identifies as narrowing a pointer —
`(int)&x` becomes `(kd_iptr)&x` — and it closed 3,864 of those. What it leaves
behind is the other half of the same round trip, and its own header says so:
`-Wint-to-pointer-cast`, `(T *)(narrow)`. It predicted those would "disappear on
their own once the inner cast is width-correct", and that "what remains after
the loop settles is a genuinely integer-valued address (Ghidra's
`(code *)0x10074` and the like)".

⚠ THAT PREDICTION IS WRONG, AND IT WAS MEASURED WRONG ON 2026-08-30. Of the 151
`-Wint-to-pointer-cast` diagnostics remaining at aarch64, **not one is a literal
address**. They are dominated by:

    (float **)(*(int *)((kd_iptr)pvVar22 + 0x34))     <- 4-byte LOAD of a pointer
    (char *)**(undefined4 **)elem1                    <- same, through a chain
    (Link *)pCVar2->mCullingID                        <- a 32-bit FIELD

The ADDRESS was widened; the LOAD WIDTH was not. `*(int *)p` reads four bytes
wherever `p` points, so at LP64 it returns the low half of a stored pointer and
the high half is dropped. Nothing truncates visibly, nothing warns except this
diagnostic, and the value that comes back is a real address on a machine whose
heap happens to live below 4 GB — which is why it can look fine.

THIS IS NOT A THEORETICAL DEFECT. `scene_ragdoll`, plain -m64, no sanitizer:
eight runs of the same binary gave four different answers, ASLR off made it
deterministic AND wrong, and the same sources at -m32 were identical 11 times of
11. MALLOC_PERTURB_ across five values changed nothing, so it is not
uninitialised memory — it is the ADDRESS VALUE, which is exactly this.

WHAT IT REWRITES, and it declines everything else:

    A  *(NARROW *)expr          ->  *(kd_iptr *)expr     when the result is cast
    B  **(NARROW **)expr        ->  **(kd_uptr **)expr   to a POINTER type

WHY IT IS A NO-OP ON THE TARGETS THAT WORK. `kd_iptr` is not merely the same
SIZE as `int` at 32-bit pointer width — it is the same TYPE. Every rewritten
load means precisely what it meant before on i386, wasm32 and armv7, and the
acceptance test (every already-built .o byte-identical at -m32) passes by
construction. Verify it anyway; that is the rule.

WHAT IT DOES NOT TOUCH. A narrow STRUCT FIELD (`.mRefCtAndID`, `.mCullingID`)
is a layout question, not a load-width one: the field is four bytes in the type
and widening the access would read past it. Those are reported, not patched —
they need the field itself widened, which is `kd_types.h`'s business and the
amd64 oracle's evidence. `KD_FBITS(...)` sites are float bit-punning and are not
pointers at all; they are counted separately so the remainder is honest.

★ RULE C, AND THE DIAGNOSTIC IS STRUCTURALLY BLIND TO IT. Rules A and B both
fire on `-Wint-to-pointer-cast`, so they need the loaded value to be cast to a
POINTER. When `fix_narrow_pointers` has already widened the destination local to
`kd_iptr`, the assignment is integer-to-integer and **clang says nothing at
all** — the earlier repair hides the remaining one:

    kd_iptr iVar8;                                     /* already widened */
    iVar8 = *(int *)((kd_iptr)pvVar6 + KD_OFFSET(McdAggregate, elementTable));

The address is right and the local is wide; the LOAD still takes four bytes of
an eight-byte pointer. This is frame (5) of `LP64-RUNS-THE-GAME`:
`McdAggregateUpdateAABB` walking the element table off a half-pointer.

So rule C is MEASURED rather than diagnosed. It fires only when the address is
spelled as an offsetof naming a real field, the destination is declared
pointer-width, and `sizeof(T::F)` is **4 at i386 and 8 at LP64** — the field is
provably a pointer that grew. Two sites in the corpus qualify; the other 32
narrow loads into widened locals do not name a field, so they are not measurable
this way and are left alone rather than guessed at. Widening a load of a genuine
`int` field would read four bytes past it, which is why the measurement is the
gate and not the shape.

★ RULE F, AND IT IS THE ONE THE amd64 ORACLE DECLINED TO ANSWER. At offset ZERO
there is no offsetof to key on and no `*(T *)` cast to match, so C, E, A and B
are all structurally blind:

    undefined4 *puVar4;
    puVar4 = McdFrameworkGetInteractions(frame, t1, t2);
    if ((code *)*puVar4 != (code *)0x0)               <- FOUR bytes
        (**(MeBool (**)(McdModelPair *))(puVar4))(p); <- the SAME word, at EIGHT

The evidence is the CALLEE'S DECLARED RETURN TYPE, which is in the oracle
headers: `McdInteractions *MEAPI McdFrameworkGetInteractions(...)`, and offset 0
of that struct is `McdHelloFn helloFn`. ⚠ The shipped 64-bit build could not
settle this — `census-verdicts.md` had it as "unresolved" because amd64 `McdHello`
uses BOTH `mov (%rax),%rax` and `mov (%rax),%eax` at displacement 0. Both are
correct: the narrow one is `McdGeometry::mRefCtAndID`, a genuine `MeU32` at
offset 0 of a DIFFERENT object. A displacement is not an object; a declaration is.
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kd_paths                                             # noqa: E402

NDK = kd_paths.NDK_BIN
CC = os.path.join(NDK, 'aarch64-linux-android21-clang') if NDK else ''

# The narrow integer types the corpus loads pointers through, and what each
# becomes. Signedness is preserved: a comparison downstream can depend on it.
WIDEN = {
    'int': 'kd_iptr', 'MeI32': 'kd_iptr',
    'uint': 'kd_uptr', 'unsigned int': 'kd_uptr', 'MeU32': 'kd_uptr',
    'undefined4': 'kd_uptr',
}

DIAG = re.compile(r'^(?P<file>[^:]+):(?P<line>\d+):(?P<col>\d+): warning: '
                  r"cast to '(?P<to>[^']+)'.*from smaller integer type "
                  r"'(?P<from>[^']+)'")

# `(Type *)` or `(Type **)` at a known column — the OUTER cast clang points at.
OUTER = re.compile(r'\(\s*[A-Za-z_][\w ]*\*+\s*\)\s*')
# `*(int *)` / `**(undefined4 **)` after it — possibly wrapped in parentheses,
# which is the common spelling: `(float **)(*(int *)((kd_iptr)p + 0x34))`.
LOAD = re.compile(r'^(?P<lead>\(*)\s*(?P<stars>\*{1,2})\s*\(\s*'
                  r'(?P<ty>[A-Za-z_][\w ]*?)\s*(?P<p>\*{1,2})\s*\)')


def cflags(root):
    inc = os.path.join(root, 'include')
    cf = ['-O2', '-fno-strict-aliasing', '-std=gnu99', '-DLINUX'] \
        + kd_paths.includes(inc) + ['-I' + kd_paths.MD_INC]
    cf += ['-Wno-everything', '-Wint-to-pointer-cast', '-ferror-limit=0']
    return cf


def diagnose(path, cf):
    r = subprocess.run([CC] + cf + ['-c', '-o', os.devnull, path],
                       capture_output=True, text=True)
    out = []
    for line in r.stderr.splitlines():
        m = DIAG.match(line.strip())
        if m and os.path.abspath(m.group('file')) == os.path.abspath(path):
            out.append((int(m.group('line')), int(m.group('col'))))
    return out, r.returncode


def fix_file(path, cf, rounds=6):
    """Returns (edits, declined_field, declined_fbits, declined_other)."""
    total = fld = fbits = other = 0
    for _ in range(rounds):
        diags, rc = diagnose(path, cf)
        if rc != 0:
            return total, fld, fbits, other
        if not diags:
            break
        lines = open(path).read().split('\n')
        by_line = {}
        for ln, col in diags:
            by_line.setdefault(ln, set()).add(col)
        edits = 0
        for ln, cols in by_line.items():
            if ln - 1 >= len(lines):
                continue
            s = lines[ln - 1]
            for col in sorted(cols, reverse=True):
                m = OUTER.match(s, col - 1)
                if not m:
                    other += 1
                    continue
                rest = s[m.end():]
                if rest.startswith('KD_FBITS'):
                    fbits += 1                 # float bit-punning, not a pointer
                    continue
                lm = LOAD.match(rest)
                if not lm:
                    fld += 1                   # a field or a plain variable
                    continue
                new = WIDEN.get(re.sub(r'\s+', ' ', lm.group('ty')).strip())
                if not new:
                    other += 1
                    continue
                start = m.end() + lm.start('ty')
                end = m.end() + lm.end('ty')
                s = s[:start] + new + s[end:]
                edits += 1
            lines[ln - 1] = s
        if not edits:
            break                              # no progress; stop rather than spin
        total += edits
        open(path, 'w').write('\n'.join(lines))
    return total, fld, fbits, other


# RULE C. `V = *(NARROW *)((kd_iptr)X + KD_OFFSET(T, F));` where V is declared
# pointer-width. The diagnostic cannot see this one — see RULE C in the header.
NAMED_LOAD = re.compile(
    r'(?P<v>\b\w+)\s*=\s*\*\(\s*(?P<ty>int|uint|undefined4|MeU32|MeI32)\s*\*\)'
    r'\(\((?:kd_iptr|kd_uptr)\)\w+ \+ '
    r'\(\(int\)\(\(char \*\)&\(\((?:struct )?(?P<T>\w+) \*\)0\)->(?P<F>[\w.\[\]]+)'
    r' - \(char \*\)0\)\)\)')
# ---- RULE E. THE SAME LOAD WITH NO DESTINATION AT ALL.
#
# Rule C requires the value to land in a local declared pointer-width, and that
# was only ever a PROXY: the justification is the measurement below — the address
# names a real field whose size is 4 at i386 and 8 at LP64 — and a field that
# grew is a truncated load wherever it appears. An INLINE one has no destination
# to inspect:
#
#     *(kd_iptr *)(*(int *)((kd_iptr)pvVar6 + KD_OFFSET(McdAggregate, elementTable))
#                  + KD_OFFSET(McdAggregateElement, mGeometry) + local_10c)
#
# ★ THIS IS THE ARM64 RAGDOLL CRASH AFTER THE qsort ONE, and the disassembly says
# it exactly. `IxAggregateLineSegment+304` on a OnePlus 6:
#
#     a0ab30: ldr w8, [x8, #0x20]     <- elementTable, at its CORRECT LP64 offset 32
#     a0ab34: add w9, w8, #0x40       <-   ...+ offsetof(mGeometry)
#     a0ab3c: ldr x8, [x8, w9, sxtw]  <- FAULT, fault addr 0xffffffffd3b89558
#
# The offset is right — `fix_literal_offsets` fixed that — and the WIDTH is four
# bytes of an eight-byte pointer, sign-extended by `sxtw` into the address the
# tombstone reports. Reached from `KInitSkeletonKarma` -> `USkeletalMesh::
# LineCheck`, so it is on the ragdoll-creation path and nothing offline runs it.
BARE_LOAD = re.compile(
    r'\*\(\s*(?P<ty>int|uint|undefined4|MeU32|MeI32)\s*\*\)'
    r'\(\((?:kd_iptr|kd_uptr)\)\w+ \+ '
    r'\(\(int\)\(\(char \*\)&\(\((?:struct )?(?P<T>\w+) \*\)0\)->(?P<F>[\w.\[\]]+)'
    r' - \(char \*\)0\)\)\)')
WIDE_DECL = r'(?m)^\s*kd_[iu]ptr\s+%s\s*;'
_FSZ = re.compile(r'char \(\*\)\[(\d+)\]')
_FCACHE = {}


def field_size(T, F, bits, root):
    """sizeof(T::F) under one data model, read out of the compiler's own type
    printer. A field that cannot be measured returns None and the site declines;
    nothing here invents a number."""
    key = (T, F, bits)
    if key in _FCACHE:
        return _FCACHE[key]
    inc = os.path.join(root, 'include')
    os.makedirs(os.path.join(kd_paths.SCRATCH, 'kd_narrowload'), exist_ok=True)
    src = os.path.join(kd_paths.SCRATCH, 'kd_narrowload', 'p.c')
    head = ('#include "%s/kd_compat.h"\n#include "%s/kd_karma.h"\n'
            '#include "%s/kd_types.h"\n' % ((kd_paths.MD_INC,) * 3))
    open(src, 'w').write(head + 'char kd_probe[sizeof(((%s *)0)->%s)];\n'
                                'int kd_force = &kd_probe;\n' % (T, F))
    r = subprocess.run(['gcc', bits, '-DLINUX'] + kd_paths.includes(inc)
                       + ['-I' + kd_paths.MD_INC, '-c', '-o', os.devnull, src],
                       capture_output=True, text=True)
    m = _FSZ.search(r.stderr)
    _FCACHE[key] = int(m.group(1)) if m else None
    return _FCACHE[key]


def widen_named_field_loads(path, root):
    """Rule C. Returns (widened, declined) — declined sites are reported.

    ★ THE DESTINATION IS WIDENED TOO WHEN IT IS STILL AN `int`. Ghidra reuses one
    local for several unrelated things — in `MdtBcl3`'s solver `iVar15` is a row
    index in one statement and an `MdtBody *` in the next — so
    `fix_narrow_pointers` will not widen it, and rule C's "destination is already
    pointer-width" test skips it. But `kd_iptr` IS `int` at 32-bit pointer width,
    so promoting the DECLARATION is a no-op on every shipping target by
    construction, and at LP64 it is right for both uses: the index values fit and
    the pointer stops being truncated. It is still compiled and compared rather
    than argued."""
    text = open(path, errors='ignore').read()
    out, done, dec = text, 0, []
    promote = set()
    for m in NAMED_LOAD.finditer(text):
        v, ty, T, F = m.group('v'), m.group('ty'), m.group('T'), m.group('F')
        if not re.search(WIDE_DECL % re.escape(v), text):
            if re.search(r'(?m)^\s*(?:int|uint)\s+%s\s*;' % re.escape(v), text):
                promote.add(v)             # widen the declaration as well
            else:
                continue                   # destination is not pointer-width
        a = field_size(T, F, '-m32', root)
        b = field_size(T, F, '-m64', root)
        if a is None or b is None:
            dec.append('%s::%s cannot be measured' % (T, F))
            continue
        if not (a == 4 and b == 8):
            # ⚠ A GENUINE int FIELD. Widening this load would read four bytes
            # PAST it. The measurement is the gate, not the shape.
            dec.append('%s::%s is %d/%d, not a pointer that grew' % (T, F, a, b))
            continue
        new = WIDEN[ty]
        old_txt = m.group(0)
        out = out.replace(old_txt, old_txt.replace('*(%s *)' % ty,
                                                   '*(%s *)' % new, 1))
        done += 1
    # ⚠ SIGNEDNESS SURVIVES THE PROMOTION. `uint -> kd_iptr` is not a widening,
    # it is a sign change, and it cost MdtBcl its byte-identity on three
    # declarations that had nothing else wrong with them.
    for v in sorted(promote):
        out = re.sub(r'(?m)^(\s*)(int|uint)(\s+%s\s*;)' % re.escape(v),
                     lambda mm: '%s%s%s' % (mm.group(1),
                                            'kd_iptr' if mm.group(2) == 'int'
                                            else 'kd_uptr', mm.group(3)), out)
    # ---- RULE E, over what rule C left. A site rule C repaired now spells its
    # cast `*(kd_iptr *)` and no longer matches, so this sees only the loads with
    # no pointer-width destination to key on — which is every INLINE one.
    #
    # ⚠⚠ AN ASSIGNMENT TARGET IS NOT A LOAD, AND WIDENING ONE ALONE CORRUPTS.
    # The first version of this rule matched both sides of `=` and turned
    #     *(undefined4 *)(c + KD_OFFSET(MdtContact, head.mdtbody[1])) = uVar1;
    # into an EIGHT-byte store of a four-byte `uVar1`, zeroing the high half of a
    # pointer that had been valid. i386 stayed 145/145 and the three scenes
    # stayed bit-identical; the LP64 harness went red with an AddressSanitizer
    # error in `MdtBodyGetCenterOfMassPosition` and two trajectories that stopped
    # at row 52 and row 0. ★ THE LP64 HARNESS IS THE ONLY GATE THAT SEES THIS —
    # the third time this project has been told so.
    #
    # So a store is widened only when its SOURCE is a load this rule is widening
    # too: `*(NARROW *)dest = *(NARROW *)src` on two fields that both grow is a
    # whole-pointer copy and is the complete repair. A store whose source is a
    # narrow local is a DIFFERENT defect — the local needs widening first — and
    # is declined and reported rather than half-repaired.
    bare = 0
    ok = {}
    ms = list(BARE_LOAD.finditer(out))
    for m in ms:
        T, F, ty = m.group('T'), m.group('F'), m.group('ty')
        a = field_size(T, F, '-m32', root)
        b = field_size(T, F, '-m64', root)
        if a is None or b is None:
            dec.append('%s::%s cannot be measured (inline)' % (T, F))
            continue
        if not (a == 4 and b == 8):
            # ⚠ THE SAME GUARD AS RULE C, AND IT CARRIES MORE WEIGHT HERE. With
            # no destination to look at, the measurement is the ONLY thing
            # separating a truncated pointer from a genuine `int` field — and
            # widening a load of a genuine int reads four bytes past it.
            dec.append('%s::%s is %d/%d, not a pointer that grew (inline)'
                       % (T, F, a, b))
            continue
        ok[m.span()] = WIDEN[ty]
    accept = []
    for m in ms:
        if m.span() not in ok:
            continue
        if re.match(r'\s*=(?!=)', out[m.end():m.end() + 4]):
            end = out.find(';', m.end())
            end = len(out) if end < 0 else end
            if any(x.span() in ok and m.end() < x.start() < end for x in ms):
                accept.append(m)           # a whole-pointer copy: both sides
            else:
                dec.append('%s::%s is a STORE whose source is not a widened '
                           'load — the source needs widening first (inline)'
                           % (m.group('T'), m.group('F')))
            continue
        accept.append(m)
    for m in sorted(accept, key=lambda x: -x.start()):
        ty = m.group('ty')
        new = m.group(0).replace('*(%s *)' % ty, '*(%s *)' % ok[m.span()], 1)
        out = out[:m.start()] + new + out[m.end():]
        bare += 1
    if out != text:
        open(path, 'w').write(out)
    return done, bare, dec


# RULE D. `V = (NARROW *)((kd_iptr)&EXPR.FIELD + ...)` where FIELD is a POINTER
# that grows. The local is a word pointer, so `*V` reads four bytes of it.
ADDR_OF_FIELD = re.compile(
    r'(?P<v>\w+) = \((?P<ty>undefined4|int|uint) \*\)\(\(kd_iptr\)&'
    r'(?P<expr>[A-Za-z_][\w\[\]\.>-]*?)\s*\+')



# ★ RULE D, SECOND SHAPE: THE MEMBER IS NAMED BY THE offsetof IDIOM, NOT BY `&`.
# `ADDR_OF_FIELD` wants `(undefined4 *)((kd_iptr)&EXPR + ...)`, so it cannot see
# an address built by ARITHMETIC — which is how the aggregate walk is written:
#
#   puVar1 = (undefined4 *)((*(kd_uptr *)((char *)g + OFFSETOF(McdAggregate,elementTable)))
#                           + OFFSETOF(McdAggregateElement,mGeometry) + iVar13);
#   McdGeometryGetMassProperties((void *)*puVar1, ...);
#
# There is nothing to infer: `((char *)&((T *)0)->F - (char *)0)` NAMES the type
# and the field. `McdAggregateElement::mGeometry` is 4 at i386 and 8 at LP64, so
# `*puVar1` hands HALF a geometry pointer to `McdGeometryGetMassProperties`.
# MathEngine's own amd64 build reads it eight bytes wide —
# `mov 0x40(%rcx,%rax,1),%rax` — which is the confirmation, not the argument.
#
# ⚠ The same 4/8 measurement gates it as the first shape, so a field that does
# not grow is declined exactly as before.
OFFSETOF_FIELD = re.compile(
    r'(?P<v>\w+) = \((?P<ty>undefined4|int|uint) \*\)\('
    r'(?=[^;]*\(\(char \*\)&\(\((?P<T>\w+) \*\)0\)->(?P<F>[\w.]+) - \(char \*\)0\))')


def resolve_member(expr, text, root):
    """Follow `context->pools[3].contacts` to the member it names.

    ⚠ A MEMBER NAME IS NOT A TYPE. Four structs in this corpus declare a pointer
    called `contacts` — `McdBatchEntry`, `McdBatchContactPool`,
    `_McdIntersectResult` and `MstBridge` — so matching on the name alone is a
    coin toss. The expression says which: `context` is declared
    `McdBatchContext *`, its `pools` is an `McdBatchContactPool *`, and `[3]` of
    that is where `.contacts` lives. Each hop is read from the ORACLE, and a hop
    that cannot be resolved declines the site.

    Returns (owning tag, member name) or None."""
    import fix_literal_offsets as flo
    inc = os.path.join(root, 'include')
    bodies = flo.struct_bodies(inc)
    parts = [x for x in re.split(r'->|\.', expr) if x]
    base = re.sub(r'\[[^\]]*\]', '', parts[0])
    m = re.search(r'(?<![\w])([A-Za-z_]\w*)\s*\*\s*%s\b' % re.escape(base), text)
    if not m:
        return None
    tag = m.group(1)
    for hop in parts[1:-1]:
        hop = re.sub(r'\[[^\]]*\]', '', hop)
        body = bodies.get(tag)
        if not body:
            return None
        mm = re.search(r'([A-Za-z_]\w*)\s*\*?\s*%s\s*[;,\[]' % re.escape(hop),
                       re.sub(r'/\*.*?\*/', ' ', body, flags=re.S))
        if not mm:
            return None
        tag = mm.group(1)
    field = re.sub(r'\[[^\]]*\]', '', parts[-1])
    if tag not in bodies:
        return None
    return tag, field


def widen_field_address_pointers(path, root):
    """Rule D. Returns (widened, declined).

    `McdBatchContextDestroy` walks the contact pools and frees the last of every
    four through `(void *)*puVar1`, where `puVar1` is an `undefined4 *` pointing
    at a `contacts` POINTER. The other three in the same loop use
    `*(void **)(...)` and are fine; this one reads four bytes of an eight-byte
    pointer and hands the half to `free()`. It is the BR-Anubis shutdown SIGSEGV,
    and it is on every level teardown — the map sweep only surfaced it where the
    timing let the teardown finish.

    Rule A cannot see it: `(void *)*puVar1` dereferences a VARIABLE, not a
    `*(T *)` cast, so the `LOAD` pattern does not match and the site is counted
    as "a field or a plain variable". The repair is to type the POINTER instead
    of the load — `void **` — which is the same four-byte access at i386."""
    text = open(path, errors='ignore').read()
    out, done, dec = text, 0, []
    for m in ADDR_OF_FIELD.finditer(text):
        v, ty = m.group('v'), m.group('ty')
        if not re.search(r'(?m)^\s*%s\s*\*\s*%s\s*;' % (ty, re.escape(v)), out):
            continue
        r = resolve_member(m.group('expr'), text, root)
        if not r:
            dec.append('cannot resolve %s to a member' % m.group('expr'))
            continue
        T, f = r
        a = field_size(T, f, '-m32', root)
        b = field_size(T, f, '-m64', root)
        if not (a == 4 and b == 8):
            dec.append('%s::%s is %s/%s, not a pointer that grew' % (T, f, a, b))
            continue
        out = re.sub(r'(?m)^(\s*)%s(\s*)\*(\s*%s\s*;)' % (ty, re.escape(v)),
                     r'\1void\2**\3', out)
        out = out.replace('%s = (%s *)((kd_iptr)&' % (v, ty),
                          '%s = (void **)((kd_iptr)&' % v)
        done += 1
    # the second shape: the member named by the offsetof idiom
    for m in OFFSETOF_FIELD.finditer(text):
        v, ty, T, F = m.group('v'), m.group('ty'), m.group('T'), m.group('F')
        if not re.search(r'(?m)^\s*%s\s*\*\s*%s\s*;' % (ty, re.escape(v)), out):
            continue
        a = field_size(T, F, '-m32', root)
        b = field_size(T, F, '-m64', root)
        if not (a == 4 and b == 8):
            dec.append('%s::%s is %s/%s, not a pointer that grew (offsetof)'
                       % (T, F, a, b))
            continue
        # ⚠⚠ RETYPING A LOCAL RESCALES EVERY PIECE OF POINTER ARITHMETIC ON IT,
        # AND THAT IS HOW THIS SHAPE FIRST WENT WRONG. `McdAggregate` has a
        # SECOND local matching this pattern which is also stepped along the
        # array:
        #     piVar1 = (int *)((char *)piVar1 + (int)sizeof(McdAggregateElement));
        # Retyping it to `void **` let a later pass re-derive that step as
        # `piVar1 + 0x11` — 0x11 * 4 = 68 = sizeof at i386, so BYTE-IDENTICAL,
        # and 0x11 * 8 = 136 at LP64 where the element is 72. A repair that
        # doubles a stride is worse than the truncation it fixes.
        # ★ So the local's every use must be the assignment itself or a plain
        # `*VAR`. Anything additive, indexed, or re-cast declines — which is
        # exactly the hand check that made `puVar1` safe.
        uses = [u for u in re.finditer(r'(?<![\w>])%s\b' % re.escape(v), out)]
        ok = True
        for u in uses:
            head = out[max(0, u.start() - 12):u.start()]
            tail = out[u.end():u.end() + 12]
            if re.search(r'\*\s*$', head):
                continue                      # *VAR
            if re.match(r'\s*=\s*\(', tail):
                continue                      # VAR = (cast)...
            if re.search(r'\*\s*\*\s*$|\bundefined4\s*\*\s*$|\bint\s*\*\s*$|\buint\s*\*\s*$', head):
                continue                      # the declaration
            ok = False
            break
        if not ok:
            dec.append('%s: not retyped — it is used in pointer arithmetic, and '
                       'retyping rescales it' % v)
            continue
        out = re.sub(r'(?m)^(\s*)%s(\s*)\*(\s*%s\s*;)' % (ty, re.escape(v)),
                     r'\1void\2**\3', out)
        out = out.replace('%s = (%s *)(' % (v, ty), '%s = (void **)(' % v)
        done += 1
    if out != text:
        open(path, 'w').write(out)
    return done, dec


# ★ RULE F. THE CALLEE'S DECLARED RETURN TYPE NAMES THE OBJECT, AND THAT IS
# EVIDENCE THE amd64 BUILD DECLINED TO GIVE.
#
#     undefined4 *puVar4;
#     puVar4 = McdFrameworkGetInteractions(frame, t1, t2);
#     ...
#     if ((code *)*puVar4 != (code *)0x0) {                  <- FOUR bytes
#         (**(MeBool (**)(McdModelPair *))(puVar4))(p);      <- called at EIGHT
#
# `McdFrame.h` declares `McdInteractions *MEAPI McdFrameworkGetInteractions(...)`
# and `McdCTypes.h` puts `McdHelloFn helloFn` at offset 0 of that struct, so `*V`
# is a FUNCTION POINTER: four bytes at i386, eight at LP64. The null test reads
# half of it while the call two lines down reads all of it.
#
# ⚠⚠ THE ORACLE CANNOT ANSWER THIS ONE AND SAID SO. `census-verdicts.md` recorded
# it "unresolved": the shipped amd64 `McdHello` uses BOTH `mov (%rax),%rax` and
# `mov (%rax),%eax` at displacement 0, so the disassembly cannot say which read
# this site is. Both are right — the four-byte one is
# `((...)->mGeometry)->mRefCtAndID`, `McdGeometry`'s first member, which is a
# genuine `MeU32` at offset 0 of a DIFFERENT object. A displacement is not an
# object, and the disassembly has no way to say whose. The HEADER does.
#
# ⚠ Rules A and B are structurally blind to it for the reason their own report
# names: `(code *)*puVar4` dereferences a VARIABLE, not a `*(T *)` cast, so the
# `LOAD` pattern cannot match and the site is counted as "a field or a plain
# variable". Rule C/E need the address spelled as an offsetof, and offset ZERO
# has no offsetof in it.
#
# THE GUARD IS THAT `V` STILL POINTS AT WHAT THE CALL RETURNED. Only the bare
# `*V` is rewritten, so arithmetic that does not store back to `V` is irrelevant;
# a second assignment or a `++` is not, and declines. The same 4-at-i386 /
# 8-at-LP64 measurement as every other rule here gates it, so a first member that
# is a genuine `int` (or an `MeVector3`, which is what `McdGjkNextAvailablePoint`
# returns into the corpus's other candidate) is declined rather than widened.
RETDECL = re.compile(r'(?<![\w*])(?:struct\s+)?(\w+)\s*\*\s*(?:MEAPI\s+)?(\w+)\s*\(')
NARROW_PTR_DECL = re.compile(
    r'(?m)^\s*(?P<ty>int|uint|undefined4|MeU32|MeI32)\s*\*\s*(?P<v>\w+)\s*;')
_RETS = {}
_FIRST = {}


def api_returns(root):
    """{function -> the struct tag it is declared to return a pointer to}.

    ⚠ SELF-CHECKED. A header walk that stops matching returns an empty map, and
    an empty map declines every site while printing the same clean zero as "there
    was nothing to find". Two known-positive declarations have to be in it."""
    if _RETS:
        return _RETS
    inc = os.path.join(root, 'include')
    for dp, _, files in os.walk(inc):
        for f in files:
            if not f.endswith('.h'):
                continue
            t = open(os.path.join(dp, f), errors='ignore').read()
            t = re.sub(r'/\*.*?\*/', ' ', t, flags=re.S)
            for m in RETDECL.finditer(t):
                _RETS.setdefault(m.group(2), m.group(1))
    for fn, want in (('McdFrameworkGetInteractions', 'McdInteractions'),
                     ('McdGjkNextAvailablePoint', 'McdGjkPoint')):
        if _RETS.get(fn) != want:
            sys.exit('fix_narrow_loads: SELF-CHECK FAILED — the oracle headers '
                     'declare %s as returning %r, want %r. The return-type scan '
                     'is broken and rule F would decline everything silently.'
                     % (fn, _RETS.get(fn), want))
    return _RETS


def first_member(T, root):
    """The name of `T`'s member at offset 0, or None.

    The name is PROPOSED by parsing the oracle's struct body and then CONFIRMED
    by the compiler: a candidate whose offset does not measure zero, or which
    does not exist, is dropped. So a mis-parse declines instead of naming the
    wrong field."""
    if T in _FIRST:
        return _FIRST[T]
    import fix_literal_offsets as flo
    bodies = flo.struct_bodies(os.path.join(root, 'include'))
    # ⚠ THE ORACLE INDEXES BY STRUCT TAG, THE HEADER RETURNS THE TYPEDEF NAME.
    # `McdInteractions*  MEAPI McdFrameworkGetInteractions(...)` names the
    # typedef; the body is filed under `_McdInteractions`. Looking up only the
    # spelling in the declaration finds NOTHING and declines every site while
    # printing a clean zero — which is the failure mode this project keeps
    # meeting. Both spellings are tried, and the compiler confirms whichever hits.
    body = bodies.get(T) or bodies.get('_' + T)
    _FIRST[T] = None
    if body:
        b = re.sub(r'/\*.*?\*/', ' ', body, flags=re.S)
        b = re.sub(r'//[^\n]*', ' ', b)
        m = re.search(r'([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*[;,]', b)
        if m and offset_zero(T, m.group(1), root):
            _FIRST[T] = m.group(1)
    return _FIRST[T]


def offset_zero(T, F, root):
    """`offsetof(T, F) == 0`, measured, at BOTH data models."""
    inc = os.path.join(root, 'include')
    os.makedirs(os.path.join(kd_paths.SCRATCH, 'kd_narrowload'), exist_ok=True)
    src = os.path.join(kd_paths.SCRATCH, 'kd_narrowload', 'o.c')
    head = ('#include "%s/kd_compat.h"\n#include "%s/kd_karma.h"\n'
            '#include "%s/kd_types.h"\n' % ((kd_paths.MD_INC,) * 3))
    open(src, 'w').write(
        head + 'char kd_probe[((char *)&((%s *)0)->%s - (char *)0) + 1];\n'
               'int kd_force = &kd_probe;\n' % (T, F))
    for bits in ('-m32', '-m64'):
        r = subprocess.run(['gcc', bits, '-DLINUX'] + kd_paths.includes(inc)
                           + ['-I' + kd_paths.MD_INC, '-c', '-o', os.devnull, src],
                           capture_output=True, text=True)
        m = _FSZ.search(r.stderr)
        if not m or int(m.group(1)) != 1:
            return False
    return True


def widen_returned_object_loads(path, root):
    """Rule F. Returns (widened, declined)."""
    text = open(path, errors='ignore').read()
    rets = api_returns(root)
    out, done, dec = text, 0, []
    for d in NARROW_PTR_DECL.finditer(text):
        v, ty = d.group('v'), d.group('ty')
        asgn = re.findall(r'(?<![\w])%s\s*=(?!=)' % re.escape(v), text)
        call = re.search(r'(?<![\w])%s\s*=\s*(\w+)\s*\(' % re.escape(v), text)
        if not call or len(asgn) != 1:
            continue                    # re-assigned: `*V` is not what it returned
        if re.search(r'(?<![\w])%s\s*(?:\+\+|--)|(?:\+\+|--)\s*%s(?![\w])'
                     % (re.escape(v), re.escape(v)), text):
            continue
        T = rets.get(call.group(1))
        if not T:
            continue
        F = first_member(T, root)
        if not F:
            dec.append('%s returns %s *, whose first member cannot be named'
                       % (call.group(1), T))
            continue
        a = field_size(T, F, '-m32', root)
        b = field_size(T, F, '-m64', root)
        if a is None or b is None:
            dec.append('%s::%s cannot be measured (returned object)' % (T, F))
            continue
        if not (a == 4 and b == 8):
            dec.append('%s::%s is %s/%s, not a pointer that grew (returned object)'
                       % (T, F, a, b))
            continue
        # ⚠ ONLY THE BARE DEREF, AND `*` IS ALSO MULTIPLICATION. `(code *)*V` is
        # a cast applied to a load; `pfVar1[2]*V` would be a product, and a
        # pattern that cannot tell them apart would corrupt arithmetic. So each
        # `*V` is classified by what precedes it — a cast to a pointer type, or
        # an operator/opening bracket — and anything else is REPORTED, never
        # rewritten.
        CAST = re.compile(r'\(\s*(?:struct\s+)?[A-Za-z_][\w ]*\*+\s*\)$')
        hits = []
        for m in re.finditer(r'\*\s*%s\b' % re.escape(v), out):
            if d.start() <= m.start() < d.end():
                continue                 # the declaration `undefined4 *V;`
            head = out[:m.start()].rstrip()
            if CAST.search(head) or (head and head[-1] in '(,=!&|^+-<>?:;{}'):
                hits.append(m)
            else:
                dec.append('%s: `*%s` at %d is not a classifiable deref '
                           '(could be a product) — left alone' % (v, v, m.start()))
        if hits:
            for m in sorted(hits, key=lambda x: -x.start()):
                out = (out[:m.start()] + '*(%s *)%s' % (WIDEN[ty], v)
                       + out[m.end():])
            done += len(hits)
            dec.append('%-24s -> %s::%s is 4/8, %d bare load(s) widened to %s'
                       % (v + ' = ' + call.group(1) + '()', T, F,
                          len(hits), WIDEN[ty]))
    if out != text:
        open(path, 'w').write(out)
    return done, dec


def main():
    srcdir, build = sys.argv[1], sys.argv[2]
    root = sys.argv[3] if len(sys.argv) > 3 else kd_paths.METOOLKIT_DIR
    if not CC or not os.path.exists(CC):
        print(f'fix_narrow_loads: no NDK at {NDK} — set KD_NDK.', file=sys.stderr)
        return 2
    cf = cflags(root)
    tot = touched = fld = fbits = other = 0
    named, inline, named_dec = 0, 0, []
    retobj = 0
    for fn in sorted(os.listdir(srcdir)):
        if not fn.endswith('.c'):
            continue
        base = fn[:-2]
        if not os.path.exists(os.path.join(build, base + '.o')):
            continue                          # only what is in the build
        n, a, b, c = fix_file(os.path.join(srcdir, fn), cf)
        tot += n; fld += a; fbits += b; other += c
        touched += 1 if n else 0
        # ---- RULE C, after the diagnostic loop: the sites it cannot see
        # because fix_narrow_pointers already made the destination an integer.
        k, kb, d = widen_named_field_loads(os.path.join(srcdir, fn), root)
        named += k
        inline += kb
        named_dec += ['%-24s %s' % (fn, x) for x in d]
        # ---- RULE D: a word pointer AT a growing pointer field
        k2, d2 = widen_field_address_pointers(os.path.join(srcdir, fn), root)
        named += k2
        named_dec += ['%-24s %s' % (fn, x) for x in d2]
        # ---- RULE F: the CALLEE's declared return type names the object
        k3, d3 = widen_returned_object_loads(os.path.join(srcdir, fn), root)
        retobj += k3
        named_dec += ['%-24s %s' % (fn, x) for x in d3]
    print(f'  {tot} narrow pointer LOAD(s) widened in {touched} object(s)')
    print(f'  {named} named-field LOAD(s) widened by measurement (rule C)')
    print(f'  {inline} INLINE named-field LOAD(s), no destination (rule E)')
    print(f'  {retobj} LOAD(s) at offset 0 of a call\'s DECLARED return type (rule F)')
    for x in named_dec:
        print(f'    declined: {x}')
    print(f'  declined: {fld} narrow struct field(s) — a LAYOUT question, see kd_types.h')
    print(f'            {fbits} KD_FBITS float bit-pun(s) — not pointers')
    print(f'            {other} unrecognised shape(s) — reported, not guessed')
    return 0


if __name__ == '__main__':
    sys.exit(main())
