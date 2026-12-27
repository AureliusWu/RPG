"""Create an offline gallery of original 1080p game captures. Standard library only."""
import argparse
from hashlib import sha256
from html import escape
import json
from pathlib import Path
import struct
import zipfile

HERE = Path(__file__).resolve().parent
# File stem, key from FrameList.py, title, caption. No frame is re-encoded.
SHOTS = [
    ('Harbour', 'intro-2', '空船驶回盐港', '岸上的铃响了十六次。第十七声，从船板底下传来。'),
    ('Answer', 'intro-15', '舱板下的敲击', '舱板下的人敲了三下。你也可以敲三下，告诉他你还在。'),
    ('Courtyard', 'landing-2', '绯灯枫庭', '先别急着过桥。纸匠阿绫在等三只纸鸟，母亲把写给她的信折在了里面。'),
    ('Hook', 'cross-3', '离地的捷径', '绞盘旁按 E 飞渡。半空中按下重击，落地时能震退围上来的敌人。'),
    ('Workshop', 'tableau-1-0', '写在船头的人', '给船起个名字。往后每次靠岸，码头上的人都会替沛喊一声。'),
    ('Wages', 'tableau-1-1', '工棚里的零钱', '也可以替学徒领回工钱。在走马灯里先看两个将来，回到沛身边再决定。'),
    ('Stars', 'tableau-7-1', '多出来的星', '测绘员宵想试试，把一束光照原路送回去，海那边会不会有人回答。'),
    ('Dream', 'past-bridge-6', '撑伞的人', '海主旧梦里，守灯人借来一把伞，走上对手曾经走过的街。'),
    ('Twins', 'incarnate-attack-4', '同一刀，两道刃', '借双生之相。你走开之后，半秒前那一刀还会在原地再响一次。'),
    ('Falling', 'incarnate-attack-7', '坠星', '借天坠之相。隔空出招，再用重击让三颗流星各自锁定目标。'),
    ('Lantern', 'vault-danger-2', '灯下遗迹', '穿过井下的灯阵，打倒掌灯人。带回的刻印能改变归潮的效果。'),
    ('Rewind', 'study/review-mark', '回灯', '回看倒下前的几秒。沿着受击标记，找出晚了一拍的那次弹反。'),
    ('Practice', 'study/review-live', '这一刀，自己接', '把画面拨到命中前，按 K 接手。反复试招，回到旅程时仍保留原来的结算。'),
    ('Ebb', 'path-ebb', '落潮时的路', '退去的海水露出低路。平台上的钟还可以再敲一次。'),
    ('Flood', 'path-flood', '桥从水里升起来', '再敲一声，浮船搭成高桥，走法随水位一起改变。'),
    ('Anchor', 'boss-13-2', '收锚人 · 缄', '让一艘浮船挡在你和锚头之间。等金线落下，趁收锚人拔锚时反击。'),
    ('Fleet', 'boss-boat-9', '舵轮上的交锋', '钟浪封住了两侧。看准红线交错的空隙，按空格冲出去。'),
    ('Voyage', 'sail-13-5', '远航', '冲浪、齐射、弹回飞弹。每片海都有一条远航水道，归来时多一面船旗。'),
    ('Home', 'deck-walk', '候鸟号', '八间舱室都修好了。沿着地毯走到船尾，挨个看看从旧梦里带回来的东西。'),
    ('Transfer', 'rail-warn-2', '天尽夜车', '车顶亮起叉号，按 E 跃向另一列车。越接近横梁擦身而过的那一刻，反击越重。'),
    ('Rail', 'rail-fury-6', '最后一班车', '车掌发令时，跃到他身边截令，也可以直接击中他三次。行李掉在车顶时，记得回来捡。'),
    ('Ledger', 'progress-1-0', '归航簿', '翻到八海这一页，查看船舱、旧梦、回信和还没完成的心愿。'),
    ('Mirror', 'boss-23-2', '镜海', '下一次落锤会记住你刚才出刀的位置。站上白镜，出刀，然后离开。'),
    ('Whale', 'watch-5-3', '借影灯塔', '第六夜，鲸背上的灯还亮着。按 E 放下影子，和它一起斩断缚住鲸的红索。'),
]


