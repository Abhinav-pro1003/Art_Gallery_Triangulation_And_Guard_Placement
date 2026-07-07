#ifndef SWEEPLINE_H
#define SWEEPLINE_H

#include "dcel.h"

enum VertexType {
    START,
    END,
    SPLIT,
    MERGE,
    REGULAR_LEFT,
    REGULAR_RIGHT
};

void insert_diagonal(DCEL& dcel, Vertex* first, Vertex* second);
void make_monotone(DCEL& dcel);

#endif
