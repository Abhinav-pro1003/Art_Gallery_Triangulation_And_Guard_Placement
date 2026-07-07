#include "geometry.h"
#include <cmath>
#include <algorithm>

using namespace std;

bool Point::operator<(const Point& other) const {
    if (abs(x - other.x) > 1e-9) return x < other.x;
    return y < other.y;
}

bool Point::operator==(const Point& other) const {
    return abs(x - other.x) < 1e-9 && abs(y - other.y) < 1e-9;
}

double cross_product(Point p1, Point p2, Point p3) {
    return (p2.x - p1.x) * (p3.y - p1.y) - (p2.y - p1.y) * (p3.x - p1.x);
}

bool on_segment(Point p, Point q, Point r) {
    return q.x <= max(p.x, r.x) && q.x >= min(p.x, r.x) &&
           q.y <= max(p.y, r.y) && q.y >= min(p.y, r.y);
}

int orientation(Point p, Point q, Point r) {
    double val = cross_product(p, q, r);
    if (abs(val) < 1e-9) return 0; 
    return (val > 0) ? 1 : 2;      
}

bool segments_intersect(Point p1, Point q1, Point p2, Point q2) {
    int o1 = orientation(p1, q1, p2);
    int o2 = orientation(p1, q1, q2);
    int o3 = orientation(p2, q2, p1);
    int o4 = orientation(p2, q2, q1);

    if (o1 != o2 && o3 != o4) return true;
    if (o1 == 0 && on_segment(p1, p2, q1)) return true;
    if (o2 == 0 && on_segment(p1, q2, q1)) return true;
    if (o3 == 0 && on_segment(p2, p1, q2)) return true;
    if (o4 == 0 && on_segment(p2, q1, q2)) return true;

    return false;
}

bool is_ccw(const vector<Point>& polygon) {
    double area = 0.0;
    int n = polygon.size();
    for (int i = 0; i < n; ++i) {
        int j = (i + 1) % n;
        area += (polygon[i].x * polygon[j].y) - (polygon[j].x * polygon[i].y);
    }
    return area > 0;
}

bool point_in_triangle(Point pt, Point v1, Point v2, Point v3) {
    if (pt == v1 || pt == v2 || pt == v3) return false;

    double d1 = cross_product(pt, v1, v2);
    double d2 = cross_product(pt, v2, v3);
    double d3 = cross_product(pt, v3, v1);
    
    bool has_neg = (d1 < -1e-9) || (d2 < -1e-9) || (d3 < -1e-9);
    bool has_pos = (d1 > 1e-9) || (d2 > 1e-9) || (d3 > 1e-9);

    return !(has_neg && has_pos);
}

int winding_number(Point p, const vector<Point>& poly) {
    int wn = 0;
    for (size_t i = 0; i < poly.size(); ++i) {
        Point p1 = poly[i];
        Point p2 = poly[(i + 1) % poly.size()];
        if (p1.y <= p.y) {
            if (p2.y > p.y) {
                if (cross_product(p1, p2, p) > 0) ++wn;
            }
        } else {
            if (p2.y <= p.y) {
                if (cross_product(p1, p2, p) < 0) --wn;
            }
        }
    }
    return wn;
}
