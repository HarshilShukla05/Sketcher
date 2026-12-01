#include "FileConverter.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cstdlib>  // For system()
#include <chrono> // For timing
#include <iomanip> // For formatting output
#include <array> // For std::array
#include <set>
#define TINYOBJLOADER_IMPLEMENTATION
#define TINYOBJLOADER_USE_DOUBLE
#include "../../SketcherGUI/include/tiny_obj_loader.h"
#include <limits>
#include <cstdint>
#include <cstring>
#include <cmath>

using namespace std;

void FileConverter::convertObjToStl(const string& objFilename, const string& stlFilename) {
    auto start = chrono::high_resolution_clock::now();

    auto objData = readObj(objFilename);
    vector<array<double, 3>> vertices = objData.first;
    vector<array<int, 3>> faces = objData.second;

    if (vertices.empty()) {
        cerr << "Error: Failed to read OBJ file or file is empty.\n";
        return;
    }

    cout << "OBJ position records: " << vertices.size() << "\n";
    cout << "Triangles: " << faces.size() << "\n";
    if (faces.empty() || !writeStl(vertices, faces, stlFilename)) return;

    auto end = chrono::high_resolution_clock::now();
    chrono::duration<double> elapsed = end - start;
    cout << "Time taken to read and write: " << elapsed.count() << " seconds\n";

    cout << "Converted " << objFilename << " to " << stlFilename << "\n";
}

void FileConverter::convertStlToDat(const string& stlFilename, const string& datFilename) {
    auto start = chrono::high_resolution_clock::now();

    auto vertices = readStl(stlFilename);
    if (vertices.empty()) {
        cerr << "Error: Failed to read STL file or file is empty.\n";
        return;
    }

    cout << "Number of original vertices: " << vertices.size() << "\n";
    cout << "Number of original triangles: " << vertices.size() / 3 << "\n";

    string datFilePath = "data/" + datFilename;

    ofstream outFile(datFilePath);
    if (!outFile.is_open()) {
        cerr << "Error: Could not write to DAT file: " << datFilePath << "\n";
        return;
    }

    for (size_t i = 0; i < vertices.size(); i += 3) {
        if (i + 2 < vertices.size()) {
            outFile << vertices[i][0] << " " << vertices[i][1] << " " << vertices[i][2] << "\n";
            outFile << vertices[i + 1][0] << " " << vertices[i + 1][1] << " " << vertices[i + 1][2] << "\n\n";

            outFile << vertices[i + 1][0] << " " << vertices[i + 1][1] << " " << vertices[i + 1][2] << "\n";
            outFile << vertices[i + 2][0] << " " << vertices[i + 2][1] << " " << vertices[i + 2][2] << "\n\n";

            outFile << vertices[i + 2][0] << " " << vertices[i + 2][1] << " " << vertices[i + 2][2] << "\n";
            outFile << vertices[i][0] << " " << vertices[i][1] << " " << vertices[i][2] << "\n\n";
        }
        outFile << "\n\n";
    }

    outFile.close();
    cout << "Converted " << stlFilename << " to " << datFilePath << "\n";

    auto end = chrono::high_resolution_clock::now();
    chrono::duration<double> elapsed = end - start;
    cout << "Time taken to read and write: " << elapsed.count() << " seconds\n";

    string gnuplotCommand = "gnuplot -e \"set view equal xyz; splot '" + datFilePath + "' with lines; pause -1\"";
    int result = system(gnuplotCommand.c_str());
    if (result != 0) {
        cerr << "Error: Failed to plot the DAT file using gnuplot.\n";
    }
}

pair<vector<array<double, 3>>, vector<array<int, 3>>> 
FileConverter::readObj(const string& filename) {
    tinyobj::ObjReader reader;
    if (!reader.ParseFromFile(filename)) return {};
    const auto& coords = reader.GetAttrib().vertices;
    vector<array<double, 3>> vertices;
    for (size_t i = 0; i + 2 < coords.size(); i += 3)
        vertices.push_back({coords[i], coords[i+1], coords[i+2]});

    vector<array<int, 3>> faces;
    vector<array<double, 3>> segments;
    for (const auto& shape : reader.GetShapes()) {
        const auto& indices = shape.mesh.indices;
        for (size_t i = 0; i + 2 < indices.size(); i += 3) {
            array<int, 3> face{};
            for (int j = 0; j < 3; ++j) {
                face[j] = indices[i+j].vertex_index;
                if (face[j] < 0 || size_t(face[j]) >= vertices.size()) return {};
            }
            faces.push_back(face);
        }
        size_t offset = 0;
        for (int count : shape.lines.num_line_vertices) {
            for (int j = 1; j < count; ++j) {
                for (int k : {j-1, j}) {
                    int idx = shape.lines.indices[offset+k].vertex_index;
                    if (idx < 0 || size_t(idx) >= vertices.size()) return {};
                    segments.push_back(vertices[idx]);
                }
            }
            offset += count;
        }
    }
    if (faces.empty() && !segments.empty()) return {std::move(segments), {}};
    return {std::move(vertices), std::move(faces)};
}

