#pragma once
#include "point.h"

struct BBox{
    coord_t xmin = 0, ymin = 0, xmax = 0, ymax = 0;
    bool contains(Point p) const{
        return p.x >= xmin && p.x <= xmax && p.y >= ymin && p.y <= ymax;
    }
    bool intersects(const BBox& o) const{
        return !(o.xmin > xmax || o.xmax < xmin || o.ymin > ymax || o.ymax < ymin);
    }
};

enum class Relation{
    Disjoint,
    Intersects,
    Contains
};