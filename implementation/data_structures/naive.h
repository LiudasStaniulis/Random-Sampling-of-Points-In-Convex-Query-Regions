#pragma once
#include "../core/point.h"

struct Naive{
    vector<Point> points;
    static const char* name(){
        return "naive";
    }
    void build(const vector<Point>& pts){
        points = pts;
    }
    index_t insert(Point p){
        points.push_back(p);
        return index_t(points.size() - 1);
    }
    template <class Shape>
    void query(const Shape& shape, vector<index_t>& out) const{
        out.clear();
        for (size_t i = 0; i < points.size(); i ++){
            if (shape.contains(points[i])){
                out.push_back(index_t(i));
            }
        }
    }
    template <class Shape>
    void query_k(const Shape& shape, size_t K, vector<index_t>& out, mt19937_64& rng) const{
        out.clear();
        if (K == 0){
            return;
        }
        size_t seen = 0;
        for (size_t i = 0; i < points.size(); i++){
            if (!shape.contains(points[i])){
                continue;
            }
            seen ++;
            if (out.size() < K){
                out.push_back(index_t(i));
            }
            else{
                size_t j = size_t(rng() % seen);
                if (j < K){
                    out[j] = index_t(i);
                }
            }
        }
    }
    size_t memory_bytes() const{
        return points.capacity() * sizeof(Point) + sizeof(*this);
    }
};