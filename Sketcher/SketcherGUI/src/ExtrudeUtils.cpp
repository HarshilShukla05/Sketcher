#include "ExtrudeUtils.h"

#include <vector>
#include <array>
#include <utility>
#include <algorithm>

std::pair<std::vector<std::vector<double>>, std::vector<std::array<int, 3>>>
ExtrudeUtils::extrudePolygon(const std::vector<QPointF>& poly, double height) {
    std::vector<std::vector<double>> vertices;
    std::vector<std::array<int, 3>> faces;

    // Sketch coordinates have Y down. Normalize winding after reflecting Y.
    auto ring = poly;
    for (auto& p : ring) p.setY(-p.y());
    auto cross = [](QPointF a, QPointF b, QPointF c) {
        return (b.x()-a.x())*(c.y()-a.y()) - (b.y()-a.y())*(c.x()-a.x());
    };
    const int n = int(ring.size());
    if (n < 3 || height <= 0) return {};
    double area = 0;
    for (int i = 0; i < n; ++i) area += cross({}, ring[i], ring[(i+1)%n]);
    if (area < 0) std::reverse(ring.begin(), ring.end());
    for (double z : {0.0, height})
        for (const auto& p : ring) vertices.push_back({p.x(), p.y(), z});

    std::vector<int> remaining;
    for (int i = 0; i < n; ++i) {
        remaining.push_back(i);
        int j = (i+1)%n;
        faces.push_back({i, j, i+n});
        faces.push_back({j, j+n, i+n});
    }
    // Clip one convex ear at a time so concave outlines also get valid caps.
    while (remaining.size() >= 3) {
        bool clipped = false;
        const int count = int(remaining.size());
        for (int i = 0; i < count; ++i) {
            int a = remaining[(i+count-1)%count], b = remaining[i], c = remaining[(i+1)%count];
            if (cross(ring[a], ring[b], ring[c]) <= 0) continue;
            bool containsVertex = false;
            for (int v : remaining) {
                if (v == a || v == b || v == c) continue;
                if (cross(ring[a], ring[b], ring[v]) >= 0 &&
                    cross(ring[b], ring[c], ring[v]) >= 0 &&
                    cross(ring[c], ring[a], ring[v]) >= 0) { containsVertex = true; break; }
            }
            if (containsVertex) continue;
            faces.push_back({c, b, a});
            faces.push_back({a+n, b+n, c+n});
            remaining.erase(remaining.begin()+i);
            clipped = true;
            break;
        }
        if (!clipped) return {};
    }
    return {vertices, faces};
}

void ExtrudeUtils::generateExtrusion(const QPolygonF &region, float depth, std::vector<QVector3D> &vertices, std::vector<unsigned int> &indices) {
    vertices.clear();
    indices.clear();

    // Create top and bottom faces
    for (const QPointF &point : region) {
        vertices.emplace_back(point.x(), point.y(), 0.0f); // Bottom face
        vertices.emplace_back(point.x(), point.y(), depth); // Top face
    }

    int vertexCount = region.size();

    // Create side faces
    for (int i = 0; i < vertexCount; ++i) {
        int next = (i + 1) % vertexCount;

        // Bottom face triangle
        indices.push_back(i * 2);
        indices.push_back(next * 2);
        indices.push_back(i * 2 + 1);

        // Top face triangle
        indices.push_back(i * 2 + 1);
        indices.push_back(next * 2);
        indices.push_back(next * 2 + 1);
    }
}