bool FileConverter::writeStl(const vector<array<double, 3>>& vertices,
            const vector<array<int, 3>>& faces, 
            const string& filename) {
    ofstream outFile(filename);
    if (!outFile.is_open()) {
        cerr << "Error: Could not write to STL file: " << filename << "\n";
        return false;
    }
    outFile << setprecision(numeric_limits<double>::max_digits10);

    outFile << "solid obj_to_stl\n";
    for (const auto& face : faces) {
        const auto& a = vertices[face[0]];
        const auto& b = vertices[face[1]];
        const auto& c = vertices[face[2]];
        array<double, 3> n;
        for (int axis = 0; axis < 3; ++axis) {
            int j = (axis + 1) % 3, k = (axis + 2) % 3;
            n[axis] = (b[j]-a[j])*(c[k]-a[k]) - (b[k]-a[k])*(c[j]-a[j]);
        }
        double length = hypot(n[0], n[1], n[2]);
        if (length > 0) for (double& component : n) component /= length;
        outFile << "  facet normal " << n[0] << " " << n[1] << " " << n[2] << "\n";
        outFile << "    outer loop\n";

        for (int i = 0; i < 3; ++i) { 
            const auto& v = vertices[face[i]];
            outFile << "      vertex " << v[0] << " " << v[1] << " " << v[2] << "\n";
        }

        outFile << "    endloop\n";
        outFile << "  endfacet\n";
    }
    outFile << "endsolid obj_to_stl\n";

    outFile.close();
    return bool(outFile);
}

vector<array<double, 3>> FileConverter::readStl(const string& filename) {
    ifstream file(filename, ios::binary);
    vector<array<double, 3>> vertices;
    if (!file) return {};
    auto littleWord = [](const unsigned char* p) -> uint32_t {
        return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24;
    };
    file.seekg(0, ios::end);
    const auto length = file.tellg();
    if (length >= 84) {
        unsigned char countBytes[4];
        file.seekg(80);
        file.read(reinterpret_cast<char*>(countBytes), 4);
        uint32_t count = littleWord(countBytes);
        if (84ULL + 50ULL * count == static_cast<uint64_t>(length)) {
            vertices.reserve(size_t(count) * 3);
            for (uint32_t i = 0; i < count; ++i) {
                unsigned char record[50];
                if (!file.read(reinterpret_cast<char*>(record), 50)) return {};
                for (int j = 0; j < 3; ++j) {
                    array<double, 3> vertex;
                    for (int k = 0; k < 3; ++k) {
                        uint32_t bits = littleWord(record + 12 + 12*j + 4*k);
                        float value;
                        std::memcpy(&value, &bits, sizeof(value));
                        if (!std::isfinite(value)) return {};
                        vertex[k] = value;
                    }
                    vertices.push_back(vertex);
                }
            }
            return vertices;
        }
    }
    file.seekg(0);
    string line;
    while (getline(file, line)) {
        istringstream iss(line);
        string prefix;
        iss >> prefix;

        if (prefix == "vertex") {
            array<double, 3> vertex;
            if (!(iss >> vertex[0] >> vertex[1] >> vertex[2])) return {};
            vertices.push_back(vertex);
        }
    }

    if (vertices.size() % 3 != 0) return {};
    return vertices;
}

void FileConverter::writeDat(const vector<array<double, 3>>& vertices, 
                             const string& filename) {
    ofstream outFile(filename);
    if (!outFile.is_open()) {
        cerr << "Error: Could not write to DAT file: " << filename << "\n";
        return;
    }

    for (const auto& vertex : vertices) {
        outFile << vertex[0] << " " << vertex[1] << " " << vertex[2] << "\n";
    }

    outFile.close();
}

bool endsWith(const std::string& str, const std::string& suffix) {
    return str.size() >= suffix.size() &&
           str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}

std::pair<std::vector<std::vector<double>>, std::vector<std::array<int, 3>>> 
FileConverter::load(const std::string& filePath) {
    if (endsWith(filePath, ".stl")) {
        auto rawVertices = readStl(filePath);
        std::vector<std::vector<double>> flatVertices;
        for (const auto& vertex : rawVertices) {
            flatVertices.push_back({vertex[0], vertex[1], vertex[2]});
        }

        // Generate dummy faces for STL (assuming triangles)
        std::vector<std::array<int, 3>> faces;
        for (size_t i = 0; i + 2 < rawVertices.size(); i += 3) {
            faces.push_back({static_cast<int>(i), static_cast<int>(i + 1), static_cast<int>(i + 2)});
        }

        return {flatVertices, faces};
    } else if (endsWith(filePath, ".obj")) {
        auto objData = readObj(filePath);
        std::vector<std::vector<double>> flatVertices;
        for (const auto& v : objData.first) {
            flatVertices.push_back({v[0], v[1], v[2]});
        }
        return {flatVertices, objData.second};
    } else {
        std::cerr << "Unsupported file format for load: " << filePath << "\n";
        return {{}, {}};
    }
}

bool FileConverter::save(const vector<vector<double>>& vertices, const string& filePath,
                         const vector<array<int, 3>>& faces) {
    if (vertices.empty()) return false;
    if (endsWith(filePath, ".stl")) {
        if (faces.empty()) return false;
        vector<array<double, 3>> points;
        for (const auto& v : vertices) points.push_back({v[0], v[1], v[2]});
        return writeStl(points, faces, filePath);
    }
    if (!endsWith(filePath, ".obj")) return false;
    ofstream out(filePath);
    out << setprecision(numeric_limits<double>::max_digits10);
    for (const auto& v : vertices)
        out << "v " << v[0] << " " << v[1] << " " << v[2] << "\n";
    for (const auto& f : faces)
        out << "f " << f[0]+1 << " " << f[1]+1 << " " << f[2]+1 << "\n";
    if (faces.empty()) {
        for (size_t i = 1; i < vertices.size(); i += 2)
            out << "l " << i << " " << i+1 << "\n";
    }
    out.close();
    return bool(out);
}
