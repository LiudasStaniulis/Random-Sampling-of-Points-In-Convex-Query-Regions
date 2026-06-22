
#include <bits/stdc++.h>
#include "io.h"
#include "data_structures/naive.h"
#include "data_structures/kdtree.h"
#include "data_structures/quadtree.h"
#include "data_structures/kdtree_buffered.h"
#include "data_structures/kdtree_log.h"
using namespace std;
namespace fs = filesystem;
namespace col{
    int dataset = 22, queryset = 26, structure = 11, verts = 7, npts = 10, nq = 10, build = 12, qms = 12, us = 11, inside = 12, mem = 13;
}

struct Timer{
    chrono::steady_clock::time_point t0;
    void start(){
        t0 = chrono::steady_clock::now();
    }
    double ms() const{
        return chrono::duration<double, milli>(chrono::steady_clock::now() - t0).count();
    }
};

template <class DS>
void run_all(const string& dataset, const vector<Point>& pts, const vector<pair<string, QuerySet>>& qsets, int reps, ostream& out){
    DS ds;
    Timer t;
    t.start();
    ds.build(pts);
    double build_ms = t.ms();
    size_t mem = ds.memory_bytes();
    vector<index_t> ids;
    for (const auto& [qname, qs] : qsets){
        for (int rep = 0; rep < reps; rep ++){
            size_t total_inside = 0;
            t.start();
            if (qs.n_vertices == 0){
                for (const auto& c : qs.circles){
                    ds.query(c, ids); total_inside += ids.size();
                }
            }
            else{
                for (const auto& g : qs.ngons){
                    ds.query(g, ids); total_inside += ids.size();
                }
            }
            double query_ms = t.ms();
            size_t nq = qs.size();
            double per_us = nq ? query_ms * 1000.0 / double(nq) : 0.0;
            out << left << setw(col::dataset) << dataset << setw(col::queryset) << qname << setw(col::structure) << DS::name() << right << fixed << setprecision(3) << setw(col::verts) << qs.n_vertices << setw(col::npts) << pts.size() << setw(col::nq) << nq << setw(col::build) << build_ms << setw(col::qms) << query_ms << setw(col::us) << per_us << setw(col::inside) << total_inside << setw(col::mem) << mem << '\n';
        }
    }
    cout << "  " << DS::name() << ": build " << build_ms << " ms, " << reps << " rep(s) over " << qsets.size() << " query set(s)\n";
}

int main(int argc, char** argv){
    if (argc < 4){
        cerr << "usage: " << argv[0] << " <points.txt> <results.txt> <query.txt> [more.txt ...]\n";
        return 1;
    }
    string pts_path = argv[1], out_path = argv[2];
    try{
        auto pts = load_points(pts_path);
        vector<pair<string, QuerySet>> qsets;
        for (int i = 3; i < argc; i++){
            qsets.emplace_back(fs::path(argv[i]).stem().string(), load_queries(argv[i]));
        }
        bool need_header = !fs::exists(out_path);
        ofstream out(out_path, ios::app);
        if (need_header){
            out << left << setw(col::dataset) << "dataset" << setw(col::queryset) << "queryset" << setw(col::structure) << "structure" << right << setw(col::verts) << "verts" << setw(col::npts) << "n_points" << setw(col::nq) << "n_queries" << setw(col::build) << "build_ms" << setw(col::qms) << "query_ms" << setw(col::us) << "us_per_q" << setw(col::inside) << "inside" << setw(col::mem) << "mem_bytes" << '\n';
        }
        set<string> sel;
        if (const char* s = getenv("STRUCTS")){
            stringstream ss(s);
            string tok;
            while (getline(ss, tok, ',')) if (!tok.empty()) sel.insert(tok);
        }
        auto want = [&](const char* n){ return sel.empty() || sel.count(n); };
        int reps = 1;
        if (const char* r = getenv("REPS")){
            reps = max(1, atoi(r));
        }
        string dname = fs::path(pts_path).stem().string();
        cout << dname << " (" << pts.size() << " points) x " << qsets.size() << " query set(s)" << (reps > 1 ? string(" x ") + to_string(reps) + " reps" : "") << "\n";
        if (want("naive")){
            run_all<Naive>(dname, pts, qsets, reps, out);
        }
        if (want("kdtree")){
            run_all<KdTree>(dname, pts, qsets, reps, out);
        }
        if (want("quadtree")){
            run_all<QuadTree>(dname, pts, qsets, reps, out);
        }
        if (want("kd_buffered")){
            run_all<KdTreeBuffered>(dname, pts, qsets, reps, out);
        }
        if (want("kd_log")){
            run_all<KdTreeLog>(dname, pts, qsets, reps, out);
        }
    } catch (const exception& e){
        cerr << "error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
