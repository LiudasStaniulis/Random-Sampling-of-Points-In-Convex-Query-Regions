# Random Sampling of Points in Convex Query Regions

Code for my BSc thesis at VU Amsterdam (June 2026).

The problem: given N points in the plane and a convex query region Q, return K points chosen uniformly at random from those inside Q. The default no-index implementation is a reservoir sample over a linear scan, which costs O(N) per query. With a spatial index it becomes output-sensitive: count the matches via a pruning traversal, then locate K samples. The cost is independent of how many points actually fall inside Q.

Three indexes are implemented (naive, kd-tree, point-region quadtree), plus two dynamic kd-tree variants (buffer-and-rebuild and Bentley-Saxe). They're benchmarked across eight synthetic point distributions and the real-world GeoNames dataset.

## Layout

- `implementation/` - C++ indexes, benchmark drivers, correctness tests
- `datagen/` - Python data and query generators
- `configs/datasets.json` - what to generate
- `Makefile` - entry point

## Setup

C++23 toolchain (`g++`) and Python 3.10+, on Linux or WSL.

```
make install
```

## Running it

```
make all                       # datasets + queries from the config
make bench-everything REPS=N   # full benchmark sweep
make test-everything           # correctness tests
```

`REPS` is the number of timing repetitions per configuration. Output goes to whitespace-aligned text tables (`results.txt`, `sample_results.txt`, etc.); `pandas.read_csv(path, sep=r"\s+")` reads them.

## Real-world data

```
make real
```

Downloads and ingests the GeoNames `allCountries` dump (~13.4M points) into the same integer grid as the synthetic data, writing `data/real/geonames_all.txt`. The raw zip caches under `data/real/_raw/`.
