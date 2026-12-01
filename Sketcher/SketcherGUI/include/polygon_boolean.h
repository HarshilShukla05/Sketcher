#ifndef POLYGON_BOOLEAN_H
#define POLYGON_BOOLEAN_H

#include "SketchPoint.h"
#include <vector>

class PolygonBoolean {
public:
    using Regions = std::vector<std::vector<SketchPoint>>;

    // Method to compute the intersection of two polygons
    static Regions intersect(const std::vector<SketchPoint>& poly1, const std::vector<SketchPoint>& poly2);

    // Method to compute the union of two polygons
    static Regions unionPolygons(const std::vector<SketchPoint>& poly1, const std::vector<SketchPoint>& poly2);

    // Method to compute the subtraction of two polygons
    static Regions subtractPolygons(const std::vector<SketchPoint>& poly1, const std::vector<SketchPoint>& poly2);

   
};
 bool pointInPolygon(const SketchPoint& point, const std::vector<SketchPoint>& polygon);
#endif // POLYGON_BOOLEAN_H
