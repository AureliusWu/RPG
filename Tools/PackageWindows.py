"""Assemble two standalone Windows downloads from a clean cook and preview.

Only game files are copied. Existing output directories and save data are
never updated. All files in each ZIP are read back and compared with source.
"""
import argparse
import hashlib
from pathlib import Path
import shutil
import zipfile

ROOT = Path(__file__).resolve().parents[1]


def digest(stream):
    result = hashlib.sha256()
    for block in iter(lambda: stream.read(1024 * 1024), b''):
        result.update(block)
    return result.hexdigest()


def sha(path):
    with path.open('rb') as stream:
        return digest(stream)


def game_file(path, root):
    parts = path.relative_to(root).parts
    if not path.is_file() or root not in path.resolve().parents:
        raise ValueError(f'Missing or external game file {path}')
    if any(s.lower() in ('saved', 'save', 'intermediate', 'deriveddatacache') for s in parts):
        raise ValueError(f'Unexpected local data {path}')
    if '.sav.' in path.name.lower() or path.suffix.lower() in ('.sav', '.pdb', '.log', '.tmp', '.bak', '.bad', '.replay', '.dat', '.dmp', '.prev', '.part'):
        raise ValueError(f'Unexpected local file {path}')
    return path


def gather(cooked, native):
    launchers = ['RPG.exe', 'RPG/Binaries/Win64/RPG-Win64-Shipping.exe', 'NOTICES.txt']
    for item in launchers:
        game_file(cooked / item, cooked)
    binary = ROOT / 'Binaries/Win64/RPG-Win64-Shipping.exe'
    if sha(cooked / launchers[1]) != sha(binary):
        raise ValueError('The archive differs from the current Shipping binary.')
    ufs = (cooked / 'Manifest_UFSFiles_Win64.txt').read_text(encoding='utf-8-sig')
    manifest = {line.split('\t', 1)[0].replace('\\', '/') for line in ufs.splitlines()}
    assets = sorted((ROOT / 'Content/Audio/samples').glob('*.wav'))
    expected = {'duel', 'coast', 'spire', 'harbor', 'swell', 'watch', 'shore', 'glass', 'ebb', 'flood', 'drag', 'pawl', 'peal', 'fan', 'lance', 'reeve'}
    if len(assets) != 48 or not expected.issubset({a.stem for a in assets}):
        raise ValueError('Missing PCM source samples.')
    pages = {'LastBell','Apprentice','Gatekeeper','Bellkeeper','EmptyHull','Homecoming','Watchlights','Lightkeeper'}
    if {p.stem for p in (ROOT / 'Content/Illustrations').glob('*.png')} != pages:
        raise ValueError('Expected the title and seven story plates.')
    assets.extend(ROOT / 'Content/Illustrations' / (name+'.png') for name in sorted(pages))
    needed = {'Engine/Content/Maps/Entry.umap', 'RPG/Content/Foundry/M_Tide.uasset'}
    preview = [game_file(native / 'AshTide.exe', native)]
    for source in assets:
        relative = source.relative_to(ROOT)
        needed.add('RPG/' + relative.as_posix())
        clone = game_file(native / relative, native)
        if sha(clone) != sha(source):
            raise ValueError(f'Stale preview asset {relative}')
        preview.append(clone)
    if not needed.issubset(manifest):
        raise ValueError(f'Cook did not stage {sorted(needed - manifest)}')
    shipping = [cooked / 'RPG.exe', cooked / 'NOTICES.txt']
    for folder in ('Engine', 'RPG'):
        for path in (cooked / folder).rglob('*'):
            if path.is_file():
                shipping.append(game_file(path, cooked))
    for suffix in ('.pak', '.utoc', '.ucas'):
        if not any(p.suffix.lower() == suffix for p in shipping):
            raise ValueError(f'Missing {suffix} in Unreal archive')
    return [(cooked, shipping, 'AshTide-UE59', '开始游戏.txt'), (native, preview, 'AshTide', 'Play.txt')]


def package(root, files, name, guide, destination, version, manual):
    folder = destination / name
    folder.mkdir()
    hashes = {}
    for source in sorted(files):
        target = folder / source.relative_to(root)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
        hashes[target.relative_to(destination).as_posix()] = sha(source)

    documents = {
        guide: manual,
        '存档迁移.txt': ROOT / 'Docs' / 'Migration.txt',
        '更新日志.txt': ROOT / 'Docs' / 'Changelog.txt',
    }
    for title, path in documents.items():
        copy = path.read_text(encoding='utf-8-sig')
        if version == 'v1.0.0' and ('v1.0.0' not in copy or '开发候选' in copy or '仅供本地' in copy):
            raise ValueError(f'Stale release instructions in {title}')
        (folder / title).write_text(copy, encoding='utf-8-sig', newline='\r\n')
        hashes[name + '/' + title] = sha(folder / title)

    path = destination / (name + '-' + version + '-Win64.zip')
    with zipfile.ZipFile(path, 'x', compression=zipfile.ZIP_DEFLATED, compresslevel=6) as archive:
        for item in sorted(hashes):
            archive.write(destination / item, arcname=item)
    with zipfile.ZipFile(path) as archive:
        if archive.namelist() != sorted(hashes):
            raise ValueError(f'File list mismatch in {path}')
        for item, expected in hashes.items():
            with archive.open(item) as source:
                if expected != digest(source):
                    raise ValueError(f'Content mismatch in {item}')
    print(f'{path.name}   {len(hashes)} files   {path.stat().st_size:,} bytes')
    return sha(path) + '  ' + path.name + '\n'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('destination', type=Path, help='New directory, e.g. ../deliveries/v1.0.0')
    parser.add_argument('--cooked', type=Path, default=ROOT / 'Dist/Windows')
    parser.add_argument('--preview', type=Path, default=ROOT / 'Preview')
    parser.add_argument('--manual', type=Path, default=ROOT / 'Docs/Play.txt')
    parser.add_argument('--version', default='v1.0.0')
    args = parser.parse_args()
    if not args.version or any(c not in '0123456789.-abcdefghijklmnopqrstuvwxyz' for c in args.version):
        parser.error('Use a version tag such as v1.0.0-rc1')
    packages = gather(args.cooked.resolve(), args.preview.resolve())
    destination = args.destination.resolve()
    destination.mkdir(parents=True, exist_ok=False)
    checks = ''.join(package(*item, destination, args.version, args.manual) for item in packages)
    (destination / 'SHA256SUMS.txt').write_text(checks, encoding='ascii', newline='\n')
    print(checks, end='')


if __name__ == '__main__':
    main()
