"""Rebuild the 72 s release trailer from the dream and study input traces.

Prepare after running FrameList.py. Capture each generated list once at
1920x1080 in VerifyWindows.ps1, then pass the two capture directories to
render. No game state is injected. Only the title is held as a still.
"""
from collections import Counter
from pathlib import Path
import argparse
import csv
import functools
import json
import re
import subprocess
import wave

import numpy as np

ROOT = Path(__file__).resolve().parents[1]
HZ, FPS, RATE = 60, 30, 44100
# Label, input offset, output frames, working caption, optional still.
EDITS = [
    ["intro-2", -74, 78, "盐港"],
    ["intro-5", -55, 84, "空钟"],
    ["intro-12", -59, 78, "回应"],
    ["parry-13", -60, 60, "拖锚"],
    ["combo-3", -41, 60, "回枪"],
    ["study/review-fall", -92, 41, "倒下"],
    ["study/review-mark", -99, 55, "回灯"],
    ["study/review-live", -8, 84, "再来"],
    ["pier-ebb", -8, 81, "海床"],
    ["pier-flood", 0, 69, "起桥"],
    ["cross-3", -47, 60, "飞渡"],
    ["vault-danger-2", -28, 60, "灯井"],
    ["past-bridge-6", -47, 60, "伞影"],
    ["past-fury-2", -40, 60, "旧街"],
    ["tableau-7-0", -17, 58, "另一种答复"],
    ["tableau-7-1", -17, 58, "走马灯"],
    ["deck-walk", -45, 74, "候鸟号"],
    ["sea-wave-13", -43, 70, "浪头"],
    ["sea-parry-13", -41, 60, "破浪"],
    ["sail-13-5", 98, 90, "洋流"],
    ["rail-hit-4", -63, 60, "跃轨"],
    ["rail-order-2", -27, 60, "车长"],
    ["rail-fury-6", -29, 90, "末班"],
    ["incarnate-attack-4", -39, 45, "双生"],
    ["incarnate-attack-7", -38, 45, "天坠"],
    ["incarnate-attack-8", -53, 54, "吞灯"],
    ["boss-23-2", -14, 72, "镜海"],
    ["boss-22-3", -42, 72, "唱钟人"],
    ["watch-5-3", 147, 104, "灯塔"],
    ["intro-16", -116, 98, "留灯"],
    ["title", 0, 120, "归钟", 1],
]


def timeline(source):
    indices = {key: json.loads((source / (key + '.json')).read_text(encoding='utf-8-sig'))
               for key in ('study', 'dream')}
    for cue, offset, count, description, *still in EDITS:
        route, sep, tag = cue.partition('/')
        if not sep:
            route, tag = 'dream', route
        start = indices[route][tag] + offset
        assert start >= 0 and count > 0
        yield route, start, count, bool(still), description


