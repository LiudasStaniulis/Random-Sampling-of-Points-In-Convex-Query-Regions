# Downloads the GeoNames `allCountries` dump (~13.4M points) and maps it into
# our integer coordinate domain at data/real/geonames_all.txt.
import shutil
import urllib.request
import zipfile
from pathlib import Path
import numpy as np
from datagen.io_formats import write_points

URL  = "https://download.geonames.org/export/dump/allCountries.zip"
NAME = "geonames_all"
DOMAIN = 100000
OUT_DIR = Path("data/real")

_UA = {"User-Agent": "Mozilla/5.0"}

def _resolve_input(url, cache_dir):
    cache_dir.mkdir(parents=True, exist_ok=True)
    dest = cache_dir / Path(url).name
    if not dest.exists():
        print(f"downloading {url}")
        req = urllib.request.Request(url, headers=_UA)
        with urllib.request.urlopen(req) as r, open(dest, "wb") as f:
            shutil.copyfileobj(r, f)
    with zipfile.ZipFile(dest) as z:
        member = next(n for n in z.namelist() if n.endswith(".txt"))
        z.extract(member, cache_dir)
        return cache_dir / member

def _read_geonames(path):
    lons, lats = [], []
    with open(path, encoding="utf-8") as f:
        for line in f:
            c = line.split("\t")
            lats.append(float(c[4]))
            lons.append(float(c[5]))
    return np.array(lons), np.array(lats)

def quantize(lon, lat, domain):
    x0, x1 = lon.min(), lon.max()
    y0, y1 = lat.min(), lat.max()
    s = (domain - 1) / max(x1 - x0, y1 - y0)
    pts = np.column_stack([np.rint((lon - x0) * s), np.rint((lat - y0) * s)]).astype(np.int64)
    np.clip(pts, 0, domain - 1, out=pts)
    return pts

def main():
    cache = OUT_DIR / "_raw"
    src = _resolve_input(URL, cache)
    lon, lat = _read_geonames(src)
    print(f"read {len(lon):,} points from {src.name}")
    pts = quantize(lon, lat, DOMAIN)
    out = OUT_DIR / f"{NAME}.txt"
    out.parent.mkdir(parents=True, exist_ok=True)
    write_points(out, pts)
    print(f"wrote {len(pts):,} points -> {out}")


if __name__ == "__main__":
    main()
