#ifndef DCEL_H
#define DCEL_H

#include <utility>
#include <vector>
#include "geometry.h"

struct HalfEdge;
struct Face;

struct Vertex {
    Point p;
    int index;
    HalfEdge* incident_edge;

    Vertex(Point point, int idx) : p(point), index(idx), incident_edge(nullptr) {}
};

struct HalfEdge {
    Vertex* origin;
    HalfEdge* twin;
    HalfEdge* next;
    HalfEdge* prev;
    Face* incident_face;

    HalfEdge() : origin(nullptr), twin(nullptr), next(nullptr), prev(nullptr), incident_face(nullptr) {}
};

struct Face {
    HalfEdge* outer_component;
    bool is_solid;

    Face() : outer_component(nullptr), is_solid(true) {}
};

class DCEL {
public:
    std::vector<Vertex*> vertices;
    std::vector<HalfEdge*> half_edges;
    std::vector<Face*> faces;

    ~DCEL();

    Vertex* add_vertex(Point point, int index);
    std::pair<HalfEdge*, HalfEdge*> add_edge(Vertex* from, Vertex* to);
    Face* add_face(bool is_solid);
};

void build_simple_polygon_dcel(DCEL& dcel, const std::vector<Point>& polygon);

#endif
