#!/usr/bin/env python3
"""pair_compare.py <ref.txt> <c32.txt> <c64.txt> [<wasm32.txt>] — the verdict for pair_lp64.sh.

Each line is a case of pair_lp64.c: `<pair> <category> <index> <digest> <knife> <ret> <touch> <count> <normal x3>`
then per contact `<dims> <separation> <position x3> <normal x3>`; floats as bit patterns, `u` where the function
did not write the field. Exit 0 = pass, 1 = a difference, 2 = not comparable (inputs differ, a line is malformed).

THREE RULES.

1. c64 against c32, EXACTLY, and wasm32 against c32, EXACTLY. The same recovered source with the same SSE
   arithmetic, so only the pointer width (c64) or the compiler and its libm (wasm32) differ: every token, the
   definedness of each field and the build's own knife flag included. A case missing from a candidate (a crash, a
   trap: the cases after it never ran) is a difference.

2. c32 against ref, every DECISION the same — ret, touch, the contact count and the contacts' dims as a multiset —
   except on a case the reference marks as a decision knife edge (bit 0): one where the SHIPPED library's own
   answer changes when model2's origin, or a row of either model's rotation, moves 4 ulps (pair_lp64.sh's
   KD_PAIR_NUDGE; difftest_pair.c's KD_JITTER, per case). The reference is x87
   code from gcc 3.2 and the candidate rounds every operation to float, so where the shipped answer is decided by
   rounding, either answer is right; nowhere else is.

3. c32 against ref, every VALUE within 1e-3 where the decisions agree: the result normal, and each contact matched
   to the candidate's nearest contact of the same dims (the order contacts come out in carries no meaning, and
   Box x Cylinder emits equal-depth contacts in another order at a tie), except on a case the reference marks as
   a knife edge of either kind (bit 1: its values move by more than 1e-3 under the same nudges — Box x
   Cylinder's cap lying flat on a face, whose polygon is oriented by rounding noise). A field the reference wrote
   and the candidate did not is a difference: that is what a field read at the wrong offset looks like.

What rules 2 and 3 leave is the recovered source's own, at every width (c64 and wasm32 are c32 to the bit): Box x
Cylinder's contact count one apart where the 1%-of-depth contact filter or the segment clip is decided by x87
against SSE rounding that no input nudge reproduces in the shipped library. It is counted per pair and
category and asserted against `KD_BASE_PAIR` (test/baselines.sh) at the case count it was measured at, in both
directions, as lineseg_compare.py asserts its shared differences.
"""
import os
import struct
import sys
from collections import defaultdict

TOL = 1e-3
CATS = ['scatter', 'resting', 'deep', 'near-miss', 'edge', 'grid']


def fl(tok):
    return None if tok == 'u' else struct.unpack('>f', bytes.fromhex(tok))[0]


def load(path):
    head, rows = [], {}
    with open(path) as f:
        for line in f:
            if line.startswith('#'):
                head.append(line.strip())
                continue
            p = line.split()
            if len(p) < 11 or (p[7] != 'u' and len(p) != 11 + 8 * int(p[7])):
                sys.exit('pair_compare: %s: malformed line %r' % (path, line[:100]))
            rows[(p[0], int(p[1]), int(p[2]))] = p
    return head, rows


def contacts(p):
    if p[7] == 'u':
        return None
    out = []
    for k in range(int(p[7])):
        t = p[11 + 8 * k: 19 + 8 * k]
        out.append((t[0], [fl(x) for x in t[1:]]))
    return out


def decision(p):
    c = contacts(p)
    return (p[5], p[6], p[7], tuple(sorted(d for d, _ in c)) if c is not None else None)


def delta(a, b):
    """(largest |a-b| over the fields a defines, whether b left one of them undefined)"""
    worst, undef = 0.0, False
    for x, y in zip(a, b):
        if x is None:
            continue
        if y is None:
            undef = True
            continue
        worst = max(worst, abs(x - y))
    return worst, undef


