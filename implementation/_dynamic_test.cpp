#include "io.h"
#include "data_structures/naive.h"
#include "data_structures/quadtree.h"
#include "data_structures/kdtree_buffered.h"
#include "data_structures/kdtree_log.h"
using namespace std;
namespace fs = filesystem;

static size_t mism = 0;
template <class DS>
static void check_same(const string& tag, const Naive& nv, const DS& ds, const QuerySet& qs, const string& qname){
    vector<index_t> a, b;
    auto cmp = [&](const auto& s, size_t i){
        nv.query(s, a); ds.query(s, b);
        sort(a.begin(), a.end());
        sort(b.begin(), b.end());
        if (a != b){
            mism ++;
            cerr << "  MISMATCH " << tag << " " << qname << " #" << i << " (naive " << a.size() << " vs " << b.size() << ")\n";
        }
    };
    if (qs.n_vertices == 0){
        for(size_t i = 0; i < qs.circles.size(); i++){
            cmp(qs.circles[i], i);
        }
    }
    else{
        for(size_t i = 0; i < qs.ngons.size(); i++){
            cmp(qs.ngons[i], i);
        }
    }
}

template <class DS>
static DS by_insert(const vector<Point>& pts){
    DS d;
    for(const Point& p : pts){
        d.insert(p);
    }
    return d;
}

int main(int argc, char** argv){
    if (argc < 3){
        cerr << "usage: " << argv[0] << " <points.txt> <query.txt> [more.txt ...]\n";
        return 1;
    }
    auto pts = load_points(argv[1]);
    Naive nv;
    nv.build(pts);
    KdTreeBuffered kb_bulk;
    kb_bulk.build(pts);
    KdTreeLog kl_bulk;
    kl_bulk.build(pts);
    QuadTree qt_bulk;
    qt_bulk.build(pts);
    auto kb_ins = by_insert<KdTreeBuffered>(pts);
    auto kl_ins = by_insert<KdTreeLog>(pts);
    QuadTree qt_ins;
    qt_ins.build(vector<Point>{}, QuadTree::bbox_of(pts));
    for(const Point& p : pts){
        qt_ins.insert(p);
    }
    cout << "points: " << pts.size() << " (" << fs::path(argv[1]).filename().string() << ")\n";
    size_t files = 0, queries = 0;
    for (int f = 2; f < argc; ++f){
        QuerySet qs = load_queries(argv[f]);
        string qname = fs::path(argv[f]).stem().string();
        check_same("kd_buffered/build", nv, kb_bulk, qs, qname);
        check_same("kd_log/build", nv, kl_bulk, qs, qname);
        check_same("quadtree/build", nv, qt_bulk, qs, qname);
        check_same("kd_buffered/insert", nv, kb_ins,  qs, qname);
        check_same("kd_log/insert", nv, kl_ins,  qs, qname);
        check_same("quadtree/insert", nv, qt_ins,  qs, qname);
        files ++;
        queries += qs.size();
    }
    cout << "checked " << queries << " queries across " << files << " files\n";
    if (mism == 0){
        cout << "dynamic OK: kd_buffered, kd_log, quadtree match naive (bulk + insert)\n";
    }
    else{
        cout << mism << " MISMATCH(ES)\n";
    }
    return mism == 0 ? 0 : 1;
}