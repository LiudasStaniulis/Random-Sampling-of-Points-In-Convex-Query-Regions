#include <bits/stdc++.h>
#include "io.h"
#include "data_structures/naive.h"
#include "data_structures/quadtree.h"
#include "data_structures/kdtree_buffered.h"
#include "data_structures/kdtree_log.h"
using namespace std;

namespace fs = filesystem;
struct Timer{
    chrono::steady_clock::time_point t0;
    void start(){ t0 = chrono::steady_clock::now(); }
    double ms() const{
        return chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
    }
};
namespace col{
    int dataset = 22, queryset = 26, structure = 13, npts = 10, bulk = 12, ins = 13, insus = 12, qus = 12, mem = 13;
}
template <class DS> void prepare(DS&, const BBox&){}
inline void prepare(QuadTree& q, const BBox& world){q.build(vector<Point>{}, world);}

static vector<size_t> checkpoints(size_t n, size_t k = 40){
    vector<size_t> cp;
    if(n == 0){
        return cp;
    }
    for(size_t i = 1; i <= k; i++){
        size_t v = size_t(llround(pow(double(n), double(i) / double(k))));
        v = max<size_t>(1, min(n, v));
        if(cp.empty() || v > cp.back()){
            cp.push_back(v);
        }
    }
    if(cp.back() != n){
        cp.push_back(n);
    }
    return cp;
}

template <class DS>
static void bench_one(const string& dname, const vector<Point>& pts, const BBox& world, const vector<pair<string, QuerySet>>& qsets, ostream& summary, ostream& profile){
    Timer t;
    double bulk_ms;
{DS tmp; t.start(); tmp.build(pts); bulk_ms = t.ms(); }
    DS ds;
    prepare(ds, world);
    vector<size_t> cp = checkpoints(pts.size());
    size_t ci = 0;
    t.start();
    for (size_t i = 0; i < pts.size(); i++){
        ds.insert(pts[i]);
        if (ci < cp.size() && i + 1 == cp[ci]){
            profile << dname << ' ' << DS::name() << ' ' << (i + 1) << ' ' << t.ms() << '\n';
            ++ci;
        }
    }
    double insert_ms = t.ms();
    double insert_us = pts.empty() ? 0.0 : insert_ms * 1000.0 / double(pts.size());
    size_t mem = ds.memory_bytes();
    vector<index_t> ids;
    if (qsets.empty()){
        summary << left << setw(col::dataset) << dname << setw(col::queryset) << "-" << setw(col::structure) << DS::name() << right << fixed << setprecision(3) << setw(col::npts) << pts.size() << setw(col::bulk) << bulk_ms << setw(col::ins) << insert_ms << setw(col::insus) << insert_us << setw(col::qus) << 0.0 << setw(col::mem) << mem << '\n';
    }
    for (const auto& [qname, qs] : qsets){
        double query_us = 0.0;
        if (qs.size()){
            t.start();
            if (qs.n_vertices == 0){
                for(const auto& c : qs.circles){
                    ds.query(c, ids);
                }
            }
            else{
                for(const auto& g : qs.ngons){
                    ds.query(g, ids);
                }
            }
            query_us = t.ms() * 1000.0 / double(qs.size());
        }
        summary << left << setw(col::dataset) << dname << setw(col::queryset) << qname << setw(col::structure) << DS::name() << right << fixed << setprecision(3) << setw(col::npts) << pts.size() << setw(col::bulk) << bulk_ms << setw(col::ins) << insert_ms << setw(col::insus) << insert_us << setw(col::qus) << query_us << setw(col::mem) << mem << '\n';
    }
    cout << "  " << setw(12) << left << DS::name() << " bulk " << bulk_ms << " ms, insert " << insert_ms << " ms (" << insert_us << " us/ins) over " << qsets.size() << " query set(s)\n";
}

int main(int argc, char** argv){
    if (argc < 4){
        cerr << "usage: " << argv[0] << " <points.txt> <summary.txt> <profile.txt> [query.txt ...]\n";
        return 1;
    }
    string pts_path = argv[1], sum_path = argv[2], prof_path = argv[3];
    try{
        auto pts = load_points(pts_path);
        BBox world = QuadTree::bbox_of(pts);
        vector<pair<string, QuerySet>> qsets;
        for (int i = 4; i < argc; i++){
            qsets.emplace_back(fs::path(argv[i]).stem().string(), load_queries(argv[i]));
        }
        bool sh = !fs::exists(sum_path);
        ofstream sumf(sum_path, ios::app);
        if (sh){
            sumf << left << setw(col::dataset) << "dataset" << setw(col::queryset) << "queryset" << setw(col::structure) << "structure" << right << setw(col::npts) << "n_points" << setw(col::bulk) << "bulk_ms" << setw(col::ins) << "insert_ms" << setw(col::insus) << "insert_us" << setw(col::qus) << "query_us" << setw(col::mem) << "mem_bytes" << '\n';
        }
        bool ph = !fs::exists(prof_path);
        ofstream proff(prof_path, ios::app);
        if(ph){
            proff << "dataset structure n_inserted cum_ms\n";
        }
        string dname = fs::path(pts_path).stem().string();
        cout << dname << " (" << pts.size() << " points) x " << qsets.size() << " query set(s)\n";
        bench_one<Naive>(dname, pts, world, qsets, sumf, proff);
        bench_one<QuadTree>(dname, pts, world, qsets, sumf, proff);
        bench_one<KdTreeBuffered>(dname, pts, world, qsets, sumf, proff);
        bench_one<KdTreeLog>(dname, pts, world, qsets, sumf, proff);
    } catch (const exception& e){
        cerr << "error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
