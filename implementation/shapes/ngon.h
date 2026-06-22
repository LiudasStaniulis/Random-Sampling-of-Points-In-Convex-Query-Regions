#pragma once
#include "../core/bbox.h"

struct Ngon {
    vector<Point> verts;
    BBox bbox() const {
        coord_t xmn = numeric_limits<coord_t>::max(), ymn = xmn;
        coord_t xmx = numeric_limits<coord_t>::min(), ymx = xmx;
        for (const Point& v : verts) {
            xmn = min(xmn, v.x); ymn = min(ymn, v.y);
            xmx = max(xmx, v.x); ymx = max(ymx, v.y);
        }
        return {xmn, ymn, xmx, ymx};
    }

    bool contains(Point p) const {
        bool inside = false;
        size_t n = verts.size();
        for (size_t i = 0, j = n - 1; i < n; j = i++) {
            coord_t xi = verts[i].x, yi = verts[i].y;
            coord_t xj = verts[j].x, yj = verts[j].y;
            if ((yi > p.y) != (yj > p.y)) {
                int64_t dy = int64_t(yj) - yi;              
                int64_t lhs = int64_t(p.x - xi) * dy;       
                int64_t rhs = int64_t(xj - xi) * (p.y - yi);
                if (dy > 0 ? lhs < rhs : lhs > rhs){
                    inside = !inside;
                }
            }
        }
        return inside;
    }

    Relation relate(const BBox& box) const {
        Point c[4] = {{box.xmin, box.ymin}, {box.xmax, box.ymin}, {box.xmax, box.ymax}, {box.xmin, box.ymax}};
        int inside = 0;
        for (const Point& p : c){
            inside += contains(p) ? 1 : 0;
        }
        if (inside == 4){
            return Relation::Contains;
        }
        if (disjoint_from(box)){
            return Relation::Disjoint;
        }
        return Relation::Intersects;
    }

    bool disjoint_from(const BBox& box) const {
        if (!bbox().intersects(box)){
            return true;
        }
        Point corners[4] = {{box.xmin, box.ymin}, {box.xmax, box.ymin}, {box.xmax, box.ymax}, {box.xmin, box.ymax}};
        size_t m = verts.size();
        for (size_t i = 0; i < m; ++i) {
            Point a = verts[i], b = verts[(i + 1) % m];
            int64_t nx = int64_t(b.y) - a.y;
            int64_t ny = -(int64_t(b.x) - a.x);
            int64_t pmn = numeric_limits<int64_t>::max(), pmx = numeric_limits<int64_t>::min();
            for (const Point& v : verts) {
                int64_t d = nx * v.x + ny * v.y;
                pmn = min(pmn, d); pmx = max(pmx, d);
            }
            int64_t bmn = numeric_limits<int64_t>::max(), bmx = numeric_limits<int64_t>::min();
            for (const Point& p : corners) {
                int64_t d = nx * p.x + ny * p.y;
                bmn = min(bmn, d); bmx = max(bmx, d);
            }
            if (bmx < pmn || bmn > pmx){
                return true;
            }
        }
        return false;
    }
};