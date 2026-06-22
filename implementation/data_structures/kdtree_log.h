#pragma once
#include "kd_core.h"
#include "../sampling.h"

struct KdTreeLog{
    vector<KdCore> levels;
    index_t next_id = 0;
    static const char* name(){
        return "kd_log";
    }
    void build(const vector<Point> &pts){
        levels.clear();
        size_t n = pts.size();
        next_id = index_t(n);
        vector<KdCore::Item> items(n);
        for (size_t i = 0; i < n; i ++){
            items[i] ={pts[i], index_t(i)};
        }
        size_t pos = 0;
        for (int k = 0; (size_t(1) << k) <= n; k ++){
            ensure_level(k);
            if (n & (size_t(1) << k)){
                size_t cnt = size_t(1) << k;
                levels[k].build(vector<KdCore::Item>(items.begin() + pos, items.begin() + pos + cnt));
                pos += cnt;
            }
        }
    }
    index_t insert(Point p){
        index_t id = next_id++;
        vector<KdCore::Item> carry{{p, id}};
        int k = 0;
        while (k < (int)levels.size() && !levels[k].empty()){
            vector<KdCore::Item> &it = levels[k].items;
            carry.insert(carry.end(), it.begin(), it.end());
            levels[k] = KdCore{};
            k ++;
        }
        ensure_level(k);
        levels[k].build(move(carry));
        return id;
    }
    template <class Shape>
    void query(const Shape& shape, vector<index_t>& out) const{
        out.clear();
        for (const KdCore& lv : levels){
            if (!lv.empty()){
                lv.query_append(shape, out);
            }
        }
    }
    size_t size() const{
        size_t s = 0;
        for (const KdCore& lv : levels){
            s += lv.size();
        }
        return s;
    }
    size_t memory_bytes() const{
        size_t b = levels.capacity() * sizeof(KdCore) + sizeof(*this);
        for (const KdCore& lv : levels){
            b += lv.memory_bytes();
        }
        return b;
    }
    void ensure_level(int k){
        if ((int)levels.size() <= k){
            levels.resize(k + 1);
        }
    }
    template <class Shape>
    void query_k(const Shape& shape, size_t K, vector<index_t>& out, mt19937_64& rng) const{
        out.clear();
        struct G{
            size_t level, lo, len;
        };
        vector<G> groups;
        for (size_t L = 0; L < levels.size(); ++L){
            if (levels[L].empty()){
                continue;
            }
            vector<pair<size_t, size_t>> ranges;
            levels[L].collect_ranges(shape, ranges);
            for (const auto& r : ranges){
                groups.push_back({L, r.first, r.second});
            }
        }
        vector<size_t> pref(groups.size() + 1, 0);
        for (size_t i = 0; i < groups.size(); i++){
            pref[i + 1] = pref[i] + groups[i].len;
        }
        choose_k(pref.back(), K, rng, [&](size_t g){
            size_t gi = group_of(pref, g);
            const G& grp = groups[gi];
            out.push_back(levels[grp.level].items[grp.lo + (g - pref[gi])].id);
        });
    }
};
