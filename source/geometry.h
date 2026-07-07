#ifndef GEOMETRY_H
#define GEOMETRY_H

#include <vector>

const double EPSILON = 1e-9;

struct Point {
    double x, y;
    bool operator<(const Point& other) const;
    bool operator==(const Point& other) const;
};

struct TriangleIndices {
    int v1, v2, v3;
};

double cross_product(Point p1, Point p2, Point p3);
bool on_segment(Point p, Point q, Point r);
int orientation(Point p, Point q, Point r);
bool segments_intersect(Point p1, Point q1, Point p2, Point q2);
bool is_ccw(const std::vector<Point>& polygon);
bool point_in_triangle(Point pt, Point v1, Point v2, Point v3);
int winding_number(Point p, const std::vector<Point>& poly);

#endif
