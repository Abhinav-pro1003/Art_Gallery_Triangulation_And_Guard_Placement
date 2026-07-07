#include "guards.h"
#include <map>
#include <queue>
#include <set>

using namespace std;

namespace {

pair<int, int> make_edge(int first, int second) {
    return make_pair(min(first, second), max(first, second));
}

int third_color(int first, int second) {
    for (int color = 0; color < 3; ++color) {
        if (color != first && color != second) return color;
    }
    return 0;
}

} // namespace

vector<Point> place_guards(
    const vector<TriangleIndices>& triangles,
    int num_vertices,
    const vector<Point>& polygon
) {
    if (triangles.empty() || num_vertices == 0 || polygon.empty()) return {};

    map<pair<int, int>, vector<int>> edge_to_triangles;
    for (int i = 0; i < static_cast<int>(triangles.size()); ++i) {
        edge_to_triangles[make_edge(triangles[i].v1, triangles[i].v2)].push_back(i);
        edge_to_triangles[make_edge(triangles[i].v2, triangles[i].v3)].push_back(i);
        edge_to_triangles[make_edge(triangles[i].v3, triangles[i].v1)].push_back(i);
    }

    vector<int> colors(num_vertices, -1);
    vector<bool> visited(triangles.size(), false);
    set<Point> chosen_guards;

    for (int start = 0; start < static_cast<int>(triangles.size()); ++start) {
        if (visited[start]) continue;

        queue<int> bfs;
        bfs.push(start);
        visited[start] = true;

        const TriangleIndices& seed = triangles[start];
        if (colors[seed.v1] == -1) colors[seed.v1] = 0;
        if (colors[seed.v2] == -1) colors[seed.v2] = 1;
        if (colors[seed.v3] == -1) colors[seed.v3] = 2;

        set<int> component_vertices;

        while (!bfs.empty()) {
            int current_idx = bfs.front();
            bfs.pop();

            const TriangleIndices& current = triangles[current_idx];
            component_vertices.insert(current.v1);
            component_vertices.insert(current.v2);
            component_vertices.insert(current.v3);

            vector<pair<int, int>> edges;
            edges.push_back(make_edge(current.v1, current.v2));
            edges.push_back(make_edge(current.v2, current.v3));
            edges.push_back(make_edge(current.v3, current.v1));

            for (int e = 0; e < static_cast<int>(edges.size()); ++e) {
                const pair<int, int>& edge = edges[e];
                const vector<int>& adjacent = edge_to_triangles[edge];

                for (int j = 0; j < static_cast<int>(adjacent.size()); ++j) {
                    int next_idx = adjacent[j];
                    if (visited[next_idx]) continue;

                    visited[next_idx] = true;
                    bfs.push(next_idx);

                    const TriangleIndices& next_triangle = triangles[next_idx];
                    int first_shared = edge.first;
                    int second_shared = edge.second;

                    if (colors[first_shared] == -1) colors[first_shared] = 0;
                    if (colors[second_shared] == -1) {
                        colors[second_shared] = (colors[first_shared] == 0) ? 1 : 0;
                    }

                    int missing = third_color(colors[first_shared], colors[second_shared]);
                    int vertices[3] = {next_triangle.v1, next_triangle.v2, next_triangle.v3};

                    for (int k = 0; k < 3; ++k) {
                        int vertex = vertices[k];
                        if (vertex == first_shared || vertex == second_shared) continue;
                        if (colors[vertex] == -1) colors[vertex] = missing;
                    }
                }
            }
        }

        set<Point> local_classes[3];
        for (set<int>::const_iterator it = component_vertices.begin(); it != component_vertices.end(); ++it) {
            int vertex = *it;
            if (colors[vertex] != -1) local_classes[colors[vertex]].insert(polygon[vertex]);
        }

        int best_class = -1;
        for (int color = 0; color < 3; ++color) {
            if (local_classes[color].empty()) continue;
            if (best_class == -1 || local_classes[color].size() < local_classes[best_class].size()) {
                best_class = color;
            }
        }

        if (best_class != -1) {
            chosen_guards.insert(local_classes[best_class].begin(), local_classes[best_class].end());
        }
    }

    return vector<Point>(chosen_guards.begin(), chosen_guards.end());
}
