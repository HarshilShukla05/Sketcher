#ifndef EXTRUDEUTILS_H
#define EXTRUDEUTILS_H

#include "SketchPoint.h"
#include <utility>
#include <vector>
#include <array>

namespace ExtrudeUtils {
std::pair<std::vector<std::vector<double>>, std::vector<std::array<int, 3>>>
extrudePolygon(const std::vector<SketchPoint>& poly, double height);

}

#endif // EXTRUDEUTILS_H
