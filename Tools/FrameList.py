"""Find repeatable screenshots in a 60 Hz routecheck inspect trace.

This never constructs game states. All screen captures still come from
VerifyWindows.ps1 driving the executable with the matching input recording.
"""
import argparse
import csv
import json
from pathlib import Path


def frames(trace):
    shots = {'title': 0}
    prev = None
    lesson = -1
    early = False
    last_weapon = -1
    last_trigger = 0
    deck_walk = 0
    handoff = -1000
    with trace.open(encoding='utf-8-sig', newline='') as inp:
        for row in csv.DictReader(inp):
            i = int(row['frame'])
            def keep(name, delay=0):
                shots.setdefault(name, i + delay)

            stage, mode, site, phase = (int(row[k]) for k in ('sea', 'mode', 'site', 'phase'))
            cues = row['cues'].split()
            picture = int(row.get('pavilion', -1))
            if picture >= 0 and row.get('finds') == '3':
                if int(row['request']) >= 2:
                    keep(f'reply-{stage}', 12)
                else:
                    keep(f'tableau-{stage}-{picture}', 20)
            page = int(row.get('logSheet', -1))
            if page >= 0:
                keep(f"progress-{page}-{row['logRow']}")
            review = int(row.get('reel', 0))
            if mode == 6 and not review:
                keep('review-fall', 70)
            if review == 1:
                keep('review-study')
                if float(row['remainingReel']) <= .12:
                    keep('review-mark')
            if review == 2:
                keep('review-live', 12)
                if int(row['deflect']) > 0:
                    keep('review-parry', 3)
                if int(row['attempt']) >= 2:
                    keep('review-retry')
            if review == 3:
                keep('review-result')
            intro = float(row.get('intro', -1))
            if intro >= 0:
                for n, at in enumerate((1.1, 3.8, 5.95, 7.9, 9.42, 10.77, 11.63, 13.9, 16, 18.77, 21.35, 22.93, 24.2, 25.37, 27.87, 30.32)):
                    if intro >= at:
                        keep(f'intro-{n+1}')
            weapon = int(row.get('weapon', -1))
            aspect = int(row.get('aspect', '0'))
            trying = int(row.get('trialMask', '0'))
            if 56 <= mode <= 62:
                keep(f'rail-menu-{mode}')
                if mode in (57, 62):
                    keep(f"rail-board-{mode}-{row['railLine']}")
            if stage == 30 and mode == 1:
                rail, job = int(row['railLine']), int(row['taskCar'])
                keep(f'rail-city-{rail}', 25)
                if job == 12:
                    keep(f'rail-driver-{rail}', 43)
                    if row['pattern'] == '20' and int(row['tells']) > 0:
                        keep(f'rail-order-{rail}', 24)
                    if row['conduct'] == '1':
                        keep(f'rail-fury-{rail}')
                if float(row['jumpRail']) > .141 and float(row['jumpRail']) < .209:
                    keep(f'rail-jump-{rail}')
                if float(row['blink']) > .2:
                    keep(f'rail-hit-{rail}')
                if row['horizontal'] != '0' and float(row['remaining']) < .7:
                    keep(f'rail-warn-{rail}')
                if row['luggage'] == '1':
                    keep(f'rail-bag-{rail}', 23)
                if row['flown'] == '1':
                    keep(f'rail-drop-{rail}')
                if row['freed'] == '1':
                    keep(f'rail-open-{rail}', 6)
                keep(f'rail-task-{job}', 36)
            if mode == 50:
                keep(f"form-page-{row['cursor']}")
            if stage == 29:
                old, room = int(row['oldSea']), int(row['oldRoom'])
                if mode == 51:
                    keep(f'past-mirror-{old}')
                if mode == 52 and row['cursor'] == '8':
                    keep(f'past-map-{old}')
                if mode == 55:
                    keep(f'past-ending-{old}')
                if mode == 1:
                    if room == -1 and row['banks'] == '1':
                        keep(f'past-arrive-{old}', 6)
                    if room == -1 and row['zone'] == '-1':
                        keep(f'past-bridge-{old}', 12)
                    if room == 1 and row['gate'] == '1':
                        keep(f'past-puzzle-{old}', 4)
                    if room == 1 and (int(row['lockPart']) > 0 or int(row['heat']) or int(row['paired'])):
                        keep(f'past-combine-{old}', 6)
                    if room == 6 and int(row['tells']):
                        keep(f'past-trap-{old}')
                    if room == 8 and int(row['lockStep']) == 2:
                        keep(f'past-gift-{old}')
                    if room == 9 and row['wall'] == '1':
                        keep(f'past-seal-{old}', 25)
                    if room == 9 and phase == 2:
                        keep(f'past-fury-{old}', 22)
                    if room == -1 and row['zone'] == '9':
                        keep(f'past-bridge-end-{old}', 10)
            if aspect and mode == 1 and stage != 29:
                prefix = 'dress' if trying else 'incarnate'
                keep(f'{prefix}-{aspect}', 26)
                if int(row['strokes']) > 0:
                    keep(f'{prefix}-attack-{aspect}', 6)
                if int(row['heat']) > 0 or int(row['paired']):
                    keep(f'raised-{aspect}')
            if stage == 28:
                room = int(row['workshop'])
                built, brass = int(row['rooms']), int(row['tuned'])
                deck_walk = deck_walk + 1 if mode == 46 and brass == 255 and prev == 46 else 0
                if deck_walk == 72:
                    keep('deck-walk')
                if mode == 46:
                    keep(f'deck-{room}')
                    if built == 255:
                        keep('deck-full')
                if mode == 47:
                    keep(f'workshop-{room}')
                    if brass & (1 << (room-1)):
                        keep(f'refit-{room}')
                if mode == 49 and brass == 255:
                    keep('deck-manifest')
            trigger = int(row.get('assist', '0'))
            if trigger > last_trigger and mode == 1 and row.get('mate', '0') != '0':
                keep(f"helper-{row['mate']}", 9)
            last_trigger = trigger
            if mode == 12:
                keep(f"arsenal-{row['cursor']}")
            if stage < 27 and not early and mode == prev == 1 and weapon >= 0:
                if last_weapon >= 0 and last_weapon != weapon and 'glass' in cues:
                    keep(f'swap-{weapon}', 8)
                    handoff = i
                if 'peal' in cues and 0 < i - handoff < 90:
                    keep(f'combo-{weapon}', 4)
            last_weapon = weapon
            if int(row.get('post', -1)) >= 0:
                keep(f"blocked-{row['high']}", 2)
            if float(row.get('clock', 0)) > 1.29:
                keep(f'warning-{stage}', 4)
            if int(row.get('notice', 0)) > 0:
                keep(f"signal-{stage}-{row['notice']}", 1)
            if mode == 38:
                early = True
                keep('school')
            if early:
                if 'start' in cues and mode == 1:
                    lesson += 1
                    keep(f'drill-{lesson}', 68)
                if 'parry' in cues:
                    keep(f'parried-{lesson}', 9)
                if mode == 40:
                    keep(f'result-{lesson}')
                if mode == 0:
                    early = False
            if mode == 5 and i <= 4:
                keep(f'book-{i}')
            if mode != 1 and mode != prev:
                keep(f'menu{mode}')
            if mode == 22:
                keep(f'letter-{stage}')
            if mode == 1 and not early:
                keep(f'landing-{stage}', 35)
            if stage == 27 and mode == 1:
                night = int(row['watch'])
                keep(f"watch-{night}-{row['round']}", 62)
                if int(row['chain']) > 0:
                    keep('watch-chain', 12)
                if int(row['shade']) and int(row['duty']) == 0:
                    keep('watch-twins', 10)
                if int(row['embers']) > 1:
                    keep('watch-meteor', 42)
                if int(row['arena']) and phase > 0:
                    keep(f'watch-whale-{phase}', 80)
            if stage == 26:
                room = int(row['vault'])
                keep(f'delve-{room}', 35)
                if int(row['hook']):
                    keep(f'cross-{room}', 40)
                if int(row['arena']) and phase > 0:
                    keep(f'viceroy-{room}-{phase}', 47)
                    if int(row['tells']):
                        keep(f'vault-danger-{room}', 16)
                if 34 <= mode <= 37:
                    keep(f'menu{mode}-{room}')
            if stage == 25 and mode == 1:
                route, leg = int(row['course']), int(row['leg'])
                keep(f'sail-{route}-{leg}', 108)
                if int(row['task']) >= 12:
                    keep(f'boss-boat-{route}', 304)
                for cue in ('parry', 'fan', 'peal', 'wave', 'heal', 'drag'):
                    if cue in cues:
                        keep(f'sea-{cue}-{route}', 6)
            if int(row['arena']):
                keep(f'boss-{stage}-{phase}', 52)
                if 'parry' in cues:
                    keep(f'parry-{stage}', 2)
            # On the first pier the camera follows the player onto the newly
            # opened path. Inside a trial the same cues refer to arena puzzles.
            if stage == 9 and mode == 1 and site < 0:
                for cue in ('ebb', 'flood'):
                    if cue in cues:
                        keep('pier-' + cue)
                        keep('path-' + cue, 106 if cue == 'ebb' else 148)
            if 9 <= stage < 25 and site >= 0:
                keep(f'site-{stage}-{site}', 115)
                for cue in ('fan', 'ebb', 'glass', 'pawl', 'flood', 'peal', 'lance', 'reeve', 'drag'):
                    if cue in cues:
                        keep(f'{cue}-{stage}', 5)
            if mode == 1 and prev in (9, 20) and 'glass' in cues:
                keep('light-island' if prev == 9 else 'light-city', -1)
                keep('arrival-island' if prev == 9 else 'arrival-city', 7)
            prev = mode
    if prev is None:
        raise ValueError('Empty input trace.')
    shots['conclusion'] = i
    return {key: frame for key, frame in shots.items() if 0 <= frame <= i}


