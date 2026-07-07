#include "triangulation.h"
#include "dcel.h"
#include "sweepline.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <stack>
#include <vector>
#include <map>

using namespace std;

namespace {

double squared_distance(Point a, Point b) {
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    return dx * dx + dy * dy;
}

int turn_direction(Point a, Point b, Point c) {
    double area = cross_product(a, b, c);
    if (abs(area) <= EPSILON) return 0;
    return (area > 0) ? 1 : -1;
}

int rightmost_index(const vector<Point>& polygon) {
    int best = 0;
    for (int i = 1; i < static_cast<int>(polygon.size()); ++i) {
        if (polygon[i].x > polygon[best].x + EPSILON ||
            (abs(polygon[i].x - polygon[best].x) <= EPSILON && polygon[i].y > polygon[best].y)) {
            best = i;
        }
    }
    return best;
}

struct SL_Vertex {
    Point p;
    int poly_idx;
    int vertex_idx;
    int type;
    int prev_idx;
    int next_idx;
    int incident_edge_idx;
};

struct SL_Edge {
    int top_idx;
    int bottom_idx;
    int poly_idx;
    int edge_idx;
};

struct DSU {
    vector<int> parent;
    DSU(int n) {
        parent.resize(n);
        for(int i=0; i<n; i++) parent[i] = i;
    }
    int find(int i) {
        if (parent[i] == i) return i;
        return parent[i] = find(parent[i]);
    }
    bool unite(int i, int j) {
        int root_i = find(i);
        int root_j = find(j);
        if (root_i != root_j) {
            parent[root_i] = root_j;
            return true;
        }
        return false;
    }
};

vector<Point> merge_holes_fast(vector<Point>& outer, vector<vector<Point>>& holes, bool& ok) {
    if (holes.empty()) {
        ok = true;
        return outer;
    }

    if (!is_ccw(outer)) reverse(outer.begin(), outer.end());
    for (auto& h : holes) {
        if (is_ccw(h)) reverse(h.begin(), h.end());
    }

    int n_outer = outer.size();
    int total_vertices = n_outer;
    for (auto& h : holes) total_vertices += h.size();

    vector<SL_Vertex> sl_vertices;
    sl_vertices.reserve(total_vertices + 2);
    sl_vertices.resize(total_vertices);
    vector<SL_Edge> sl_edges;
    sl_edges.reserve(total_vertices + 1);
    sl_edges.resize(total_vertices);

    auto is_above = [](Point a, Point b) {
        if (abs(a.y - b.y) > EPSILON) return a.y > b.y;
        return a.x < b.x;
    };

    for(int i=0; i<n_outer; i++) {
        sl_vertices[i].p = outer[i];
        sl_vertices[i].poly_idx = 0;
        sl_vertices[i].vertex_idx = i;
        sl_vertices[i].prev_idx = (i - 1 + n_outer) % n_outer;
        sl_vertices[i].next_idx = (i + 1) % n_outer;
    }

    int offset = n_outer;
    for(int h=0; h<holes.size(); h++) {
        int n_hole = holes[h].size();
        for(int i=0; i<n_hole; i++) {
            int idx = offset + i;
            sl_vertices[idx].p = holes[h][i];
            sl_vertices[idx].poly_idx = h + 1;
            sl_vertices[idx].vertex_idx = i;
            sl_vertices[idx].prev_idx = offset + (i - 1 + n_hole) % n_hole;
            sl_vertices[idx].next_idx = offset + (i + 1) % n_hole;
        }
        offset += n_hole;
    }

    for (int i = 0; i < total_vertices; ++i) {
        int next = sl_vertices[i].next_idx;
        sl_vertices[i].incident_edge_idx = i;
        if (is_above(sl_vertices[i].p, sl_vertices[next].p)) {
            sl_edges[i].top_idx = i;
            sl_edges[i].bottom_idx = next;
        } else {
            sl_edges[i].top_idx = next;
            sl_edges[i].bottom_idx = i;
        }
        sl_edges[i].poly_idx = sl_vertices[i].poly_idx;
        sl_edges[i].edge_idx = sl_vertices[i].vertex_idx;
        
        int prev_idx = sl_vertices[i].prev_idx;
        int next_idx = sl_vertices[i].next_idx;
        Point prev = sl_vertices[prev_idx].p;
        Point current = sl_vertices[i].p;
        Point nxt = sl_vertices[next_idx].p;

        bool reflex = (turn_direction(prev, current, nxt) == -1);
        bool prev_above = is_above(prev, current);
        bool next_above = is_above(nxt, current);

        if (!prev_above && !next_above) sl_vertices[i].type = reflex ? 2 : 0;
        else if (prev_above && next_above) sl_vertices[i].type = reflex ? 3 : 1;
        else sl_vertices[i].type = prev_above ? 4 : 5;
    }

    double sweep_y = 0.0;
    auto edge_cmp = [&](int a_idx, int b_idx) {
        const SL_Edge& a = sl_edges[a_idx];
        const SL_Edge& b = sl_edges[b_idx];
        Point a_top = sl_vertices[a.top_idx].p;
        Point a_bot = sl_vertices[a.bottom_idx].p;
        Point b_top = sl_vertices[b.top_idx].p;
        Point b_bot = sl_vertices[b.bottom_idx].p;
        
        auto get_x = [&](Point top, Point bot) {
            if (abs(top.y - bot.y) <= EPSILON) return min(top.x, bot.x);
            return top.x + (sweep_y - top.y) * (bot.x - top.x) / (bot.y - top.y);
        };
        
        double xa = get_x(a_top, a_bot);
        double xb = get_x(b_top, b_bot);
        if (abs(xa - xb) > EPSILON) return xa < xb;
        
        double sa = (a_bot.x - a_top.x) / (a_bot.y - a_top.y);
        double sb = (b_bot.x - b_top.x) / (b_bot.y - b_top.y);
        if (abs(sa - sb) > EPSILON) return sa < sb;
        if (a.poly_idx != b.poly_idx) return a.poly_idx < b.poly_idx;
        return a.edge_idx < b.edge_idx;
    };

    set<int, decltype(edge_cmp)> active_edges(edge_cmp);
    vector<int> helper(total_vertices, -1);

    auto find_left_edge = [&](int v_idx) {
        Point p = sl_vertices[v_idx].p;
        sl_vertices.push_back({p, -1, -1, -1, -1, -1, -1});
        sl_vertices.push_back({{p.x, p.y - 1.0}, -1, -1, -1, -1, -1, -1});
        SL_Edge dummy_edge;
        dummy_edge.top_idx = sl_vertices.size() - 2;
        dummy_edge.bottom_idx = sl_vertices.size() - 1;
        dummy_edge.poly_idx = -1;
        dummy_edge.edge_idx = -1;
        int dummy_edge_idx = sl_edges.size();
        sl_edges.push_back(dummy_edge);
        
        auto it = active_edges.lower_bound(dummy_edge_idx);
        int res = -1;
        if (it != active_edges.begin()) {
            --it;
            res = *it;
        }
        sl_edges.pop_back();
        sl_vertices.pop_back();
        sl_vertices.pop_back();
        return res;
    };

    vector<int> event_queue(total_vertices);
    for(int i=0; i<total_vertices; i++) event_queue[i] = i;
    
    sort(event_queue.begin(), event_queue.end(), [&](int a, int b) {
        Point pa = sl_vertices[a].p;
        Point pb = sl_vertices[b].p;
        if (abs(pa.y - pb.y) > EPSILON) return pa.y > pb.y;
        return pa.x < pb.x;
    });

    DSU dsu(holes.size() + 1);
    vector<pair<int, int>> bridges;

    for (int i = 0; i < total_vertices; ++i) {
        int v_idx = event_queue[i];
        sweep_y = sl_vertices[v_idx].p.y - EPSILON;
        
        int type = sl_vertices[v_idx].type;
        int outgoing = sl_vertices[v_idx].incident_edge_idx;
        int incoming = sl_vertices[v_idx].prev_idx;
        
        if (type == 0 /*START*/) {
            active_edges.insert(outgoing);
            helper[outgoing] = v_idx;
        } else if (type == 1 /*END*/) {
            active_edges.erase(incoming);
        } else if (type == 2 /*SPLIT*/) {
            int left_edge = find_left_edge(v_idx);
            if (left_edge != -1) {
                int left_helper = helper[left_edge];
                if (left_helper != -1 && sl_vertices[v_idx].poly_idx != 0) {
                    if (dsu.unite(sl_vertices[v_idx].poly_idx, sl_vertices[left_helper].poly_idx)) {
                        bridges.push_back({v_idx, left_helper});
                    }
                }
                helper[left_edge] = v_idx;
            }
            active_edges.insert(outgoing);
            helper[outgoing] = v_idx;
        } else if (type == 3 /*MERGE*/) {
            active_edges.erase(incoming);
            int left_edge = find_left_edge(v_idx);
            if (left_edge != -1) {
                helper[left_edge] = v_idx;
            }
        } else if (type == 4 /*REGULAR_LEFT*/) {
            active_edges.erase(incoming);
            active_edges.insert(outgoing);
            helper[outgoing] = v_idx;
        } else if (type == 5 /*REGULAR_RIGHT*/) {
            int left_edge = find_left_edge(v_idx);
            if (left_edge != -1) {
                helper[left_edge] = v_idx;
            }
        }
    }

    struct ListNode {
        Point p;
        int next;
        int prev;
    };
    vector<ListNode> poly_list(total_vertices);
    for (int i=0; i<total_vertices; i++) {
        poly_list[i].p = sl_vertices[i].p;
        poly_list[i].next = sl_vertices[i].next_idx;
        poly_list[i].prev = sl_vertices[i].prev_idx;
    }

    map<int, vector<int>> bridges_by_v;
    for (auto& bridge : bridges) {
        bridges_by_v[bridge.second].push_back(bridge.first);
    }
    
    for (auto& pair : bridges_by_v) {
        int v = pair.first;
        vector<int>& us = pair.second;
        Point pv = poly_list[v].p;
        sort(us.begin(), us.end(), [&](int u1, int u2) {
            Point p1 = poly_list[u1].p;
            Point p2 = poly_list[u2].p;
            return atan2(p1.y - pv.y, p1.x - pv.x) < atan2(p2.y - pv.y, p2.x - pv.x);
        });
        
        for (int i = us.size() - 1; i >= 0; --i) {
            int u = us[i];
            int u_prev = poly_list[u].prev;
            int v_next = poly_list[v].next;
            
            int u_copy = poly_list.size();
            poly_list.push_back({poly_list[u].p, -1, -1});
            int v_copy = poly_list.size();
            poly_list.push_back({poly_list[v].p, -1, -1});
            
            poly_list[v].next = u;
            poly_list[u].prev = v;
            
            poly_list[u_prev].next = u_copy;
            poly_list[u_copy].prev = u_prev;
            
            poly_list[u_copy].next = v_copy;
            poly_list[v_copy].prev = u_copy;
            
            poly_list[v_copy].next = v_next;
            poly_list[v_next].prev = v_copy;
        }
    }

    vector<Point> merged_poly;
    int current = 0;
    do {
        merged_poly.push_back(poly_list[current].p);
        current = poly_list[current].next;
    } while (current != 0);

    if (merged_poly.size() == total_vertices + 2 * holes.size()) {
        ok = true;
    } else {
        ok = false;
    }
    return merged_poly;
}
vector<TriangleIndices> triangulate_ear_clip_fallback(vector<Point>& polygon) {
    if (!is_ccw(polygon)) reverse(polygon.begin(), polygon.end());

    int n = static_cast<int>(polygon.size());
    vector<int> prev_node(n), next_node(n);
    for (int i = 0; i < n; ++i) {
        prev_node[i] = (i - 1 + n) % n;
        next_node[i] = (i + 1) % n;
    }

    auto is_reflex = [&](int i) {
        int p = prev_node[i];
        int n_idx = next_node[i];
        return cross_product(polygon[p], polygon[i], polygon[n_idx]) < -EPSILON;
    };

    vector<int> reflex_vertices;
    vector<bool> reflex_flag(n, false);
    for (int i = 0; i < n; ++i) {
        if (is_reflex(i)) {
            reflex_flag[i] = true;
            reflex_vertices.push_back(i);
        }
    }

    auto check_ear = [&](int i) {
        if (reflex_flag[i]) return false;
        int p = prev_node[i];
        int n_idx = next_node[i];
        if (cross_product(polygon[p], polygon[i], polygon[n_idx]) <= EPSILON) return false;

        double min_x = min(polygon[p].x, min(polygon[i].x, polygon[n_idx].x));
        double max_x = max(polygon[p].x, max(polygon[i].x, polygon[n_idx].x));
        double min_y = min(polygon[p].y, min(polygon[i].y, polygon[n_idx].y));
        double max_y = max(polygon[p].y, max(polygon[i].y, polygon[n_idx].y));

        for (int r : reflex_vertices) {
            if (!reflex_flag[r]) continue;
            if (r == p || r == i || r == n_idx) continue;
            Point test = polygon[r];
            if (test.x < min_x || test.x > max_x || test.y < min_y || test.y > max_y) continue;
            if (point_in_triangle(test, polygon[p], polygon[i], polygon[n_idx])) return false;
        }
        return true;
    };

    vector<bool> is_ear_flag(n, false);
    for (int i = 0; i < n; ++i) {
        is_ear_flag[i] = check_ear(i);
    }

    vector<TriangleIndices> triangles;
    int remaining = n;
    int current = 0;

    while (remaining > 3) {
        bool ear_found = false;
        int start = current;
        do {
            if (is_ear_flag[current]) {
                ear_found = true;
                break;
            }
            current = next_node[current];
        } while (current != start);

        if (!ear_found) {
            int best_idx = current;
            double best_area = -numeric_limits<double>::infinity();
            int walk = current;
            do {
                int p = prev_node[walk];
                int n_idx = next_node[walk];
                double area = cross_product(polygon[p], polygon[walk], polygon[n_idx]);
                if (area > best_area) {
                    best_area = area;
                    best_idx = walk;
                }
                walk = next_node[walk];
            } while (walk != current);
            current = best_idx;
        }

        int p = prev_node[current];
        int n_idx = next_node[current];
        triangles.push_back(TriangleIndices{p, current, n_idx});

        next_node[p] = n_idx;
        prev_node[n_idx] = p;
        reflex_flag[current] = false; 
        is_ear_flag[current] = false;
        --remaining;

        bool p_ref_new = is_reflex(p);
        if (p_ref_new && !reflex_flag[p]) reflex_vertices.push_back(p);
        reflex_flag[p] = p_ref_new;

        bool n_ref_new = is_reflex(n_idx);
        if (n_ref_new && !reflex_flag[n_idx]) reflex_vertices.push_back(n_idx);
        reflex_flag[n_idx] = n_ref_new;

        is_ear_flag[p] = check_ear(p);
        is_ear_flag[n_idx] = check_ear(n_idx);

        current = n_idx;
    }

    if (remaining == 3) {
        triangles.push_back(TriangleIndices{prev_node[current], current, next_node[current]});
    }

    return triangles;
}

int face_edge_count(Face* face) {
    if (!face || !face->outer_component) return 0;

    int count = 0;
    HalfEdge* start = face->outer_component;
    HalfEdge* current = start;
    do {
        ++count;
        current = current->next;
    } while (current != start && count <= 1000000);

    return count;
}

vector<Vertex*> get_face_vertices(Face* face) {
    vector<Vertex*> vertices;
    if (!face || !face->outer_component) return vertices;

    HalfEdge* start = face->outer_component;
    HalfEdge* current = start;
    do {
        vertices.push_back(current->origin);
        current = current->next;
    } while (current != start);

    return vertices;
}



void triangulate_monotone_polygon(DCEL& dcel, Face* face) {
    vector<Vertex*> vertices = get_face_vertices(face);
    int n = static_cast<int>(vertices.size());
    if (n < 4) return;

    int top_idx = 0;
    int bottom_idx = 0;
    for (int i = 1; i < n; ++i) {
        if (vertices[i]->p.y > vertices[top_idx]->p.y + EPSILON ||
            (abs(vertices[i]->p.y - vertices[top_idx]->p.y) <= EPSILON &&
             vertices[i]->p.x < vertices[top_idx]->p.x)) {
            top_idx = i;
        }
        if (vertices[i]->p.y < vertices[bottom_idx]->p.y - EPSILON ||
            (abs(vertices[i]->p.y - vertices[bottom_idx]->p.y) <= EPSILON &&
             vertices[i]->p.x > vertices[bottom_idx]->p.x)) {
            bottom_idx = i;
        }
    }

    set<Vertex*> left_chain;
    for (int idx = top_idx; idx != bottom_idx; idx = (idx + 1) % n) {
        left_chain.insert(vertices[idx]);
    }
    left_chain.insert(vertices[bottom_idx]);

    vector<pair<Vertex*, bool>> sorted_vertices(n);
    for (int i = 0; i < n; ++i) {
        bool is_left_chain = (left_chain.find(vertices[i]) != left_chain.end());
        sorted_vertices[i] = make_pair(vertices[i], is_left_chain);
    }

    sort(sorted_vertices.begin(), sorted_vertices.end(),
        [](const pair<Vertex*, bool>& left, const pair<Vertex*, bool>& right) {
            if (abs(left.first->p.y - right.first->p.y) > EPSILON) {
                return left.first->p.y > right.first->p.y;
            }
            return left.first->p.x < right.first->p.x;
        });

    stack<pair<Vertex*, bool>> stack_vertices;
    stack_vertices.push(sorted_vertices[0]);
    stack_vertices.push(sorted_vertices[1]);

    for (int i = 2; i < n - 1; ++i) {
        pair<Vertex*, bool> current = sorted_vertices[i];
        pair<Vertex*, bool> top = stack_vertices.top();

        if (current.second != top.second) {
            pair<Vertex*, bool> last_popped = stack_vertices.top();
            while (!stack_vertices.empty()) {
                pair<Vertex*, bool> popped = stack_vertices.top();
                stack_vertices.pop();
                if (!stack_vertices.empty()) {
                    insert_diagonal(dcel, current.first, popped.first);
                }
            }
            stack_vertices.push(last_popped);
            stack_vertices.push(current);
        } else {
            pair<Vertex*, bool> last_popped = stack_vertices.top();
            stack_vertices.pop();

            while (!stack_vertices.empty()) {
                pair<Vertex*, bool> popped = stack_vertices.top();
                int turn = turn_direction(current.first->p, last_popped.first->p, popped.first->p);
                bool inside = current.second ? (turn == -1) : (turn == 1);

                if (!inside) break;

                insert_diagonal(dcel, current.first, popped.first);
                last_popped = popped;
                stack_vertices.pop();
            }

            stack_vertices.push(last_popped);
            stack_vertices.push(current);
        }
    }

    pair<Vertex*, bool> bottom = sorted_vertices[n - 1];
    stack_vertices.pop();
    while (stack_vertices.size() > 1) {
        pair<Vertex*, bool> popped = stack_vertices.top();
        stack_vertices.pop();
        insert_diagonal(dcel, bottom.first, popped.first);
    }
}

vector<TriangleIndices> triangulate_fast(vector<Point>& polygon) {
    DCEL dcel;
    build_simple_polygon_dcel(dcel, polygon);
    if (dcel.faces.empty()) return vector<TriangleIndices>();

    make_monotone(dcel);

    vector<Face*> initial_faces = dcel.faces;
    for (size_t i = 0; i < initial_faces.size(); ++i) {
        if (initial_faces[i]->is_solid) triangulate_monotone_polygon(dcel, initial_faces[i]);
    }

    vector<TriangleIndices> triangles;
    for (size_t i = 0; i < dcel.faces.size(); ++i) {
        Face* face = dcel.faces[i];
        if (!face->is_solid || !face->outer_component) continue;
        if (face_edge_count(face) != 3) continue;

        TriangleIndices triangle;
        triangle.v1 = face->outer_component->origin->index;
        triangle.v2 = face->outer_component->next->origin->index;
        triangle.v3 = face->outer_component->next->next->origin->index;
        triangles.push_back(triangle);
    }

    return triangles;
}



} // namespace

