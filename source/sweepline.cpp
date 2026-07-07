#include "sweepline.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

using namespace std;

namespace {

double current_sweep_y = 0.0;

int turn_direction(Point a, Point b, Point c) {
    double area = cross_product(a, b, c);
    if (abs(area) <= EPSILON) return 0;
    return (area > 0) ? 1 : -1;
}

double compute_x_intersection(Point p1, Point p2, double sweep_y) {
    if (abs(p1.y - p2.y) <= EPSILON) return min(p1.x, p2.x);
    return p1.x + (sweep_y - p1.y) * (p2.x - p1.x) / (p2.y - p1.y);
}

double inverse_slope(Point p1, Point p2) {
    double delta_y = p2.y - p1.y;
    if (abs(delta_y) <= EPSILON) return (p2.x > p1.x) ? 1e9 : -1e9;
    return (p2.x - p1.x) / delta_y;
}

bool is_above(Point a, Point b) {
    if (abs(a.y - b.y) > EPSILON) return a.y > b.y;
    return a.x < b.x;
}

struct EdgeComparator {
    bool operator()(const HalfEdge* left, const HalfEdge* right) const {
        Point left_start = left->origin->p;
        Point left_end = left->next->origin->p;
        Point right_start = right->origin->p;
        Point right_end = right->next->origin->p;

        double left_x = compute_x_intersection(left_start, left_end, current_sweep_y);
        double right_x = compute_x_intersection(right_start, right_end, current_sweep_y);

        if (abs(left_x - right_x) > EPSILON) return left_x < right_x;

        double left_slope = inverse_slope(left_start, left_end);
        double right_slope = inverse_slope(right_start, right_end);
        if (abs(left_slope - right_slope) > EPSILON) return left_slope < right_slope;

        return left < right;
    }
};

VertexType classify_vertex(Vertex* vertex) {
    HalfEdge* previous_edge = vertex->incident_edge->prev;
    HalfEdge* next_edge = vertex->incident_edge;

    Point previous = previous_edge->origin->p;
    Point current = vertex->p;
    Point next = next_edge->next->origin->p;

    bool reflex = (turn_direction(previous, current, next) == -1);
    bool previous_above = is_above(previous, current);
    bool next_above = is_above(next, current);

    if (!previous_above && !next_above) return reflex ? SPLIT : START;
    if (previous_above && next_above) return reflex ? MERGE : END;
    return previous_above ? REGULAR_LEFT : REGULAR_RIGHT;
}

HalfEdge* find_face_edge(Vertex* vertex, Face* face) {
    HalfEdge* start = vertex->incident_edge;
    HalfEdge* current = start;
    do {
        if (current->incident_face == face) return current;
        current = current->twin->next;
    } while (current != start);
    return nullptr;
}

bool face_contains_vertex(Face* face, Vertex* vertex) {
    if (!face || !face->outer_component) return false;
    HalfEdge* start = face->outer_component;
    HalfEdge* current = start;
    do {
        if (current->origin == vertex) return true;
        current = current->next;
    } while (current != start);
    return false;
}

Vertex* get_helper(const map<HalfEdge*, Vertex*>& helper, HalfEdge* edge) {
    map<HalfEdge*, Vertex*>::const_iterator it = helper.find(edge);
    return (it == helper.end()) ? nullptr : it->second;
}

HalfEdge* make_dummy_edge(Vertex* vertex, HalfEdge& dummy, Vertex& dummy_next_vertex, HalfEdge& dummy_next_edge) {
    dummy_next_vertex.p = Point{vertex->p.x, vertex->p.y - 1.0};
    dummy.origin = vertex;
    dummy.next = &dummy_next_edge;
    dummy_next_edge.origin = &dummy_next_vertex;
    dummy.twin = nullptr;
    dummy.prev = nullptr;
    dummy.incident_face = nullptr;
    dummy_next_edge.next = nullptr;
    dummy_next_edge.prev = nullptr;
    dummy_next_edge.twin = nullptr;
    dummy_next_edge.incident_face = nullptr;
    return &dummy;
}

set<HalfEdge*, EdgeComparator>::iterator find_edge_directly_left(
    Vertex* vertex,
    set<HalfEdge*, EdgeComparator>& active_edges
) {
    HalfEdge dummy_edge;
    Vertex dummy_next_vertex(vertex->p, -1);
    HalfEdge dummy_next_edge;
    HalfEdge* dummy = make_dummy_edge(vertex, dummy_edge, dummy_next_vertex, dummy_next_edge);

    set<HalfEdge*, EdgeComparator>::iterator it = active_edges.lower_bound(dummy);
    if (it == active_edges.begin()) return active_edges.end();
    --it;
    return it;
}

} // namespace