def frames(segments):
    for route, first, size, still, _ in segments:
        for frame in range(size):
            yield route, first if still else first + frame * (HZ // FPS)


@functools.lru_cache(None)
def pcm(name):
    with wave.open(str(ROOT / 'Content' / 'Audio' / 'samples' / (name + '.wav'))) as data:
        assert data.getframerate() == RATE and data.getsampwidth() == 2
        block = np.frombuffer(data.readframes(data.getnframes()), '<i2')
        return block.reshape(-1, data.getnchannels()).astype('f') / 32768


def audio_events(trace, timeline):
    requested = {}
    elapsed = 0
    for route, start, duration, still, _ in timeline:
        if not still:
            for i in range(duration * HZ // FPS):
                requested.setdefault(route, {})[start+i] = elapsed + i
        elapsed += duration * HZ // FPS
    events = {}
    for route, want in requested.items():
        with (trace / (route + '.csv')).open(encoding='utf-8-sig', newline='') as stream:
            reader = csv.reader(stream)
            audio = next(reader).index('cues')
            for row in reader:
                target = want.pop(int(row[0]), None)
                if target is not None and row[audio].strip():
                    events[target] = row[audio].split()
            if want:
                raise ValueError(f'No input data for {len(want)} frames of {route}')
    return events


def prepare(traces, work):
    work.mkdir(parents=True, exist_ok=True)
    edits = list(timeline(traces))
    shots = list(frames(edits))
    if len(shots) != FPS * 72:
        raise ValueError('Unexpected length')
    for route in ('dream', 'study'):
        take = sorted(set(i for name, i in shots if name == route))
        assert len(take) <= 2400
        (work / f'{route}.txt').write_text(''.join(f'{i}\n' for i in take), encoding='ascii')
        print(f'{route}: {len(take)} different images')
    (work / 'segments.json').write_text(json.dumps(edits, ensure_ascii=False, indent=1), encoding='utf8')
    events = audio_events(traces, edits)
    (work / 'sounds.json').write_text(json.dumps(events), encoding='ascii')
    mix(work)


def mix(work):
    # All sources below are the game's own stereo stems and event samples.
    events = {int(k): v for k, v in json.loads((work / 'sounds.json').read_text()).items()}
    duration = 72 * RATE
    coast = pcm('coast')
    bed = np.tile(coast, (1 + duration // len(coast), 1))[:duration] * .12
    stems = [('spire', 0, 22, 8.48, .10, .88, .94),
             ('swell', 7.64, 17.64, 45.09, .49, 1.14, 1.09),
             ('duel', 44.35, 28.49, 65.26, .48, .8, .93),
             ('shore', 64.73, 5.0, 72, .68, 1.26, .89)]
    for name, at, source_time, until, up, down, gain in stems:
        start, length = round(at*RATE), round(until*RATE)-round(at*RATE)
        skip = round(source_time*RATE)
        clip = pcm(name)[skip:skip+length].copy()
        assert len(clip) == length
        k, l = round(up*RATE), round(down*RATE)
        clip[:k] *= np.sin(np.linspace(0, np.pi/2, k))[:, None]
        clip[-l:] *= np.cos(np.linspace(0, np.pi/2, l))[:, None]
        bed[start:start+length] += clip * gain

    # Preserve the 60 Hz sound cues even when the corresponding image is
    # between two captured frames. Use the game's per-effect variation and
    # cooldown rules. Lower footsteps and broad groups of overlapping hits.
    code = (ROOT/'Source'/'RPG'/'SeaAudioCommon.h').read_text(encoding='utf8')
    constants = re.findall(r'\{"(\w+)",\s*([.0-9]+)f(?:,\s*(\d+)(?:,\s*(\d+))?)?\}', code)
    bank = {k: (float(g), int(n or 1), int(ms or 50)) for k, g, n, ms in constants}
    levels = {'step': .24, 'hit': .31, 'kill': .47, 'warning': .41, 'arrow': .36, 'swing': .45,
              'heavy': .42, 'hurt': .58, 'fan': .43, 'click': .45, 'wave': .58, 'pawl': .85,
              'peal': .55, 'parry': .66, 'lance': .47, 'drag': .49, 'glass': .51}
    last, tally = {}, Counter()
    effects = np.zeros_like(bed)
    for tick, names in sorted(events.items()):
        sample = tick * (RATE // HZ)
        for cue in names:
            gain, variants, cooldown = bank[cue]
            if (sample-last.get(cue, -RATE))*1000 < RATE*cooldown:
                continue
            last[cue] = sample
            asset = cue + str(tally[cue] % variants) if variants > 1 else cue
            tally[cue] += 1
            block = pcm(asset)
            size = min(len(block), duration-sample)
            effects[sample:sample+size] += block[:size] * (gain * levels.get(cue, .6))
    result = bed + effects * .79
    # A soft knee catches simultaneous strikes without clipping the AAC track.
    hot = np.abs(result) > .56
    result[hot] = np.sign(result[hot])*(.56+.26*np.tanh((np.abs(result[hot])-.56)/.26))
    result[:2205] *= np.linspace(0, 1, 2205)[:, None]
    tail = round(.74*RATE)
    result[-tail:] *= np.cos(np.linspace(0, np.pi/2, tail))[:, None]**2
    print('events', sum(tally.values()), 'peak', round(float(20*np.log10(np.abs(result).max())), 2),
          'RMS', round(float(10*np.log10(np.mean(result**2))), 2))
    with wave.open(str(work/'film.wav'), 'wb') as f:
        f.setnchannels(2)
        f.setsampwidth(2)
        f.setframerate(RATE)
        f.writeframes(np.rint(result*32767).astype('<i2').tobytes())


def render(args):
    root = args.work
    sources = {'dream': args.dream, 'study': args.study}
    edits = json.loads((root/'segments.json').read_text(encoding='utf-8'))
    takes = [sources[k]/f'take-{i:06d}.png' for k, i in frames(edits)]
    assert len(takes) == 72 * FPS
    for filename in set(takes):
        if not filename.is_file() or filename.stat().st_size < 1024:
            raise ValueError(f'Missing capture {filename}')
        with filename.open('rb') as f:
            head = f.read(24)
        if head[:8] != b'\x89PNG\r\n\x1a\n' or head[16:24] != b'\x00\x00\x07\x80\x00\x00\x04\x38':
            raise ValueError(f'Expected a native 1920 x 1080 capture at {filename}')

    face = r"fontfile='C\:/Windows/Fonts/msyh.ttc'"
    show = ":enable='gte(t,68)'"
    filters = [
        'drawbox=x=148:y=882:w=537:h=95:color=0x06181b@0.84:t=fill'+show,
        'drawbox=x=148:y=882:w=3:h=95:color=0xe6c182@0.96:t=fill'+show,
        'drawtext='+face+":text='第十七声钟     /     Windows x64 正式版':fontcolor=0xffdb96:fontsize=26:x=175:y=894"+show,
        'drawtext='+face+":text='github.com/AureliusWu/RPG':fontcolor=white:fontsize=25:x=175:y=937"+show,
        'scale=iw:ih:out_color_matrix=bt709:out_range=tv', 'format=yuv420p',
        'fade=t=in:st=0:d=0.18', 'fade=t=out:st=71.43:d=0.57'
    ]
    opts = [args.ffmpeg, '-n', '-hide_banner', '-loglevel', 'warning',
            '-f', 'image2pipe', '-framerate', str(FPS), '-vcodec', 'png', '-threads', '2', '-i', 'pipe:0',
            '-i', str(root/'film.wav'), '-map', '0:v:0', '-map', '1:a:0', '-map_metadata', '-1',
            '-filter_threads', '2', '-vf', ','.join(filters), '-c:v', 'libx264', '-preset', 'medium',
            '-threads', '4', '-x264-params', 'keyint=60:min-keyint=15', '-crf', '17',
            '-pix_fmt', 'yuv420p', '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709',
            '-color_range', 'tv', '-c:a', 'aac', '-b:a', '256k', '-movflags', '+faststart',
            '-metadata', 'title=烬潮 · 归钟 — 第十七声钟  /  ASHTIDE v1.0.0',
            '-metadata', 'comment=Unreal 5.9 Shipping. Captured input replays at normal speed. Title held. Sound mixed from game stems and event cues.',
            str(args.output)]
    with subprocess.Popen(opts, stdin=subprocess.PIPE) as job:
        prev = None
        for i, name in enumerate(takes):
            if name != prev:
                data = name.read_bytes()
                prev = name
            job.stdin.write(data)
            if i % 300 == 299:
                print(f'{i+1} / {len(takes)}', flush=True)
        job.stdin.close()
        if job.wait():
            raise RuntimeError('Encoder failed')
    print(args.output, args.output.stat().st_size)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='task', required=True)
    plan = sub.add_parser('prepare')
    plan.add_argument('trace', type=Path)
    plan.add_argument('work', type=Path)
    sound = sub.add_parser('mix')
    sound.add_argument('work', type=Path)
    film = sub.add_parser('render')
    film.add_argument('work', type=Path)
    film.add_argument('dream', type=Path)
    film.add_argument('study', type=Path)
    film.add_argument('output', type=Path)
    film.add_argument('--ffmpeg', default='ffmpeg')
    args = parser.parse_args()
    if args.task == 'prepare':
        prepare(args.trace, args.work)
    elif args.task == 'mix':
        mix(args.work)
    else:
        render(args)


if __name__ == '__main__':
    main()
