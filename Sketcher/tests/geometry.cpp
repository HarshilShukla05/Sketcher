#include "ExtrudeUtils.h"
#include "polygon_boolean.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

static double area(const SketchOutline& polygon) {
    double sum = 0;
    for (size_t i = 0; i < polygon.size(); ++i) {
        const auto a = polygon[i];
        const auto b = polygon[(i + 1) % polygon.size()];
        sum += a.x() * b.y() - a.y() * b.x();
    }
    return std::abs(sum) / 2;
}

static void verify(const char* label, const PolygonBoolean::Regions& result, double expected) {
    if (result.size() != 1 || area(result[0]) != expected) throw std::runtime_error(label);
    std::cout << label << ' ' << result[0].size() << " corners, area " << expected << '\n';
}

int main() {
    const SketchOutline a{{0,0}, {4,0}, {4,4}, {0,4}};
    const SketchOutline b{{2,2}, {6,2}, {6,6}, {2,6}};
    const auto united = PolygonBoolean::unionPolygons(a, b);
    verify("union", united, 28);
    verify("intersection", PolygonBoolean::intersect(a, b), 4);
    verify("A minus B", PolygonBoolean::subtractPolygons(a, b), 12);
    verify("B minus A", PolygonBoolean::subtractPolygons(b, a), 12);

    const auto [vertices, faces] = ExtrudeUtils::extrudePolygon(united[0], 5);
    if (vertices.size() != 16 || faces.size() != 28) throw std::runtime_error("extrusion topology");
    for (size_t i = 0; i < vertices.size(); ++i) {
        if (vertices[i][2] != (i < 8 ? 0 : 5)) throw std::runtime_error("extrusion depth");
    }
    if (!ExtrudeUtils::extrudePolygon(united[0], 0).first.empty()) throw std::runtime_error("zero depth");
    std::cout << "extrusion " << vertices.size() << " vertices, " << faces.size() << " faces\n";
}
