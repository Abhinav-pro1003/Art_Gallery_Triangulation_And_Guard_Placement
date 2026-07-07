#include "dcel.h"

using namespace std;

DCEL::~DCEL() {
    for (size_t i = 0; i < vertices.size(); ++i) delete vertices[i];
    for (size_t i = 0; i < half_edges.size(); ++i) delete half_edges[i];
    for (size_t i = 0; i < faces.size(); ++i) delete faces[i];
}

Vertex* DCEL::add_vertex(Point point, int index) {
    Vertex* vertex = new Vertex(point, index);
    vertices.push_back(vertex);
    return vertex;
}

pair<HalfEdge*, HalfEdge*> DCEL::add_edge(Vertex* from, Vertex* to) {
    HalfEdge* forward = new HalfEdge();
    HalfEdge* backward = new HalfEdge();

    forward->origin = from;
    backward->origin = to;
    forward->twin = backward;
    backward->twin = forward;

    half_edges.push_back(forward);
    half_edges.push_back(backward);

    return make_pair(forward, backward);
}

Face* DCEL::add_face(bool solid) {
    Face* face = new Face();
    face->is_solid = solid;
    faces.push_back(face);
    return face;
}

void build_simple_polygon_dcel(DCEL& dcel, const vector<Point>& polygon) {
    int n = static_cast<int>(polygon.size());
    if (n < 3) return;

    Face* exterior = dcel.add_face(false);
    Face* interior = dcel.add_face(true);

    vector<Vertex*> vertices(n);
    vector<HalfEdge*> inner_edges(n);
    vector<HalfEdge*> outer_edges(n);

    for (int i = 0; i < n; ++i) {
        vertices[i] = dcel.add_vertex(polygon[i], i);
    }

    for (int i = 0; i < n; ++i) {
        int next = (i + 1) % n;
        pair<HalfEdge*, HalfEdge*> edge_pair = dcel.add_edge(vertices[i], vertices[next]);
        inner_edges[i] = edge_pair.first;
        outer_edges[i] = edge_pair.second;

        vertices[i]->incident_edge = inner_edges[i];
        inner_edges[i]->incident_face = interior;
        outer_edges[i]->incident_face = exterior;
    }

    for (int i = 0; i < n; ++i) {
        int prev = (i - 1 + n) % n;
        int next = (i + 1) % n;

        inner_edges[i]->next = inner_edges[next];
        inner_edges[i]->prev = inner_edges[prev];

        outer_edges[i]->next = outer_edges[prev];
        outer_edges[i]->prev = outer_edges[next];
    }

    interior->outer_component = inner_edges[0];
    exterior->outer_component = outer_edges[0];
}
