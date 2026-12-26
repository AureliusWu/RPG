"""Compare each offhand against its matching single-weapon control.

Inputs are the two CSV files from VerifyRoutes.ps1 -Extra. Each ordered pair
gets the same primary, boss, chime policy, decision interval and offset.
A speed ratio is computed only when both opponents were defeated.
"""
import argparse
import csv
import statistics
from pathlib import Path

STEEL = ['归钟长剑', '霜墓重锤', '烬羽双刀', '引潮枪', '折帆刃']
KEY = ('district', 'weapon', 'decision_ms', 'offset', 'ring')


def read(path):
    result = {}
    with path.open(encoding='utf-8-sig', newline='') as source:
        for line in csv.DictReader(source):
            row = {name: float(value) if name in ('seconds', 'lastHp') else int(value)
                   for name, value in line.items()}
            key = tuple(row[name] for name in KEY) + (row['reserve'],)
            if key in result or row['clear'] not in (0, 1) or row['seconds'] <= 0:
                raise ValueError(f'Invalid or duplicate encounter {key}')
            if not 0 <= row['relay_hits'] <= row['switches']:
                raise ValueError(f'Invalid exchange counts {key}')
            result[key] = row
    return result


def compare(root):
    base = read(root / 'balance.csv')
    pairs = read(root / 'pairs.csv')
    expected = {(district, arm, ms, offset, ring, -1)
                for district in (4, 13, 14) for arm in range(5)
                for ms in (0, 100, 150, 200)
                for offset in range(max(1, 60 * ms // 1000))
                for ring in range(1 if district == 4 else 3)}
    if set(base) != expected:
        raise ValueError('Incomplete single-weapon controls')
    trials = {(d, a, m, t, r, b) for d, a, m, t, r, _ in expected
              for b in range(5) if a != b}
    if set(pairs) != trials:
        raise ValueError('Incomplete paired encounters')
    return [(base[match[:-1] + (-1,)], pair) for match, pair in pairs.items()]


def write(root, path):
    pairs = compare(root)
    with path.open('x', encoding='utf-8-sig', newline='') as f:
        output = csv.writer(f)
        output.writerow(['组别', '条件', '组数', '单武器胜', '双武器胜', '同时胜',
                         '用时变化中位数%', '换锋次数', '接刃命中'])
        def summarize(kind, name, selector):
            chosen = [(a, b) for a, b in pairs if selector(b)]
            speed = [b['seconds']/a['seconds'] for a, b in chosen if a['clear'] and b['clear']]
            pct = round(100*(statistics.median(speed)-1), 2) if speed else ''
            output.writerow([kind, name, len(chosen), sum(a['clear'] for a, _ in chosen),
                             sum(b['clear'] for _, b in chosen), len(speed), pct,
                             sum(b['switches'] for _, b in chosen),
                             sum(b['relay_hits'] for _, b in chosen)])
        summarize('全体', '同样开局', lambda b: True)
        for ms in (0, 100, 150, 200):
            summarize('按键间隔', f'{ms} ms', lambda b: b['decision_ms'] == ms)
        for d, name in [(4, '收锚人'), (14, '倒影'), (13, '唱钟人')]:
            summarize('首领', name, lambda b: b['district'] == d)
        for i, name in enumerate(STEEL):
            summarize('副武器', name, lambda b: b['reserve'] == i)
            for j, other in enumerate(STEEL):
                if i != j:
                    summarize('主手 / 副手', f'{name} / {other}',
                              lambda b: b['weapon'] == i and b['reserve'] == j)
    print(f'Compared {len(pairs)} matched pairings against 980 controls.')


if __name__ == '__main__':
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('directory', type=Path)
    ap.add_argument('report', type=Path)
    args = ap.parse_args()
    write(args.directory, args.report)
