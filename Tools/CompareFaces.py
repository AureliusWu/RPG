"""Pair all eight borrowed forms with the ordinary skill on the same fight."""
import argparse
import csv
import statistics
from pathlib import Path

NAMES = ["归潮", "沉锚", "灯羽", "负春", "双生", "铸脊", "千面", "天坠", "吞灯"]
KEY = "district weapon decision_ms offset ring".split()


def observations(path):
    with path.open(encoding="utf-8-sig", newline="") as source:
        for row in csv.DictReader(source):
            face = int(row.get("aspect", 0))
            if not 0 <= face < len(NAMES) or row["clear"] not in ("0", "1") or float(row["seconds"]) <= 0:
                raise ValueError(row)
            yield face, tuple(int(row[k]) for k in KEY), row


def summarise(folder):
    fights = [{} for _ in NAMES]
    for i, source in enumerate(["balance.csv", "aspects.csv"]):
        for face, key, data in observations(folder / source):
            if bool(i) != bool(face) or key in fights[face]:
                raise ValueError((face, key))
            fights[face][key] = data
    controls = fights[0]
    if len(controls) != 980 or any(rows.keys() != controls.keys() for rows in fights):
        raise ValueError("Incomplete matched set")
    with (folder / "forms.csv").open("w", encoding="utf-8-sig", newline="") as output:
        writer = csv.writer(output)
        writer.writerow(["借相", "海区", "场数", "胜场", "归潮胜场", "同胜", "仅借相胜", "仅归潮胜", "同胜耗时变化中位数%", "同胜受击变化中位数", "决策无间隔不鸣钟胜场"])
        for face, rows in enumerate(fights):
            for area in [-1] + sorted({k[0] for k in controls}):
                selected = [k for k in rows if area == -1 or k[0] == area]
                clear = {k for k in selected if int(rows[k]["clear"])}
                old = {k for k in selected if int(controls[k]["clear"])}
                both = clear & old
                times = [100*(float(rows[k]["seconds"])/float(controls[k]["seconds"])-1) for k in both]
                hits = [int(rows[k]["hits"])-int(controls[k]["hits"]) for k in both]
                data = [NAMES[face], area, len(selected), len(clear), len(old), len(both), len(clear - old),
                        len(old - clear), round(statistics.median(times), 2), statistics.median(hits),
                        len([k for k in clear if k[2] == k[4] == 0])]
                writer.writerow(data)
                if area == -1:
                    print(*data)


if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("folder", type=Path)
    summarise(cli.parse_args().folder)