bool is_valid_bridge(
    Point p1,
    Point p2,
    const vector<Point>& main_poly,
    const vector<vector<Point>>& holes,
    int current_hole_idx
) {
    for (int i = 0; i < static_cast<int>(main_poly.size()); ++i) {
        Point e1 = main_poly[i];
        Point e2 = main_poly[(i + 1) % main_poly.size()];
        if (e1 == p1 || e1 == p2 || e2 == p1 || e2 == p2) continue;
        if (segments_intersect(p1, p2, e1, e2)) return false;
    }

    for (int h = 0; h < static_cast<int>(holes.size()); ++h) {
        const vector<Point>& hole = holes[h];
        for (int i = 0; i < static_cast<int>(hole.size()); ++i) {
            Point e1 = hole[i];
            Point e2 = hole[(i + 1) % hole.size()];
            if (e1 == p1 || e1 == p2 || e2 == p1 || e2 == p2) continue;
            if (segments_intersect(p1, p2, e1, e2)) return false;
        }
    }

    Point mid = {(p1.x + p2.x) / 2.0, (p1.y + p2.y) / 2.0};
    if (winding_number(mid, main_poly) == 0) return false;
    for (int h = 0; h < static_cast<int>(holes.size()); ++h) {
        if (h == current_hole_idx) continue;
        if (winding_number(mid, holes[h]) != 0) return false;
    }

    return true;
}

