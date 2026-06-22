#include "io.h"
#include "data_structures/naive.h"
#include "data_structures/kdtree.h"
#include "data_structures/quadtree.h"
using namespace std;
namespace fs = filesystem;

int main(int argc, char** argv){
    auto pts = load_points(argv[1]);
    Naive nv;
    nv.build(pts);
    KdTree kd;
    kd.build(pts);
    QuadTree qt;
    qt.build(pts);
    cout << "points: " << pts.size() << " (" << fs::path(argv[1]).filename().string() << ")\n";
    size_t files = 0, queries = 0, mismatches = 0, total_inside = 0;
    vector<index_t> a, b, c;
    auto check = [&](const auto& shape, const string& tag, size_t i){
        nv.query(shape, a);
        kd.query(shape, b);
        qt.query(shape, c);
        sort(a.begin(), a.end());
        sort(b.begin(), b.end());
        sort(c.begin(), c.end());
        queries ++;
        total_inside += a.size();
        if(a != b){
            mismatches ++;
            cerr << "  MISMATCH kdtree   " << tag << " #" << i << " (naive " << a.size() << " vs kd " << b.size() << ")\n";
        }
        if(a != c){
            mismatches ++;
            cerr << "  MISMATCH quadtree " << tag << " #" << i << " (naive " << a.size() << " vs quad " << c.size() << ")\n";
        }
    };
    for (int f = 2; f < argc; ++f){
        QuerySet qs = load_queries(argv[f]);
        string tag = fs::path(argv[f]).filename().string();
        if (qs.n_vertices == 0){
            for(size_t i = 0; i < qs.circles.size(); i++){
                check(qs.circles[i], tag, i);
            }
        }
        else{
            for(size_t i = 0; i < qs.ngons.size(); i++){
                check(qs.ngons[i], tag, i);
            }
        }
        files ++;
    }
    cout << "checked " << queries << " queries across " << files << " files; total points reported = " << total_inside << "\n";
    if (mismatches == 0){
        cout << "ALL MATCH: kd-tree & quad-tree == naive\n";
    }
    else{
        cout << mismatches << " MISMATCH(ES)\n";
    }
    return mismatches == 0 ? 0 : 1;
}
