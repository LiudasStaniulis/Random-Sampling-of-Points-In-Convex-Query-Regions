#pragma once
#include "kd_core.h"
#include "../sampling.h"

struct KdTreeBuffered{
    size_t MIN_BUFFER = 1024;
    KdCore core;
    vector<KdCore::Item> buffer;
    index_t next_id = 0;
    size_t rebuilds = 0;
    static const char* name(){
        return "kd_buffered";
    }
    void build(const vector<Point> &pts){
        vector<KdCore::Item> items(pts.size());
        for (size_t i = 0; i < pts.size(); i ++){
            items[i] ={pts[i], index_t(i)};
        }
        next_id = index_t(pts.size());
        buffer.clear();
        rebuilds = 0;
        core.build(move(items));
    }
    index_t insert(Point p){
        index_t id = next_id++;
        buffer.push_back({p, id});
        if (buffer.size() >= MIN_BUFFER && buffer.size() > sqrt(core.size() + buffer.size())){
            rebuild();
        }
        return id;
    }
    template <class Shape>
    void query(const Shape& shape, vector<index_t>& out) const{
        out.clear();
        core.query_append(shape, out);
        for (const KdCore::Item& it : buffer){
            if (shape.contains(it.p)){
                out.push_back(it.id);
            }
        }
    }
    size_t memory_bytes() const{
        return core.memory_bytes() + buffer.capacity() * sizeof(KdCore::Item) + sizeof(*this);
    }
    void rebuild(){
        vector<KdCore::Item> all = move(core.items);
        all.insert(all.end(), buffer.begin(), buffer.end());
        buffer.clear();
        core.build(move(all));
        rebuilds ++;
    }
    template <class Shape>
    void query_k(const Shape& shape, size_t K, vector<index_t>& out, mt19937_64& rng) const{
        out.clear();
        vector<pair<size_t, size_t>> ranges;
        core.collect_ranges(shape, ranges);
        vector<index_t> singles;
        for (const KdCore::Item& it : buffer){
            if (shape.contains(it.p)){
                singles.push_back(it.id);
            }
        }
        vector<size_t> pref(ranges.size() + singles.size() + 1, 0);
        for (size_t i = 0; i < ranges.size(); i++){
            pref[i + 1] = pref[i] + ranges[i].second;
        }
        const size_t R = ranges.size();
        for (size_t i = 0; i < singles.size(); i++){
            pref[R + i + 1] = pref[R + i] + 1;
        }
        choose_k(pref.back(), K, rng, [&](size_t g){
            size_t gi = group_of(pref, g);
            if (gi < R){
                out.push_back(core.items[ranges[gi].first + (g - pref[gi])].id);
            }
            else{
                out.push_back(singles[gi - R]);
            }
        });
    }
};
