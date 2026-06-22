#pragma once
#include "../core/bbox.h"

struct KdCore{
    struct Item{
        Point p;
        index_t id;
    };
    vector<Item> items;
    BBox bound{};
    void build(vector<Item> in){
        items = move(in);
        bound = bbox_of(items);
        build_rec(0, items.size(), 0);
    }
    bool empty() const{
        return items.empty();
    }
    size_t size() const{
        return items.size(); 
    }
    size_t memory_bytes() const{
        return items.capacity() * sizeof(Item);
    }
    template <class Shape>
    void query_append(const Shape& shape, vector<index_t>& out) const{
        if (!items.empty()){
            rec(shape, out, 0, items.size(), 0, bound);
        }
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
    void rec(const Shape& shape, vector<index_t>& out, size_t lo, size_t hi, int axis, const BBox& region) const{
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
        rec(shape, out, lo, mid, axis ^ 1, lreg);
        rec(shape, out, mid + 1, hi, axis ^ 1, rreg);
    }
    template <class Shape>
    void collect_ranges(const Shape& shape, vector<pair<size_t, size_t>>& ranges) const{
        if (!items.empty()){
            rec_k(shape, ranges, 0, items.size(), 0, bound);
        }
    }
    template <class Shape>
    void rec_k(const Shape& shape, vector<pair<size_t, size_t>>& ranges, size_t lo, size_t hi, int axis, const BBox& region) const{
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
        rec_k(shape, ranges, lo, mid, axis ^ 1, lreg);
        rec_k(shape, ranges, mid + 1, hi, axis ^ 1, rreg);
    }
};