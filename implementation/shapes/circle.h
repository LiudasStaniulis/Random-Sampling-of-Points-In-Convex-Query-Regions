#pragma once
#include "../core/bbox.h"
struct Circle {
    coord_t cx = 0, cy = 0, r = 0;
    BBox bbox() const {
        return {coord_t(cx - r), coord_t(cy - r), coord_t(cx + r), coord_t(cy + r)};
    }
    bool contains(Point p) const {
        int64_t dx = int64_t(p.x) - cx, dy = int64_t(p.y) - cy;
        return dx * dx + dy * dy <= int64_t(r) * r;
    }
    Relation relate(const BBox& b) const {
        int64_t r2 = int64_t(r) * r;
        int64_t nx = min(max(cx, b.xmin), b.xmax);
        int64_t ny = min(max(cy, b.ymin), b.ymax);
        int64_t ndx = cx - nx, ndy = cy - ny;
        if (ndx * ndx + ndy * ndy > r2){
            return Relation::Disjoint;
        }
        int64_t fx = max(abs(int64_t(cx) - b.xmin), abs(int64_t(cx) - b.xmax));
        int64_t fy = max(abs(int64_t(cy) - b.ymin), abs(int64_t(cy) - b.ymax));
        if (fx * fx + fy * fy <= r2) return Relation::Contains;
        return Relation::Intersects;
    }
};