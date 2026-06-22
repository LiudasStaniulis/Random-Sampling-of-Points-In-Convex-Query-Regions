import numpy as np

def write_points(path, points):
    pts = np.asarray(points, dtype=np.int64)
    with open(path, "w", newline="\n") as f:
        f.write(f"{len(pts)}\n")
        np.savetxt(f, pts, fmt="%d")

def write_queries(path, shapes, n_vertices):
    with open(path, "w", newline="\n") as f:
        f.write(f"{len(shapes)} {n_vertices}\n")
        if n_vertices == 0:
            for cx, cy, r in shapes:
                f.write(f"{int(cx)} {int(cy)} {int(r)}\n")
        else:
            for verts in shapes:
                for x, y in verts:
                    f.write(f"{int(x)} {int(y)}\n")