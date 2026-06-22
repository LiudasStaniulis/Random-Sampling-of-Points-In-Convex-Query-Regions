import argparse
import json
import shutil
import zlib
from pathlib import Path
import numpy as np
from datagen.io_formats import write_points, write_queries
from datagen.points import generate_points
from datagen.queries import generate_query_set

DEFAULT_CONFIG = "configs/datasets.json"

def _rng(master_seed, name):
    return np.random.default_rng([master_seed, zlib.crc32(name.encode())])

def _load_config(path):
    with open(path) as f:
        return json.load(f)

def _datasets(cfg):
    for kind, raw in cfg["distributions"].items():
        per_size = raw.get("per_size", {})
        base = {k: v for k, v in raw.items() if k != "per_size"}
        for n in cfg["sizes"]:
            params = {**base, **per_size.get(str(n), {})}
            yield kind, n, f"{kind}_{n}", params

def cmd_points(cfg):
    domain, seed = cfg["domain"], cfg["seed"]
    out_dir = Path(cfg.get("out_dir", "data"))
    for kind, n, name, params in _datasets(cfg):
        pts = generate_points(kind, _rng(seed, name), n, domain, params)
        d = out_dir / kind
        d.mkdir(parents=True, exist_ok=True)
        path = d / f"{name}.txt"
        write_points(path, pts)
        print(f"points  {name:22s} n={len(pts):>10,}  -> {path}")

def cmd_queries(cfg):
    qcfg = cfg.get("queries")
    if not qcfg:
        return
    domain, seed = cfg["domain"], cfg["seed"]
    out_dir = Path(qcfg.get("out_dir", "queries"))
    r_min = int(round(qcfg["radius"][0] * domain))
    r_max = int(round(qcfg["radius"][1] * domain))
    placements = qcfg.get("placements", ["random"])
    counts = qcfg.get("counts", [100])
    for shape_name, n_vertices in qcfg["shapes"].items():
        d = out_dir / shape_name
        d.mkdir(parents=True, exist_ok=True)
        for placement in placements:
            for q in counts:
                name = f"{shape_name}_{placement}_{q}"
                shapes = generate_query_set(_rng(seed, f"queries_{name}"), q, n_vertices, domain, placement, r_min, r_max)
                path = d / f"{name}.txt"
                write_queries(path, shapes, n_vertices)
                print(f"queries {name:28s} Q={len(shapes):>5} N={n_vertices}  -> {path}")

def cmd_clean(cfg):
    targets = [Path(cfg.get("out_dir", "data"))]
    if cfg.get("queries"):
        targets.append(Path(cfg["queries"].get("out_dir", "queries")))
    for target in targets:
        if target.exists():
            shutil.rmtree(target)
            print(f"removed {target}/")
        else:
            print(f"(nothing at {target}/)")

def main(argv=None):
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("command", choices=["all", "points", "queries", "figures", "clean"])
    p.add_argument("--config", default=DEFAULT_CONFIG)
    args = p.parse_args(argv)
    cfg = _load_config(args.config)
    if args.command == "clean":
        cmd_clean(cfg)
        return
    if args.command in ("points", "all"):
        cmd_points(cfg)
    if args.command in ("queries", "all"):
        cmd_queries(cfg)

if __name__ == "__main__":
    main()
