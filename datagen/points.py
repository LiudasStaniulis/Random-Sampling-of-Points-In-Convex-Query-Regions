import numpy as np

def _finalize(coords: np.ndarray, domain: int) -> np.ndarray:
    coords = np.rint(coords)
    np.clip(coords, 0, domain - 1, out=coords)
    return coords.astype(np.int64, copy=False)

def uniform(rng, n, domain, **_):
    return rng.integers(0, domain, size=(n, 2), dtype=np.int64)

def gaussian(rng, n, domain, sigma=None, **_):
    if sigma is None:
        sigma = 0.12 * domain
    pts = rng.normal(domain / 2.0, sigma, size=(n, 2))
    return _finalize(pts, domain)

def clusters(rng, n, domain, k=8, sigma=None, **_):
    if sigma is None:
        sigma = 0.025 * domain
    margin = int(min(0.1 * domain, 3 * sigma))
    centers = rng.integers(margin, domain - margin, size=(k, 2))
    assign = rng.integers(0, k, size=n)
    pts = centers[assign] + rng.normal(0.0, sigma, size=(n, 2))
    return _finalize(pts, domain)

def grid(rng, n, domain, jitter=0.0, **_):
    cols = int(np.ceil(np.sqrt(n)))
    rows = int(np.ceil(n / cols))
    gx, gy = np.meshgrid(np.linspace(0, domain - 1, cols), np.linspace(0, domain - 1, rows))
    pts = np.column_stack([gx.ravel(), gy.ravel()])[:n]
    if jitter:
        pts = pts + rng.normal(0.0, jitter, size=pts.shape)
    return _finalize(pts, domain)

def skewed(rng, n, domain, power=3.0, **_):
    u = rng.random(size=(n, 2))
    return _finalize((u ** power) * domain, domain)

def streaks(rng, n, domain, k=6, width=None, **_):
    if width is None:
        width = 0.004 * domain
    p0 = rng.integers(0, domain, size=(k, 2)).astype(float)
    p1 = rng.integers(0, domain, size=(k, 2)).astype(float)
    d = p1 - p0
    length = np.linalg.norm(d, axis=1, keepdims=True)
    length[length == 0] = 1.0
    dirn = d / length
    perp = np.column_stack([-dirn[:, 1], dirn[:, 0]])
    seg = rng.integers(0, k, size=n)
    t = rng.random(n)
    base = p0[seg] + t[:, None] * d[seg]
    return _finalize(base + rng.normal(0.0, width, n)[:, None] * perp[seg], domain)


def walk(rng, n, domain, step=None, walk_len=200, **_):
    if step is None:
        step = 0.01 * domain
    n_walks = int(np.ceil(n / walk_len))
    margin = int(0.1 * domain)
    starts = rng.integers(margin, domain - margin, size=(n_walks, 1, 2)).astype(float)
    incr = rng.normal(0.0, step, size=(n_walks, walk_len, 2))
    incr[:, 0, :] = 0.0
    paths = starts + np.cumsum(incr, axis=1)
    return _finalize(paths.reshape(-1, 2)[:n], domain)


def spiral(rng, n, domain, turns=3.0, noise=None, **_):
    if noise is None:
        noise = 0.01 * domain
    theta = np.linspace(0.0, turns * 2 * np.pi, n)
    r = (theta / theta[-1]) * (0.45 * domain)
    rot = rng.uniform(0, 2 * np.pi)
    center = domain / 2.0
    pts = np.column_stack([center + r * np.cos(theta + rot), center + r * np.sin(theta + rot)])
    return _finalize(pts + rng.normal(0.0, noise, size=(n, 2)), domain)

GENERATORS = {
    "uniform": uniform,
    "gaussian": gaussian,
    "clusters": clusters,
    "grid": grid,
    "skewed": skewed,
    "streaks": streaks,
    "walk": walk,
    "spiral": spiral,
}

def generate_points(kind, rng, n, domain, params=None):
    return GENERATORS[kind](rng, n=n, domain=domain, **(params or {}))
