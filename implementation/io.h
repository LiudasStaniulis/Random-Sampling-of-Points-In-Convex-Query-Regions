#pragma once
#include <bits/stdc++.h>
#include "core/point.h"
#include "shapes/circle.h"
#include "shapes/ngon.h"
using namespace std;

struct QuerySet{
    int n_vertices = 0;
    vector<Circle> circles;
    vector<Ngon> ngons;
    size_t size() const{
        return n_vertices == 0 ? circles.size() : ngons.size();
    }
};

inline vector<Point> load_points(const string& path){
    ifstream in(path);
    size_t n = 0;
    in >> n;
    vector<Point> pts(n);
    for (size_t i = 0; i < n; i++){
        long x = 0, y = 0;
        in >> x >> y;
        pts[i] ={coord_t(x), coord_t(y)};
    }
    return pts;
}

inline QuerySet load_queries(const string& path){
    ifstream in(path);
    size_t q = 0;
    int n = 0;
    in >> q >> n;
    QuerySet qs;
    qs.n_vertices = n;
    if (n == 0){
        qs.circles.resize(q);
        for (size_t i = 0; i < q; i++){
            long x = 0, y = 0, r = 0;
            in >> x >> y >> r;
            qs.circles[i] ={coord_t(x), coord_t(y), coord_t(r)};
        }
    } else{
        qs.ngons.resize(q);
        for (size_t i = 0; i < q; i++){
            qs.ngons[i].verts.resize(n);
            for (int k = 0; k < n; ++k){
                long x = 0, y = 0;
                in >> x >> y;
                qs.ngons[i].verts[k] ={coord_t(x), coord_t(y)};
            }
        }
    }
    return qs;
}
