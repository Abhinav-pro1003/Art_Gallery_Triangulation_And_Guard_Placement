#include <iostream>
#include <vector>
#include "geometry.h"
#include "triangulation.h"
#include "guards.h"

using namespace std;

int main() {
    // Fast I/O
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    int T;
    if (!(cin >> T)) return 0;
    
    for (int t = 0; t < T; ++t) {
        int v0;
        cin >> v0;
        
        vector<Point> polygon(v0);
        for (int i = 0; i < v0; ++i) cin >> polygon[i].x >> polygon[i].y;
        
        int h;
        cin >> h;
        
        vector<vector<Point>> holes(h);
        for (int i = 0; i < h; ++i) {
            int vh;
            cin >> vh;
            holes[i].resize(vh);
            for(int j = 0; j < vh; ++j) cin >> holes[i][j].x >> holes[i][j].y;
        }
        
        // 1. Merge holes into a single degenerate polygon
        vector<Point> merged_polygon = merge_holes(polygon, holes);
        
        // 2. Triangulate
        vector<TriangleIndices> triangles_idx = triangulate(merged_polygon);
        
        // 3. Place Guards
        vector<Point> guards = place_guards(triangles_idx, static_cast<int>(merged_polygon.size()), merged_polygon);
        
        // 4. Output strictly formatted for Python parser
        
        // Output Number of Triangles
        cout << triangles_idx.size() << "\n";
        
        // Output Triangle Coordinates (x1 y1 x2 y2 x3 y3)
        for (auto tri : triangles_idx) {
            cout << merged_polygon[tri.v1].x << " " << merged_polygon[tri.v1].y << " "
                 << merged_polygon[tri.v2].x << " " << merged_polygon[tri.v2].y << " "
                 << merged_polygon[tri.v3].x << " " << merged_polygon[tri.v3].y << "\n";
        }
        
        // Output Number of Guards
        cout << guards.size() << "\n";
        
        // Output Guard Coordinates (x y)
        for (auto g : guards) {
            cout << g.x << " " << g.y << "\n";
        }
    }
    return 0;
}
