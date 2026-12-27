"""Summarise a routecheck inspect CSV. No playtimes are extrapolated here."""
import argparse
import collections
import csv
from pathlib import Path

PIERS = ['十七号泊位','鲸油市集','潮下印厂','引魂航道','封港堤','水面之下',
         '排钟学坊','无针表楼','屋檐雨廊','纸翼剧院','未寄邮塔','七重钟室','涨潮总站','缄默钟庭','镜海','无名港']
METRICS = ['移动探索','重复经过','交战和机关','菜单和阅读','阵亡重试']
def classify(row, previous):
    mode = int(row['mode'])
    stage = int(row['sea'])
    if float(row.get('intro', -1)) >= 0:
        return '菜单和阅读'
    if mode in (6,30,54,60):
        return '阵亡重试'
    if stage == 28 and mode == 46:
        return '移动探索'
    if mode != 1:
        return '菜单和阅读'
    if stage == 30:
        return '移动探索' if row.get('freed') == '1' else '交战和机关'
    if stage == 27 and int(row.get('watch', -1)) >= 0:
        return '交战和机关'
    if stage == 25:
        return '交战和机关' if int(row['task']) in (3,5,7,12,13,14,15) else '移动探索'
    if int(row['arena']) or int(row['site']) >= 0 or row.get('alert')=='1' or row.get('inTrial')=='1':
        return '交战和机关'
    if row.get('onReturn')=='1':
        return '重复经过'
    if not row.get('onReturn') and previous.get('visited',False):
        return '重复经过'
    return '移动探索'

def summarise(source):
    elapsed = 0.0
    rows = {}
    ever = set()
    count = 0
    last = {}
    with source.open(encoding='utf-8-sig',newline='') as handle:
        for r in csv.DictReader(handle):
            count += 1
            now = float(r['seconds'])
            if int(r['frame']) != count or now <= elapsed or now - elapsed > .10002:
                raise ValueError(f'Discontinuous time or index at frame {count}')
            elapsed_here,elapsed = now-elapsed,now
            stage = int(r['sea'])
            mode = int(r['mode'])
            if int(r.get('reel', 0)):
                key='回灯复盘'
            elif float(r.get('intro', -1)) >= 0:
                key='序幕'
            elif stage==25 or mode==29:
                route = int(r['course'])
                key = f'夜航 {1+route}' if route<6 else f'远航 {route-5}'
            elif stage==30 or (57<=mode<=62):
                line=int(r['railLine'])
                if not 0 <= line < 7:
                    raise ValueError(f'Unexpected night train at frame {count}')
                key=f'天尽夜车 {1+line}'
            elif stage==29:
                old = int(r['oldSea'])
                if not 1 <= old <= 8:
                    raise ValueError(f'Unexpected old sea at frame {count}')
                key=f'海主旧梦 {old}'
            elif stage==28:
                key='候鸟号'
            elif stage==27:
                night=int(r['watch'])
                if not 0 <= night <= 5:
                    raise ValueError(f'Bad night at frame {count}')
                key=f'借影灯塔 {night+1}'
            elif stage==26:
                key = '灯下遗迹 ' + r.get('vault','')
            elif stage < 9:
                key = '钟殿和回廊' if stage==0 else f'八海 {stage}'
            else:
                key = f'{stage-9:02d} {PIERS[stage-9]}'
            z = (key,int(r['zone']))
            if mode==1 and z!=last.get('zone'):
                last=dict(zone=z,visited=z in ever)
                ever.add(z)
            values = rows.setdefault(key,collections.Counter())
            values[classify(r,last)] += elapsed_here
    if not count: raise ValueError('No frames')
    return rows,elapsed,count

def write(source,path):
    groups,elapsed,count=summarise(source)
    with path.open('x',encoding='utf-8-sig',newline='') as dst:
        out=csv.writer(dst)
        out.writerow(['区域','总秒数',*METRICS])
        total=collections.Counter()
        for name,q in groups.items():
            out.writerow([name,round(sum(q.values()),3),*[round(q[h],3) for h in METRICS]])
            total.update(q)
        assert abs(sum(total.values())-elapsed)<.01
        out.writerow(['合计',round(elapsed,3),*[round(total[h],3) for h in METRICS]])
    print(f'frames={count} inputs={elapsed:.3f}s groups={len(groups)}')
    print({h:round(total[h],3) for h in METRICS})

if __name__ == '__main__':
    p=argparse.ArgumentParser()
    p.add_argument('trace',type=Path)
    p.add_argument('output',type=Path)
    args=p.parse_args()
    write(args.trace,args.output)
