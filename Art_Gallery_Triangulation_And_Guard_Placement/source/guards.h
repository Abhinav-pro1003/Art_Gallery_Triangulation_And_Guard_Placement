#ifndef GUARDS_H
#define GUARDS_H

#include "geometry.h"
#include <vector>

std::vector<Point> place_guards(
    const std::vector<TriangleIndices>& triangles,
    int num_vertices,
    const std::vector<Point>& polygon
);

#endif
