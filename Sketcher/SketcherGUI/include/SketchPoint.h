#pragma once

#include <vector>

class SketchPoint {
public:
    SketchPoint(double x = 0, double y = 0) : px(x), py(y) {}
    double x() const { return px; }
    double y() const { return py; }
    void setY(double y) { py = y; }

private:
    double px, py;
};

using SketchOutline = std::vector<SketchPoint>;
