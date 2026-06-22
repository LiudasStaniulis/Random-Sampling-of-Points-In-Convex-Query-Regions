#pragma once
#include <bits/stdc++.h>
using namespace std;

template <class OnIndex>
inline void choose_k(size_t total, size_t K, mt19937_64& rng, OnIndex on_index){
    if (total == 0){
        return;
    }
    size_t target = min(K, total);
    unordered_map<size_t, size_t> m;
    auto get = [&](size_t k){
        auto it = m.find(k);
        return it == m.end() ? k : it->second;
    };
    for (size_t i = 0; i < target; i++){
        size_t j = i + size_t(rng() % (total - i));
        size_t vi = get(i), vj = get(j);
        m[j] = vi;
        on_index(vj);
    }
}
inline size_t group_of(const vector<size_t>& pref, size_t g){
    return size_t(upper_bound(pref.begin(), pref.end(), g) - pref.begin() - 1);
}