vector<Point> merge_holes(vector<Point> main_poly, vector<vector<Point>>& holes) {
    bool fast_ok = false;
    vector<Point> fast_result = merge_holes_fast(main_poly, holes, fast_ok);
    if (fast_ok) return fast_result;

    if (!is_ccw(main_poly)) reverse(main_poly.begin(), main_poly.end());
    for (size_t i = 0; i < holes.size(); ++i) {
        if (is_ccw(holes[i])) reverse(holes[i].begin(), holes[i].end());
    }

    sort(holes.begin(), holes.end(),
        [](const vector<Point>& left, const vector<Point>& right) {
            return left[rightmost_index(left)].x > right[rightmost_index(right)].x;
        });

    for (int h = 0; h < static_cast<int>(holes.size()); ++h) {
        const vector<Point>& hole = holes[h];
        int hole_idx = rightmost_index(hole);
        Point hole_point = hole[hole_idx];

        int best_main_idx = -1;
        double best_distance = numeric_limits<double>::infinity();

        for (int i = 0; i < static_cast<int>(main_poly.size()); ++i) {
            Point candidate = main_poly[i];
            if (candidate == hole_point || candidate.x < hole_point.x - EPSILON) continue;

            if (is_valid_bridge(hole_point, candidate, main_poly, holes, h)) {
                double distance = squared_distance(candidate, hole_point);
                if (distance < best_distance) {
                    best_distance = distance;
                    best_main_idx = i;
                }
            }
        }

        if (best_main_idx == -1) {
            for (int i = 0; i < static_cast<int>(main_poly.size()); ++i) {
                Point candidate = main_poly[i];
                if (candidate == hole_point) continue;

                bool intersects = false;
                for (int j = 0; j < static_cast<int>(main_poly.size()); ++j) {
                    Point edge_start = main_poly[j];
                    Point edge_end = main_poly[(j + 1) % main_poly.size()];
                    if (edge_start == hole_point || edge_start == candidate ||
                        edge_end == hole_point || edge_end == candidate) {
                        continue;
                    }
                    if (segments_intersect(hole_point, candidate, edge_start, edge_end)) {
                        intersects = true;
                        break;
                    }
                }

                if (!intersects) {
                    double distance = squared_distance(candidate, hole_point);
                    if (distance < best_distance) {
                        best_distance = distance;
                        best_main_idx = i;
                    }
                }
            }
        }

        if (best_main_idx == -1) continue;

        vector<Point> spliced;
        spliced.reserve(main_poly.size() + hole.size() + 2);

        for (int i = 0; i <= best_main_idx; ++i) spliced.push_back(main_poly[i]);
        for (int i = 0; i < static_cast<int>(hole.size()); ++i) {
            spliced.push_back(hole[(hole_idx + i) % hole.size()]);
        }
        spliced.push_back(hole[hole_idx]);
        spliced.push_back(main_poly[best_main_idx]);
        for (int i = best_main_idx + 1; i < static_cast<int>(main_poly.size()); ++i) {
            spliced.push_back(main_poly[i]);
        }

        main_poly.swap(spliced);
    }

    if (!is_ccw(main_poly)) reverse(main_poly.begin(), main_poly.end());
    return main_poly;
}

