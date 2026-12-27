"""Extract both assembled local ZIPs into a new directory and compare every byte.

A distribution audit must precede a local play session. The optional chapter
launchers and their data live beside the two products, never inside them.
"""
import argparse
from hashlib import sha256
from pathlib import Path, PurePosixPath
import re
import shutil
import stat
import zipfile

from PackageWindows import game_file, sha


def check_archive(package, destination, stem, version, launcher, guide):
    name = f'{stem}-{version}-Win64.zip'
    source = package / stem
    with zipfile.ZipFile(package / name) as archive:
        expected = {}
        checked = set()
        sizes = 0
        for entry in archive.infolist():
            value = entry.filename
            parts = PurePosixPath(value).parts
            if (not parts or parts[0] != stem or len(parts) < 2 or '\\' in value or
                    any(p in ('', '.', '..') or ':' in p for p in value.split('/')) or
                    value.casefold() in checked or entry.is_dir() or stat.S_ISLNK(entry.external_attr >> 16)):
                raise ValueError(f'Unexpected member {value!r}')
            checked.add(value.casefold())
            original = game_file(package / value, source)
            if entry.file_size != original.stat().st_size:
                raise ValueError(f'Size differs for {value}')
            expected[value] = sha(original)
            sizes += entry.file_size
        files = {p.relative_to(package).as_posix() for p in source.rglob('*') if p.is_file()}
        if set(expected) != files:
            raise ValueError(f'Product and ZIP differ: {set(expected) ^ files}')
        archive.extractall(destination)
    manifest = sha256()
    for value, digest in sorted(expected.items()):
        unpacked = game_file(destination / value, destination / stem)
        if digest != sha(unpacked):
            raise ValueError(f'Bad extracted content in {value}')
        manifest.update((digest + '  ' + value + '\n').encode())
    with (destination / stem / launcher).open('rb') as binary:
        if binary.read(2) != b'MZ':
            raise ValueError('Not a Windows binary')
    manual = (destination / stem / guide).read_text(encoding='utf-8-sig')
    if '存档' not in manual or 'v1.0.0' not in manual:
        raise ValueError('Missing current instructions')
    if version == 'v1.0.0':
        for leaf, keywords in ((guide, ('正式版', '归航簿', '第十七声钟')),
                               ('存档迁移.txt', ('bell-01.sav', 'eight-seas.sav', 'voyage.sav', '.prev', '.part')),
                               ('更新日志.txt', ('v1.0.0', '夜车', '走马灯'))):
            text = (destination / stem / leaf).read_text(encoding='utf-8-sig')
            if not all(key in text for key in keywords) or '开发候选' in text or '仅供本地' in text:
                raise ValueError(f'Stale release notes in {leaf}')
    print(f'PASS {name} entries={len(expected)} bytes={sizes} fileListSHA256={manifest.hexdigest()}')


def verify(package, destination, version):
    if package == destination or destination.is_relative_to(package):
        raise ValueError('Use a separate new folder for testing.')
    lines = (package / 'SHA256SUMS.txt').read_text(encoding='ascii').splitlines()
    names = {}
    for line in lines:
        match = re.fullmatch(r'([0-9a-fA-F]{64})  ([a-zA-Z0-9.-]+\.zip)', line)
        if not match:
            raise ValueError('Malformed checksum list')
        digest, name = match.groups()
        names[name] = digest.lower()
    products = [('AshTide-UE59', 'RPG.exe', '开始游戏.txt'), ('AshTide', 'AshTide.exe', 'Play.txt')]
    if len(lines) != len(products) or set(names) != {f'{p[0]}-{version}-Win64.zip' for p in products}:
        raise ValueError('Expected exactly two Windows packages')
    for name, expected in names.items():
        if sha(package / name) != expected:
            raise ValueError(f'Bad ZIP checksum for {name}')
    destination.mkdir(parents=True, exist_ok=False)
    needed = sum(file.stat().st_size for stem, _, _ in products
                 for file in (package / stem).rglob('*') if file.is_file())
    if shutil.disk_usage(destination).free < needed:
        raise ValueError('Insufficient space')
    for stem, launcher, guide in products:
        check_archive(package, destination, stem, version, launcher, guide)
    print('PASS independent extraction and file checks')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('package', type=Path)
    parser.add_argument('destination', type=Path)
    parser.add_argument('--version', default='v1.0.0')
    args = parser.parse_args()
    verify(args.package.resolve(), args.destination.resolve(), args.version)
