import numpy as np

def regular_ngon(center, radius, n, rotation=0.0):
    angles = rotation + 2.0 * np.pi * np.arange(n) / n
    verts = np.column_stack([center[0] + radius * np.cos(angles), center[1] + radius * np.sin(angles)])
    return np.rint(verts).astype(np.int64)


def _grid_centres(q, domain):
    g = int(np.ceil(np.sqrt(q)))
    spacing = domain / g
    coords = (np.arange(g) + 0.5) * spacing
    gx, gy = np.meshgrid(coords, coords)
    centres = np.column_stack([gx.ravel(), gy.ravel()])[:q]
    radius = int(round(0.7 * spacing))
    return np.rint(centres).astype(np.int64), max(radius, 1)

def generate_query_set(rng, q, n_vertices, domain, placement="random", r_min=1, r_max=1):
    if placement == "sequential":
        centres, radius = _grid_centres(q, domain)
        radii = np.full(len(centres), radius, dtype=np.int64)
        rotations = np.zeros(len(centres))
    elif placement == "random":
        centres = rng.integers(0, domain, size=(q, 2))
        radii = rng.integers(r_min, r_max + 1, size=q)
        rotations = rng.uniform(0, 2 * np.pi, size=q)
    q = len(centres)
    if n_vertices == 0:
        return [(int(centres[i, 0]), int(centres[i, 1]), int(radii[i]))
                for i in range(q)]
    return [regular_ngon(centres[i], radii[i], n_vertices, rotations[i])
            for i in range(q)]
