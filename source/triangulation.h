#ifndef TRIANGULATION_H
#define TRIANGULATION_H

#include "geometry.h"
#include <vector>

bool is_valid_bridge(Point p1, Point p2, const std::vector<Point>& main_poly, const std::vector<std::vector<Point>>& holes, int current_hole_idx);
std::vector<Point> merge_holes(std::vector<Point> main_poly, std::vector<std::vector<Point>>& holes);
std::vector<TriangleIndices> triangulate(std::vector<Point>& polygon);

#endif
