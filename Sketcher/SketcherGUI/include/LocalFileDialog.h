#pragma once

#include <QString>
#include <array>
#include <functional>
#include <utility>
#include <vector>

class QWidget;

namespace LocalFileDialog {
using Vertices = std::vector<std::vector<double>>;
using Faces = std::vector<std::array<int, 3>>;
using Mesh = std::pair<Vertices, Faces>;

void openMesh(QWidget* parent, const QString& title, const QString& filter,
              std::function<void(Mesh, const QString&)> complete);
void saveMesh(QWidget* parent, const Vertices& vertices, const Faces& faces,
              std::function<void(const QString&, bool)> complete);
}
