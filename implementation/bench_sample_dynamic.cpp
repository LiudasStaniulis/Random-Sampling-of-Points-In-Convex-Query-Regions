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
    int dataset = 22, queryset = 26, structure = 13, npts = 10, nq = 11, mode = 9, kcol = 8, qus = 13, avg = 13;
}

static void emit(ostream& out, const string& d, const string& q, const char* s, size_t npts, size_t nq, const char* mode, size_t k, double us, double avg){
    out << left << setw(col::dataset) << d << setw(col::queryset) << q << setw(col::structure) << s << right << fixed << setprecision(3) << setw(col::npts) << npts << setw(col::nq) << nq << "  " << left << setw(col::mode - 2) << mode << right << setw(col::kcol) << k << setw(col::qus) << us << setw(col::avg) << avg << '\n';
}

template <class DS> void prepare(DS&, const BBox&){}
inline void prepare(QuadTree& q, const BBox& world){q.build(vector<Point>{}, world);}

template <class DS>
static void run_all(const string& dname, const vector<Point>& pts, const BBox& world, const vector<pair<string, QuerySet>>& qsets, ostream& out, mt19937_64& rng, int reps){
    DS ds;
    prepare(ds, world);
    for (const Point& p : pts) ds.insert(p);
    vector<index_t> ids;
    Timer t;
    for (const auto& [qname, qs] : qsets){
        const size_t nq = qs.size();
        for (int r = 0; r < reps; ++r){
            size_t total = 0;
            t.start();
            if (qs.n_vertices == 0){
                for (const auto& c : qs.circles){
                    ds.query(c, ids);
                    total += ids.size();
                }
            }
            else{
                for (const auto& g : qs.ngons){
                    ds.query(g, ids);
                    total += ids.size();
                }
            }
            double ms = t.ms();
            emit(out, dname, qname, DS::name(), pts.size(), nq, "full", 0, nq ? ms * 1000.0 / nq : 0.0, nq ? double(total) / nq : 0.0);
        }

        for (size_t K :{size_t(10), size_t(100), size_t(1000)}){
            for (int r = 0; r < reps; ++r){
                size_t total = 0;
                t.start();
                if (qs.n_vertices == 0){
                    for (const auto& c : qs.circles){
                        ds.query_k(c, K, ids, rng);
                        total += ids.size();
                    }
                }
                else{
                    for (const auto& g : qs.ngons){
                        ds.query_k(g, K, ids, rng);
                        total += ids.size();
                    }
                }
                double ms = t.ms();
                emit(out, dname, qname, DS::name(), pts.size(), nq, "ksample", K, nq ? ms * 1000.0 / nq : 0.0, nq ? double(total) / nq : 0.0);
            }
        }
    }
    cout << "  " << DS::name() << ": " << reps << " rep(s) over " << qsets.size() << " query set(s)\n";
}

int main(int argc, char** argv){
    if (argc < 4){
        cerr << "usage: " << argv[0] << " <points.txt> <summary.txt> <query.txt> [more.txt ...]\n";
        return 1;
    }
    string pts_path = argv[1], out_path = argv[2];
    try{
        auto pts = load_points(pts_path);
        BBox world = QuadTree::bbox_of(pts);
        vector<pair<string, QuerySet>> qsets;
        for (int i = 3; i < argc; i++){
            qsets.emplace_back(fs::path(argv[i]).stem().string(), load_queries(argv[i]));
        }
        bool need_header = !fs::exists(out_path);
        ofstream out(out_path, ios::app);
        if (need_header){
            out << left << setw(col::dataset) << "dataset" << setw(col::queryset) << "queryset" << setw(col::structure) << "structure" << right << setw(col::npts) << "n_points" << setw(col::nq) << "n_queries" << "  " << left << setw(col::mode - 2) << "mode" << right << setw(col::kcol) << "k" << setw(col::qus) << "us_per_q" << setw(col::avg) << "avg_out" << '\n';
        }
        int reps = 1;
        if (const char* r = getenv("REPS")){
            reps = max(1, atoi(r));
        }
        string dname = fs::path(pts_path).stem().string();
        cout << dname << " (" << pts.size() << " points, insert-built) x " << qsets.size() << " query set(s) x " << reps << " reps\n";
        mt19937_64 rng(12345);
        run_all<Naive>(dname, pts, world, qsets, out, rng, reps);
        run_all<QuadTree>(dname, pts, world, qsets, out, rng, reps);
        run_all<KdTreeBuffered>(dname, pts, world, qsets, out, rng, reps);
        run_all<KdTreeLog>(dname, pts, world, qsets, out, rng, reps);
    } catch (const exception& e){
        cerr << "error: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
