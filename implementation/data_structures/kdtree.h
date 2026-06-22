#pragma once
#include "../core/bbox.h"
#include "../sampling.h"

struct KdTree{
    struct Item{ Point p; index_t id; };
    vector<Item> items;
    vector<Item> staged;
    BBox bound{};
    static const char* name(){
        return "kdtree";
    }
    void build(const vector<Point>& pts){
        items.resize(pts.size());
        for (size_t i = 0; i < pts.size(); i++){
            items[i] ={pts[i], index_t(i)};
        }
        staged.clear();
        bound = bbox_of(items);
        build_rec(0, items.size(), 0);
    }
    index_t insert(Point p){
        index_t id = index_t(items.size() + staged.size());
        staged.push_back({p, id});
        return id;
    }
    template <class Shape>
    void query(const Shape& shape, vector<index_t>& out) const{
        out.clear();
        if (!items.empty()){
            query_rec(shape, out, 0, items.size(), 0, bound);
        }
        for (const Item& it : staged){
            if (shape.contains(it.p)){
                out.push_back(it.id);
            }
        }
    }
    size_t memory_bytes() const{
        return items.capacity() * sizeof(Item) + staged.capacity() * sizeof(Item) + sizeof(*this);
    }
    static BBox bbox_of(const vector<Item>& v){
        if (v.empty()){
            return{0, 0, 0, 0};
        }
        BBox b{v[0].p.x, v[0].p.y, v[0].p.x, v[0].p.y};
        for (const Item& it : v){
            b.xmin = min(b.xmin, it.p.x); b.ymin = min(b.ymin, it.p.y);
            b.xmax = max(b.xmax, it.p.x); b.ymax = max(b.ymax, it.p.y);
        }
        return b;
    }
    void build_rec(size_t lo, size_t hi, int axis){
        if (hi - lo <= 1) return;
        size_t mid = lo + (hi - lo) / 2;
        nth_element(items.begin() + lo, items.begin() + mid, items.begin() + hi, [&](const Item& a, const Item& b){return axis == 0 ? a.p.x < b.p.x : a.p.y < b.p.y;});
        build_rec(lo, mid, axis ^ 1);
        build_rec(mid + 1, hi, axis ^ 1);
    }
    template <class Shape>
    void query_rec(const Shape& shape, vector<index_t>& out, size_t lo, size_t hi, int axis, const BBox& region) const{
        if (lo >= hi){
            return;
        }
        Relation rel = shape.relate(region);
        if (rel == Relation::Disjoint){
            return;
        }
        if (rel == Relation::Contains){
            for (size_t i = lo; i < hi; i++){
                out.push_back(items[i].id);
            }
            return;
        }
        size_t mid = lo + (hi - lo) / 2;
        if (shape.contains(items[mid].p)){
            out.push_back(items[mid].id);
        }
        coord_t v = axis == 0 ? items[mid].p.x : items[mid].p.y;
        BBox lreg = region, rreg = region;
        if (axis == 0){
            lreg.xmax = v;
            rreg.xmin = v;
        }
        else{
            lreg.ymax = v;
            rreg.ymin = v;
        }
        query_rec(shape, out, lo, mid, axis ^ 1, lreg);
        query_rec(shape, out, mid + 1, hi, axis ^ 1, rreg);
    }
    template <class Shape>
    void query_k(const Shape& shape, size_t K, vector<index_t>& out, mt19937_64& rng) const{
        out.clear();
        vector<pair<size_t, size_t>> ranges;
        if (!items.empty()){
            collect_k(shape, ranges, 0, items.size(), 0, bound);
        }
        vector<size_t> pref(ranges.size() + 1, 0);
        for (size_t i = 0; i < ranges.size(); i ++){
            pref[i + 1] = pref[i] + ranges[i].second;
        }
        choose_k(pref.back(), K, rng, [&](size_t g){
            size_t gi = group_of(pref, g);
            out.push_back(items[ranges[gi].first + (g - pref[gi])].id);
        });
    }
    template <class Shape>
    void collect_k(const Shape& shape, vector<pair<size_t, size_t>>& ranges, size_t lo, size_t hi, int axis, const BBox& region) const{
        if (lo >= hi){
            return;
        }
        Relation rel = shape.relate(region);
        if (rel == Relation::Disjoint){
            return;
        }
        if (rel == Relation::Contains){
            ranges.push_back({lo, hi - lo});
            return;
        }
        size_t mid = lo + (hi - lo) / 2;
        if (shape.contains(items[mid].p)){
            ranges.push_back({mid, 1});
        }
        coord_t v = axis == 0 ? items[mid].p.x : items[mid].p.y;
        BBox lreg = region, rreg = region;
        if (axis == 0){
            lreg.xmax = v;
            rreg.xmin = v;
        }
        else{
            lreg.ymax = v;
            rreg.ymin = v;
        }
        collect_k(shape, ranges, lo, mid, axis ^ 1, lreg);
        collect_k(shape, ranges, mid + 1, hi, axis ^ 1, rreg);
    }
};