def write(trace):
    shots = frames(trace)
    stem = trace.with_suffix('')
    shape = {'title', 'landing-0', 'letter-9', 'cross-1', 'menu35', 'viceroy-4-2',
             'menu19', 'sail-0-1', 'menu31', 'boss-boat-3', 'boss-22-2',
             'light-island', 'light-city', 'menu38', 'drill-0', 'book-1', 'book-2',
             'result-5', 'drill-6', 'result-6', 'arsenal-3', 'arsenal-4', 'swap-0', 'combo-1', 'menu41', 'menu42', 'menu43', 'menu44', 'menu45', 'watch-2-0',
             'watch-chain', 'watch-meteor', 'watch-whale-3', 'conclusion', 'workshop-1', 'refit-6',
             'deck-full', 'deck-manifest', 'menu48', 'helper-3', 'helper-7', 'form-page-8', 'incarnate-attack-6', 'dress-attack-2', 'raised-5'}
    shape.update({'rail-task-6','rail-warn-2','rail-jump-1','rail-menu-57','rail-menu-58','rail-menu-61',
                  'rail-fury-6','rail-driver-3','rail-open-5','rail-menu-62','rail-hit-0'})
    shape.update({'intro-2','intro-4','intro-10','intro-13','intro-16'})
    shape.update({'past-puzzle-4','past-mirror-8','past-map-1','past-map-3','past-ending-8','past-combine-6','past-seal-5','past-trap-8','past-arrive-3','past-gift-2'})
    shape.update({'progress-0-3','progress-0-5','progress-1-0','progress-1-6','progress-2-0','progress-2-3'})
    shape.update({'review-fall','review-study','review-mark','review-live','review-parry','review-result','review-retry'})
    shape.update({'tableau-1-0','tableau-2-0','tableau-3-1','tableau-4-1','tableau-5-1','tableau-6-1','tableau-7-0','tableau-8-0','reply-1','reply-2','reply-6'})
    essential = ('progress-', 'tableau-', 'reply-', 'review-', 'rail-', 'intro-', 'past-', 'incarnate-', 'form-page-', 'dress-', 'raised-', 'deck-', 'workshop-', 'refit-', 'helper-', 'arsenal-', 'swap-', 'combo-', 'watch-', 'blocked-', 'warning-', 'menu', 'landing-', 'letter-', 'delve-', 'cross-', 'vault-danger-', 'viceroy-',
                 'boss-', 'light-', 'parry-', 'arrival-', 'book-', 'drill-', 'result-', 'parried-')
    extras = {'signal-0-1', 'signal-1-2', 'signal-13-1', 'signal-22-2', 'title', 'conclusion', 'sail-0-0', 'sail-0-1', 'sail-0-3', 'sail-1-2', 'sail-1-3',
              'sail-3-4', 'sail-4-2', 'sail-4-3', 'sail-6-1', 'sail-7-2', 'sail-8-1', 'sail-10-1',
              'sail-11-4', 'sail-13-1', 'sea-parry-1', 'sea-fan-3', 'sea-peal-6', 'sea-drag-2',
              'peal-22', 'glass-23', 'peal-23', 'ebb-14', 'lance-10', 'fan-16', 'flood-10'}
    quick = {key for key in shots if key.startswith(essential) or key in extras}
    path = stem.parent / (stem.name + '.json')
    with path.open('x', encoding='utf-8') as out:
        json.dump(shots, out, indent=2)
    for name, selected in [('quick', quick), ('full', set(shots)), ('shape', shape)]:
        values = sorted({shots[k] for k in selected if k in shots})
        if not values or len(values) > 2400:
            raise ValueError('Invalid capture count')
        file = stem.parent / f'{stem.name}-{name}.txt'
        with file.open('x', encoding='ascii', newline='\n') as out:
            out.writelines(f'{v}\n' for v in values)
        print(f'{file.name} {len(values)} frames')


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('trace', type=Path)
    write(p.parse_args().trace)