def frames(traces):
    index = {name: json.loads((traces/(name+'.json')).read_text(encoding='utf-8-sig'))
             for name in ('study', 'dream')}
    for n, (stem, key, title, text) in enumerate(SHOTS, 1):
        route, _, label = key.partition('/')
        if not label:
            route, label = 'dream', route
        yield n, f'{n:02}-{stem}.png', route, index[route][label], title, text


def plan(traces, work):
    # Merge with the film's capture lists to avoid running the routes twice.
    for name in ('study', 'dream'):
        original = work/(name+'.txt')
        indices = {i for _, _, route, i, _, _ in frames(traces) if route == name}
        if original.exists():
            indices.update(map(int, original.read_text().splitlines()))
        if len(indices)>2400 or min(indices)<0:
            raise ValueError('Invalid capture list')
        path = work/(name+'-gallery.txt')
        with path.open('x', encoding='ascii', newline='\n') as f:
            for i in sorted(indices):
                print(i,file=f)
        print(name,len(indices),'captures')


def build(args):
    directory = args.directory
    route_dirs = {'dream': args.dream, 'study': args.study}
    entries = {}
    links = []
    digests = set()
    shots = list(frames(args.traces))
    for num, name, route, i, title, caption in shots:
        raw = (route_dirs[route] / f'take-{i:06d}.png').read_bytes()
        assert raw[:8] == b'\x89PNG\r\n\x1a\n' and struct.unpack('>II',raw[16:24]) == (1920,1080)
        digest = sha256(raw).hexdigest()
        if digest in digests:
            raise ValueError('Repeated image '+name)
        digests.add(digest)
        url = 'Pictures/'+name
        entries[url] = raw
        active = ' aria-current="true"' if num == 1 else ''
        links.append(f'<a href="{url}" data-story="{escape(caption)}" aria-label="{num:02} {escape(title)}"{active}>'
                     f'<img src="{url}" alt="{escape(title)}" width="128" height="72"><span>{num:02}</span></a>')
    page = (HERE/'index.html').read_text(encoding='utf8')
    first = shots[0]
    for key,value in {'COUNT':str(len(links)), 'TITLE':escape(first[4]), 'DESCRIPTION':escape(first[5]),
                      'URL':'Pictures/'+first[1], 'STRIP':'\n'.join(links)}.items():
        page = page.replace('@@'+key+'@@',value)
    assert '@@' not in page
    entries['index.html'] = page.encode('utf8')
    for code in ('style.css','viewer.js'):
        entries[code]=(HERE/code).read_bytes()
    entries['SHA256SUMS.txt']=''.join(f'{sha256(data).hexdigest()}  {key}\n' for key,data in entries.items()).encode('ascii')
    if args.archive.exists() or directory.exists():
        raise FileExistsError('Choose a new gallery path and ZIP')
    (directory/'Pictures').mkdir(parents=True)
    with zipfile.ZipFile(args.archive,'x',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
        for key,data in entries.items():
            (directory/key).write_bytes(data)
            archive.writestr('AshTide-Gallery/'+key,data)
    with zipfile.ZipFile(args.archive) as archive:
        assert len(archive.namelist())==len(entries) and archive.testzip() is None
        for key,data in entries.items():
            if archive.read('AshTide-Gallery/'+key)!=data or (directory/key).read_bytes()!=data:
                raise ValueError('ZIP or file mismatch '+key)
    print('Verified',len(digests),'different, unmodified Shipping screenshots and the offline viewer.')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    sub=cli.add_subparsers(dest='task',required=True)
    listing=sub.add_parser('plan')
    listing.add_argument('traces',type=Path)
    listing.add_argument('work',type=Path)
    pack=sub.add_parser('pack')
    for name in ('traces','dream','study','directory','archive'):
        pack.add_argument(name,type=Path)
    a=cli.parse_args()
    if a.task=='plan':
        plan(a.traces,a.work)
    else:
        build(a)