def values(r, c):
    """(worst value difference, a field the reference wrote and the candidate did not) for agreeing decisions"""
    worst, undef = delta([fl(x) for x in r[8:11]], [fl(x) for x in c[8:11]])
    left = list(contacts(c))
    for dims, rv in contacts(r):
        best = None
        for j, (cd, cv) in enumerate(left):
            if cd != dims:
                continue
            d, u = delta(rv, cv)
            if best is None or d < best[0]:
                best = (d, u, j)
        d, u, j = best
        worst, undef = max(worst, d), undef or u
        del left[j]
    return worst, undef


def baseline():
    """{(pair, category): differences} and the case count it was measured at"""
    out, n = {}, None
    for line in os.environ.get('KD_BASE_PAIR', '').split('\n'):
        p = line.split()
        if not p or p[0].startswith('#'):
            continue
        if p[0] == 'cases-per-category':
            n = int(p[1])
            continue
        out[(p[0], CATS.index(p[1]))] = int(p[2])
    return out, n


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    names = ['ref', 'c32', 'c64', 'wasm32'][:len(sys.argv) - 1]
    data = [load(p) for p in sys.argv[1:]]
    heads = {n: [h for h in d[0] if 'intersect' in h] for n, d in zip(names, data)}
    rows = {n: d[1] for n, d in zip(names, data)}
    ref = rows['ref']
    print('  pairs: %s' % '; '.join(h[2:] for h in heads['ref']))
    for n in names[1:]:
        if not data[names.index(n)][0]:
            print('  %s printed nothing: it died before its first line (pair_lp64.sh says how)' % n)
            return 1
        if heads[n] != heads['ref']:
            print('  %s registers DIFFERENT interactions: %s' % (n, heads[n]))
            return 1

    bad = 0
    # ---- the inputs: every build was handed the same case, bit for bit, or nothing here means anything ----
    for n in names[1:]:
        other = [k for k in ref if k in rows[n] and rows[n][k][3] != ref[k][3]]
        if other:
            print('  NOT COMPARABLE: %d case(s) reached %s with other inputs than the reference, e.g. %s %s #%d '
                  '(digest %s / %s): pair_cases.h is not bit-identical there' % (
                      len(other), n, other[0][0], CATS[other[0][1]], other[0][2], ref[other[0]][3],
                      rows[n][other[0]][3]))
            return 2
    if any(k not in rows['c32'] for k in ref):
        print('  NOT COMPARABLE: the 32-bit control did not run every case')
        return 2

    # ---- rule 1: c64 and wasm32 against c32, exactly ------------------------------------------------
    for n in names[2:]:
        missing = [k for k in rows['c32'] if k not in rows[n]]
        diff = [k for k in rows['c32'] if k in rows[n] and rows[n][k][3:] != rows['c32'][k][3:]]
        per = defaultdict(int)
        for k in diff:
            per[k[0]] += 1
        if missing or diff:
            bad += len(missing) + len(diff)
            print('  FAIL %s against c32: %d case(s) missing, %d differ%s' % (
                n, len(missing), len(diff), (' (' + ', '.join('%s %d' % kv for kv in sorted(per.items())) + ')')
                if per else ''))
            for k in (missing[:3] + diff[:5]):
                print('     %s %-9s #%-5d c32  %s' % (k[0], CATS[k[1]], k[2], ' '.join(rows['c32'][k][4:14])))
                if k in rows[n]:
                    print('     %s %-9s #%-5d %-4s %s' % (k[0], CATS[k[1]], k[2], n, ' '.join(rows[n][k][4:14])))
        else:
            print('  %s is BIT-IDENTICAL to c32 in every case (%d), every field and its definedness'
                  % (n, len(rows['c32'])))

    # ---- rules 2 and 3: c32 against the shipped library ---------------------------------------------
    stat = defaultdict(lambda: defaultdict(int))
    worst = defaultdict(float)
    fails = []
    for k, r in ref.items():
        c = rows['c32'][k]
        s = stat[(k[0], k[1])]
        s['cases'] += 1
        s['touch'] += r[6] == '1'
        s['knife'] += r[4] != '0'
        if r[5] == 'u':
            s['undefined'] += 1
            continue
        knife = int(r[4])
        if decision(r) != decision(c):
            if knife & 1:
                s['knife-decision'] += 1
            else:
                s['fail'] += 1
                fails.append((k, 'decision: ref ret/touch/count %s %s %s dims %s, c32 %s %s %s dims %s'
                              % (decision(r)[:3] + (list(decision(r)[3] or ()),)
                                 + decision(c)[:3] + (list(decision(c)[3] or ()),))))
            continue
        d, undef = values(r, c)
        if undef:
            s['fail'] += 1
            fails.append((k, 'a field the reference wrote is undefined in c32'))
        elif d > TOL:
            if knife:
                s['knife-value'] += 1
            else:
                s['fail'] += 1
                fails.append((k, 'a value %.3g apart' % d))
        else:
            worst[(k[0], k[1])] = max(worst[(k[0], k[1])], d)

    # knife: cases the reference marks; dec@k / val@k: where c32 decides differently / a value is apart there
    # (allowed); other: a difference anywhere else (asserted against KD_BASE_PAIR below)
    print('\n  %-15s %-9s %5s %6s %6s %6s %6s %6s  %8s' % (
        'pair', 'category', 'cases', 'touch', 'knife', 'dec@k', 'val@k', 'other', 'max|dv|'))
    for key in sorted(stat):
        s = stat[key]
        print('  %-15s %-9s %5d %6d %6d %6d %6d %6d  %8.1e' % (
            key[0], CATS[key[1]], s['cases'], s['touch'], s['knife'], s['knife-decision'],
            s['knife-value'], s['fail'], worst[key]))
    nk = sum(s['knife-decision'] + s['knife-value'] for s in stat.values())
    nudge = ([h.split('nudge=')[1].split()[0] for h in data[0][0] if 'nudge=' in h] or ['?'])[0]
    print('\n  c32 differs from the shipped library on %d knife edge(s) (the shipped answer moves when its inputs move'
          ' %s ulps), allowed' % (nk, nudge))
    got = defaultdict(int)
    for k, _why in fails:
        got[(k[0], k[1])] += 1
    base, base_n = baseline()
    ncases = max(s['cases'] for s in stat.values()) if stat else 0
    print('  differences from the shipped library that are NOT a knife edge: %d (c64 and wasm32 are c32 to the bit,'
          ' so these are the recovered source at every width)' % len(fails))
    for key in sorted(set(got) | set(base)):
        print('     %-15s %-9s %5d   baseline %s' % (key[0], CATS[key[1]], got.get(key, 0), base.get(key, '-')))
    for k, why in fails[:10]:
        print('     %s %-9s #%-5d %s' % (k[0], CATS[k[1]], k[2], why))
    if base_n is None:
        if fails:
            bad += len(fails)
            print('  FAIL — no KD_BASE_PAIR to hold them to')
    elif base_n != ncases:
        print('  (the baseline was measured at %d cases per category, this run is %d: reported, not asserted)'
              % (base_n, ncases))
    elif dict(got) != {k: v for k, v in base.items() if v}:
        bad += 1
        print('  FAIL — they MOVED from test/baselines.sh KD_BASE_PAIR. Not automatically a bug, and never a reason'
              ' to edit the baseline unread: find out why.')
    else:
        print('  as recorded in test/baselines.sh; every other case gives the shipped decisions, every value within %g'
              % TOL)
    print('  -> %s' % ('PASS' if bad == 0 else 'FAIL'))
    return 0 if bad == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