vector<TriangleIndices> triangulate(vector<Point>& polygon) {
    if (polygon.size() < 3) return vector<TriangleIndices>();
    if (!is_ccw(polygon)) reverse(polygon.begin(), polygon.end());

    double poly_area = 0.0;
    for (size_t i = 0; i < polygon.size(); ++i) {
        Point p1 = polygon[i];
        Point p2 = polygon[(i + 1) % polygon.size()];
        poly_area += (p1.x * p2.y) - (p2.x * p1.y);
    }
    poly_area = abs(poly_area) / 2.0;

    auto is_valid = [&](const vector<TriangleIndices>& tris) {
        if (tris.size() != polygon.size() - 2) return false;
        double tri_area = 0.0;
        for (const auto& tri : tris) {
            Point p1 = polygon[tri.v1];
            Point p2 = polygon[tri.v2];
            Point p3 = polygon[tri.v3];
            tri_area += 0.5 * abs((p2.x - p1.x) * (p3.y - p1.y) - (p2.y - p1.y) * (p3.x - p1.x));
        }
        return abs(poly_area - tri_area) < 1e-4;
    };

    vector<TriangleIndices> triangles = triangulate_fast(polygon);
    if (is_valid(triangles)) return triangles;

    return triangulate_ear_clip_fallback(polygon);
}