void insert_diagonal(DCEL& dcel, Vertex* first, Vertex* second) {
    if (!first || !second || first == second) return;

    Face* shared_face = nullptr;
    HalfEdge* start = first->incident_edge;
    HalfEdge* current = start;
    do {
        if (current->incident_face && current->incident_face->is_solid &&
            face_contains_vertex(current->incident_face, second)) {
            shared_face = current->incident_face;
            break;
        }
        current = current->twin->next;
    } while (current != start);

    if (!shared_face) return;

    HalfEdge* first_out = find_face_edge(first, shared_face);
    HalfEdge* second_out = find_face_edge(second, shared_face);
    if (!first_out || !second_out || first_out == second_out) return;

    HalfEdge* first_in = first_out->prev;
    HalfEdge* second_in = second_out->prev;
    pair<HalfEdge*, HalfEdge*> edge_pair = dcel.add_edge(first, second);
    HalfEdge* diagonal_forward = edge_pair.first;
    HalfEdge* diagonal_backward = edge_pair.second;

    bool same_cycle = false;
    HalfEdge* walk = first_out;
    do {
        if (walk == second_out) {
            same_cycle = true;
            break;
        }
        walk = walk->next;
    } while (walk != first_out);

    diagonal_forward->next = second_out;
    diagonal_forward->prev = first_in;
    first_in->next = diagonal_forward;
    second_out->prev = diagonal_forward;

    diagonal_backward->next = first_out;
    diagonal_backward->prev = second_in;
    second_in->next = diagonal_backward;
    first_out->prev = diagonal_backward;

    if (same_cycle) {
        Face* new_face = dcel.add_face(shared_face->is_solid);

        diagonal_forward->incident_face = shared_face;
        diagonal_backward->incident_face = new_face;

        shared_face->outer_component = diagonal_forward;
        new_face->outer_component = diagonal_backward;

        HalfEdge* cycle = diagonal_backward;
        do {
            cycle->incident_face = new_face;
            cycle = cycle->next;
        } while (cycle != diagonal_backward);

        cycle = diagonal_forward;
        do {
            cycle->incident_face = shared_face;
            cycle = cycle->next;
        } while (cycle != diagonal_forward);
    } else {
        diagonal_forward->incident_face = shared_face;
        diagonal_backward->incident_face = shared_face;
        shared_face->outer_component = diagonal_forward;

        HalfEdge* cycle = diagonal_forward;
        do {
            cycle->incident_face = shared_face;
            cycle = cycle->next;
        } while (cycle != diagonal_forward);
    }
}

void make_monotone(DCEL& dcel) {
    vector<Vertex*> event_queue = dcel.vertices;
    sort(event_queue.begin(), event_queue.end(),
        [](Vertex* left, Vertex* right) {
            if (abs(left->p.y - right->p.y) > EPSILON) return left->p.y > right->p.y;
            return left->p.x < right->p.x;
        });

    set<HalfEdge*, EdgeComparator> active_edges;
    map<HalfEdge*, Vertex*> helper;

    for (size_t i = 0; i < event_queue.size(); ++i) {
        Vertex* vertex = event_queue[i];
        current_sweep_y = vertex->p.y - EPSILON;

        VertexType type = classify_vertex(vertex);
        HalfEdge* outgoing = vertex->incident_edge;
        HalfEdge* incoming = outgoing->prev;

        if (type == START) {
            active_edges.insert(outgoing);
            helper[outgoing] = vertex;
        } else if (type == END) {
            Vertex* incoming_helper = get_helper(helper, incoming);
            if (incoming_helper && classify_vertex(incoming_helper) == MERGE) {
                insert_diagonal(dcel, vertex, incoming_helper);
            }
            active_edges.erase(incoming);
        } else if (type == SPLIT) {
            set<HalfEdge*, EdgeComparator>::iterator it = find_edge_directly_left(vertex, active_edges);
            if (it != active_edges.end()) {
                HalfEdge* left_edge = *it;
                Vertex* left_helper = get_helper(helper, left_edge);
                if (left_helper) insert_diagonal(dcel, vertex, left_helper);
                helper[left_edge] = vertex;
            }

            active_edges.insert(outgoing);
            helper[outgoing] = vertex;
        } else if (type == MERGE) {
            Vertex* incoming_helper = get_helper(helper, incoming);
            if (incoming_helper && classify_vertex(incoming_helper) == MERGE) {
                insert_diagonal(dcel, vertex, incoming_helper);
            }
            active_edges.erase(incoming);

            set<HalfEdge*, EdgeComparator>::iterator it = find_edge_directly_left(vertex, active_edges);
            if (it != active_edges.end()) {
                HalfEdge* left_edge = *it;
                Vertex* left_helper = get_helper(helper, left_edge);
                if (left_helper && classify_vertex(left_helper) == MERGE) {
                    insert_diagonal(dcel, vertex, left_helper);
                }
                helper[left_edge] = vertex;
            }
        } else if (type == REGULAR_LEFT) {
            Vertex* incoming_helper = get_helper(helper, incoming);
            if (incoming_helper && classify_vertex(incoming_helper) == MERGE) {
                insert_diagonal(dcel, vertex, incoming_helper);
            }
            active_edges.erase(incoming);
            active_edges.insert(outgoing);
            helper[outgoing] = vertex;
        } else {
            set<HalfEdge*, EdgeComparator>::iterator it = find_edge_directly_left(vertex, active_edges);
            if (it != active_edges.end()) {
                HalfEdge* left_edge = *it;
                Vertex* left_helper = get_helper(helper, left_edge);
                if (left_helper && classify_vertex(left_helper) == MERGE) {
                    insert_diagonal(dcel, vertex, left_helper);
                }
                helper[left_edge] = vertex;
            }
        }
    }
}
