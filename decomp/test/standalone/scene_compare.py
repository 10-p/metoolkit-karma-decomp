#!/usr/bin/env python3
"""scene_compare.py [--floor F] [--envelope JIT.csv [--factor K] [--abs A]] [--name NAME] <ref.csv> <cand.csv>
— two trajectories of one scene, compared.

The scenes print `step,<value>,...` per row (scene_chain.c and its siblings). This reads both files and says:

  - whether they are byte-identical (the LP64 question: only the pointer width differs);
  - the first differing step and the largest difference on it, with its column. On a contact or a stiff-limit
    scene a last-bit difference grows without bound, so the FIRST difference is the reading that tells
    arithmetic from a defect: substitute_test.sh's and lp64_run.sh's rule;
  - the largest difference over the run, and where;
  - non-finite samples, and a row count that does not match (a short run never reads as a match).

Exit status: 0 when the files are byte-identical. Otherwise 0 only when the rows match in number, nothing is
non-finite, and every condition given holds:

  --floor F       the largest difference on the first differing step is at most F (lp64_pipeline.sh's
                  first-difference floor is 1e-5: two orders above the measured float noise, two below the
                  smallest real defect it has seen);
  --envelope J    J is the REFERENCE's own run with its initial conditions nudged by one unit in the last place
                  (a scene's `jitter` mode). Per column, the candidate's largest departure from the reference
                  must be at most K (--factor, 10) times the reference's own largest departure from itself,
                  or K times A (--abs, 1e-6) where the nudge barely moves the column. A first difference alone
                  cannot see a wrong coefficient whose effect grows from zero (a suspension's Kp and Kd swapped
                  first differ by 4.8e-7, at the landing, and end 23.7 apart); a fixed bound over the run cannot
                  tell a defect from a stiff limit that amplifies the last bit (Golem's elbow: 0.39 between two
                  runs of MathEngine's own library one unit apart). The original's own sensitivity can.
"""
import math
import sys


def load(path):
    rows = []
    head = None
    for line in open(path):
        f = line.strip().split(',')
        if not f or not f[0]:
            continue
        try:
            int(f[0])
        except ValueError:
            head = f
            continue
        rows.append(f)
    return head, rows


def main():
    args = sys.argv[1:]
    floor = None
    name = ''
    if '--floor' in args:
        i = args.index('--floor')
        floor = float(args[i + 1])
        del args[i:i + 2]
    env = None
    factor, absmin = 10.0, 1e-6
    for opt in ('--envelope', '--factor', '--abs'):
        if opt in args:
            i = args.index(opt)
            v = args[i + 1]
            del args[i:i + 2]
            if opt == '--envelope':
                env = v
            elif opt == '--factor':
                factor = float(v)
            else:
                absmin = float(v)
    if '--name' in args:
        i = args.index('--name')
        name = args[i + 1] + ' '
        del args[i:i + 2]
    ref_path, cand_path = args[:2]
    head, a = load(ref_path)
    _, b = load(cand_path)
    if a and open(ref_path, 'rb').read() == open(cand_path, 'rb').read():
        print(f'  {name}BIT-IDENTICAL ({len(a)} rows)')
        return 0
    if len(a) != len(b) or not a:
        print(f'  {name}INCOMPLETE: {len(b)} row(s) against the reference\'s {len(a)}')
        return 1
    col = (lambda k: head[k] if head and k < len(head) else f'col{k}')
    first = None
    worst = (0.0, None, None)
    nonfinite = 0
    for ra, rb in zip(a, b):
        step_worst = (0.0, None)
        for k, (x, y) in enumerate(zip(ra[1:], rb[1:]), 1):
            fx, fy = float(x), float(y)
            if not (math.isfinite(fx) and math.isfinite(fy)):
                if fx != fy and not (math.isnan(fx) and math.isnan(fy)):
                    nonfinite += 1
                continue
            d = abs(fx - fy)
            if d > step_worst[0]:
                step_worst = (d, k)
            if d > worst[0]:
                worst = (d, int(ra[0]), k)
        if first is None and step_worst[0] > 0:
            first = (int(ra[0]), step_worst[1], step_worst[0])
    msg = f'  {name}{len(a)} rows: '
    if first is None:
        msg += 'every value equal (the files differ in spelling only)'
    else:
        msg += (f'first difference step {first[0]} ({col(first[1])}, {first[2]:.2e}), '
                f'worst {worst[0]:.2e} at step {worst[1]} ({col(worst[2])})')
    if nonfinite:
        msg += f'; {nonfinite} NON-FINITE sample(s)'
    ok = nonfinite == 0 and (floor is not None or env is not None)
    if floor is not None:
        fok = first is None or first[2] <= floor
        ok = ok and fok
        msg += f'  -> {"within" if fok else "BEYOND"} the {floor:g} first-difference floor'
    print(msg)
    if env is not None:
        _, j = load(env)
        if len(j) != len(a):
            print(f'  {name}  the envelope run has {len(j)} row(s) against {len(a)}: no envelope')
            return 1
        ncol = len(a[0]) - 1
        dev = [0.0] * ncol
        own = [0.0] * ncol
        for ra, rb, rj in zip(a, b, j):
            for k in range(ncol):
                x, y, z = float(ra[k + 1]), float(rb[k + 1]), float(rj[k + 1])
                if math.isfinite(x) and math.isfinite(y):
                    dev[k] = max(dev[k], abs(x - y))
                if math.isfinite(x) and math.isfinite(z):
                    own[k] = max(own[k], abs(x - z))
        ratio = [d / max(e, absmin) for d, e in zip(dev, own)]
        k = max(range(ncol), key=lambda i: ratio[i])
        over = [col(i + 1) for i in range(ncol) if ratio[i] > factor]
        eok = not over
        ok = ok and eok
        print(f'  {name}  against MathEngine\'s own 1-ulp departure: worst {col(k + 1)} {dev[k]:.2e} where '
              f'the original departs {own[k]:.2e} from itself ({ratio[k]:.2g}x)  -> '
              + ('within' if eok else 'BEYOND') + f' {factor:g}x' + ('' if eok else ': ' + ' '.join(over[:8])))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
