#include "polygon_boolean.h"
#include <cmath>
#include "clipper.hpp"

using namespace ClipperLib;

using namespace std;

// Helper function to check if a point is inside a polygon
bool pointInPolygon(const SketchPoint& point, const vector<SketchPoint>& polygon) {
    int count = 0;
    for (size_t i = 0; i < polygon.size(); ++i) {
        SketchPoint a = polygon[i];
        SketchPoint b = polygon[(i + 1) % polygon.size()];
        if ((a.y() > point.y()) != (b.y() > point.y())) {
            double intersectX = (b.x() - a.x()) * (point.y() - a.y()) / (b.y() - a.y()) + a.x();
            if (point.x() < intersectX) {
                count++;
            }
        }
    }
    return (count % 2) == 1;
}

namespace {
PolygonBoolean::Regions clipRegions(const vector<SketchPoint>& a, const vector<SketchPoint>& b, ClipType operation) {
    auto path = [](const vector<SketchPoint>& points) {
        Path result;
        for (auto p : points) result.emplace_back(std::llround(p.x()*1000), std::llround(p.y()*1000));
        return result;
    };
    Clipper clipper;
    clipper.AddPath(path(a), ptSubject, true);
    clipper.AddPath(path(b), ptClip, true);
    Paths solution;
    clipper.Execute(operation, solution, pftEvenOdd, pftEvenOdd);
    PolygonBoolean::Regions regions;
    for (const auto& contour : solution) {
        auto& ring = regions.emplace_back();
        for (auto p : contour) ring.emplace_back(p.X / 1000.0, p.Y / 1000.0);
    }
    return regions;
}
}
PolygonBoolean::Regions PolygonBoolean::intersect(const vector<SketchPoint>& a, const vector<SketchPoint>& b) {
    return clipRegions(a, b, ctIntersection);
}
PolygonBoolean::Regions PolygonBoolean::unionPolygons(const vector<SketchPoint>& a, const vector<SketchPoint>& b) {
    return clipRegions(a, b, ctUnion);
}
PolygonBoolean::Regions PolygonBoolean::subtractPolygons(const vector<SketchPoint>& a, const vector<SketchPoint>& b) {
    return clipRegions(a, b, ctDifference);
}
