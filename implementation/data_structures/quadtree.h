#pragma once
#include "../core/bbox.h"
#include "../sampling.h"
struct QuadTree{
    static constexpr size_t LEAF_CAP = 16;
    struct Node{
        BBox box;
        int child[4] ={-1, -1, -1, -1};
        int count = 0;
        bool leaf = true;
        vector<index_t> bucket;
        Node() = default;
        explicit Node(const BBox& b) : box(b){}
    };
    struct SampleGroup{
        bool subtree;
        int node;
        index_t id;
        size_t len;
    };
    vector<Point> coords;
    vector<Node> nodes;
    static const char* name(){
        return "quadtree";
    }
    void build(const vector<Point>& pts, const BBox& world){
        coords.clear();
        nodes.clear();
        nodes.push_back(Node{world});
        coords.reserve(pts.size());
        for (const Point& p : pts){
            insert(p);
        }
    }
    void build(const vector<Point>& pts){
        build(pts, bbox_of(pts));
    }
    index_t insert(Point p){
        if (nodes.empty()){
            nodes.push_back(Node{p_box(p)});
        }
        index_t id = index_t(coords.size());
        coords.push_back(p);
        insert_pi(0, id);
        return id;
    }
    template <class Shape>
    void query(const Shape& shape, vector<index_t>& out) const{
        out.clear();
        if (!nodes.empty()){
            query_rec(shape, out, 0);
        }
    }
    size_t size() const{
        return coords.size();
    }
    size_t memory_bytes() const{
        size_t b = coords.capacity() * sizeof(Point) + nodes.capacity() * sizeof(Node) + sizeof(*this);
        for (const Node& n : nodes){
            b += n.bucket.capacity() * sizeof(index_t);
        }
        return b;
    }
    static BBox bbox_of(const vector<Point>& pts){
        if (pts.empty()){
            return{0, 0, 0, 0};
        }
        BBox b{pts[0].x, pts[0].y, pts[0].x, pts[0].y};
        for (const Point& p : pts){
            b.xmin = min(b.xmin, p.x); b.ymin = min(b.ymin, p.y);
            b.xmax = max(b.xmax, p.x); b.ymax = max(b.ymax, p.y);
        }
        return b;
    }
    static BBox p_box(Point p){
        return{p.x, p.y, p.x, p.y};
    }
    static bool can_split(const BBox& b){
        return b.xmax > b.xmin && b.ymax > b.ymin;
    }
    static int quadrant(coord_t midx, coord_t midy, Point p){
        return (p.y > midy ? 2 : 0) + (p.x > midx ? 1 : 0);
    }
    void insert_pi(int idx, index_t pi){
        nodes[idx].count++;
        while (!nodes[idx].leaf){
            const BBox& b = nodes[idx].box;
            coord_t midx = b.xmin + (b.xmax - b.xmin) / 2;
            coord_t midy = b.ymin + (b.ymax - b.ymin) / 2;
            idx = nodes[idx].child[quadrant(midx, midy, coords[pi])];
            nodes[idx].count++;
        }
        nodes[idx].bucket.push_back(pi);
        if (nodes[idx].bucket.size() > LEAF_CAP && can_split(nodes[idx].box)){
            subdivide(idx);
        }
    }
    void subdivide(int idx){
        BBox box = nodes[idx].box;
        coord_t midx = box.xmin + (box.xmax - box.xmin) / 2;
        coord_t midy = box.ymin + (box.ymax - box.ymin) / 2;
        BBox cb[4] ={
            {box.xmin, box.ymin, midx, midy},
            {coord_t(midx + 1), box.ymin, box.xmax, midy},
            {box.xmin, coord_t(midy + 1), midx, box.ymax},
            {coord_t(midx + 1), coord_t(midy + 1), box.xmax, box.ymax},
        };
        vector<index_t> bucket = move(nodes[idx].bucket);
        int base = int(nodes.size());
        for (int q = 0; q < 4; ++q){
            nodes.push_back(Node{cb[q]});
        }
        nodes[idx].leaf = false;
        for (int q = 0; q < 4; ++q){
            nodes[idx].child[q] = base + q;
        }
        for (index_t pi : bucket){
            nodes[base + quadrant(midx, midy, coords[pi])].bucket.push_back(pi);
        }
        for (int q = 0; q < 4; ++q){
            nodes[base + q].count = int(nodes[base + q].bucket.size());
        }
        for (int q = 0; q < 4; ++q){
            if (nodes[base + q].bucket.size() > LEAF_CAP && can_split(nodes[base + q].box)){
                subdivide(base + q);
            }
        }
    }
    template <class Shape>
    void query_rec(const Shape& shape, vector<index_t>& out, int idx) const{
        const Node& nd = nodes[idx];
        Relation rel = shape.relate(nd.box);
        if (rel == Relation::Disjoint){
            return;
        }
        if (rel == Relation::Contains){
            collect(idx, out);
            return;
        }
        if (nd.leaf){
            for (index_t pi : nd.bucket){
                if (shape.contains(coords[pi])){
                    out.push_back(pi);
                }
            }
        } 
        else{
            for (int q = 0; q < 4; ++q){
                query_rec(shape, out, nd.child[q]);
            }
        }
    }
    void collect(int idx, vector<index_t>& out) const{
        const Node& nd = nodes[idx];
        if (nd.leaf){
            for (index_t pi : nd.bucket){
                out.push_back(pi);
            }
        }
        else{
            for (int q = 0; q < 4; ++q){
                collect(nd.child[q], out);
            }
        }
    }
    template <class Shape>
    void query_k(const Shape& shape, size_t K, vector<index_t>& out, mt19937_64& rng) const{
        out.clear();
        if (nodes.empty()){
            return;
        }
        vector<SampleGroup> groups;
        collect_k(shape, groups, 0);
        vector<size_t> pref(groups.size() + 1, 0);
        for (size_t i = 0; i < groups.size(); i++){
            pref[i + 1] = pref[i] + groups[i].len;
        }
        choose_k(pref.back(), K, rng, [&](size_t g){
            size_t gi = group_of(pref, g);
            const SampleGroup& grp = groups[gi];
            out.push_back(grp.subtree ? nth(grp.node, g - pref[gi]) : grp.id);
        });
    }
    template <class Shape>
    void collect_k(const Shape& shape, vector<SampleGroup>& groups, int idx) const{
        const Node& nd = nodes[idx];
        Relation rel = shape.relate(nd.box);
        if (rel == Relation::Disjoint){
            return;
        }
        if (rel == Relation::Contains){
            groups.push_back({true, idx, 0, size_t(nd.count)});
            return;
        }
        if (nd.leaf){
            for (index_t pi : nd.bucket){
                if (shape.contains(coords[pi])){
                    groups.push_back({false, -1, pi, 1});
                }
            }
        }
        else{
            for (int q = 0; q < 4; ++q){
                collect_k(shape, groups, nd.child[q]);
            }
        }
    }
    index_t nth(int idx, size_t j) const{
        while (!nodes[idx].leaf){
            for (int q = 0; q < 4; ++q){
                int c = nodes[idx].child[q];
                size_t cc = size_t(nodes[c].count);
                if (j < cc){
                    idx = c;
                    break;
                }
                j -= cc;
            }
        }
        return nodes[idx].bucket[j];
    }
};