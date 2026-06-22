#include "io.h"
#include "data_structures/naive.h"
#include "data_structures/quadtree.h"
#include "data_structures/kdtree.h"
#include "data_structures/kdtree_buffered.h"
#include "data_structures/kdtree_log.h"
using namespace std;
namespace fs = filesystem;

static size_t bad = 0;
template <class DS>
static void check(const string& tag, const DS& ds, const Naive& nv, const QuerySet& qs, const string& qname){
    mt19937_64 srng(99);
    vector<index_t> full;
    auto test = [&](const auto& s, size_t i){
        nv.query(s, full);
        unordered_set<index_t> fset(full.begin(), full.end());
        for (size_t K :{size_t(10), size_t(100), size_t(1000)}){
            vector<index_t> samp;
            ds.query_k(s, K, samp, srng);
            size_t expect = min(K, full.size());
            if (samp.size() != expect){
                bad ++;
                cerr << "  SIZE " << tag << " " << qname << " #" << i << " K=" << K << " got " << samp.size() << " expected " << expect << "\n";
            }
            unordered_set<index_t> sset(samp.begin(), samp.end());
            if (sset.size() != samp.size()){
                bad ++;
                cerr << "  DUP " << tag << " " << qname << " #" << i << " K=" << K << "\n";
            }
            for (index_t id : samp){
                if (!fset.count(id)){
                    bad ++;
                    cerr << "  NOT-IN-FULL " << tag << " " << qname << " #" << i << " K=" << K << "\n";
                    break;
                }
            }
        }
    };
    if (qs.n_vertices == 0){
        for(size_t i = 0; i < qs.circles.size(); i ++){
            test(qs.circles[i], i);
        }
    }
    else{
        for(size_t i = 0; i < qs.ngons.size(); i ++){
            test(qs.ngons[i], i);
        }
    }
}

int main(int argc, char** argv){
    if (argc < 3){
        cerr << "usage: " << argv[0] << " <points.txt> <query.txt> [more.txt ...]\n";
        return 1;
    }
    auto pts = load_points(argv[1]);
    Naive nv; nv.build(pts);
    KdTree kd; kd.build(pts);
    QuadTree qt; qt.build(pts);
    KdTreeBuffered kb; kb.build(pts);
    KdTreeLog kl; kl.build(pts);
    cout << "points: " << pts.size() << " (" << fs::path(argv[1]).filename().string() << ")\n";
    size_t files = 0, queries = 0;
    for (int f = 2; f < argc; ++f){
        QuerySet qs = load_queries(argv[f]);
        string qname = fs::path(argv[f]).stem().string();
        check("naive", nv, nv, qs, qname);
        check("kdtree", kd, nv, qs, qname);
        check("quadtree", qt, nv, qs, qname);
        check("kd_buffered", kb, nv, qs, qname);
        check("kd_log", kl, nv, qs, qname);
        files ++;
        queries += qs.size();
    }
    cout << "checked " << queries << " queries across " << files << " files\n";
    if (bad == 0){
        cout << "sampling OK: query_k is a distinct subset of full, size = min(K, |full|)\n";
    }
    else{
        cout << bad << " PROBLEM(S)\n";
    }
    return bad == 0 ? 0 : 1;
}