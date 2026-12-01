# Sketcher

A 2D/3D sketching and modeling application built with C++ and Qt.

## Features

*   **2D Sketching:** Create and manipulate 2D shapes.
*   **3D Modeling:** Basic 3D modeling capabilities.
*   **Shape Creation:** Input dialogs to define various shapes.
*   **Transformations:** Apply transformations (e.g., translate, rotate, scale) to shapes.
*   **Polygon Operations:** Perform boolean operations on polygons.
*   **Extrusion:** Extrude 2D sketches into 3D models.
*   **OBJ File Support:** Load and potentially save 3D models in OBJ format (inferred from `tiny_obj_loader.h` and asset files).
*   **STL File Support:** Load and potentially save 3D models in STL format (inferred from asset files like `car.stl`, `hum.stl`).

## Technical Overview

*   **Programming Language:** C++17
*   **GUI Framework:** Qt6 (specifically Qt Widgets, Qt OpenGL)
*   **Build System:** CMake
*   **Graphics API:** OpenGL
*   **Dependencies:**
    *   Qt6 (Core, GUI, Widgets, OpenGL, OpenGLWidgets)
    *   OpenGL
    *   GLU (OpenGL Utility Library)

## Building the Project

To build the Sketcher application, you will need to have Qt6 and a C++17 compatible compiler installed. OpenGL and GLU libraries are also required.

1.  **Clone the repository (if you haven't already):**
    ```bash
    git clone
    cd Sketcher
    ```
2.  **Configure the project using CMake:**
    It's recommended to create a separate build directory.
    ```bash
    mkdir build
    cd build
    cmake .. 
    ```
    *   If Qt6 is installed in a non-standard location, you might need to help CMake find it by setting `CMAKE_PREFIX_PATH`. For example:
        ```bash
        cmake .. -DCMAKE_PREFIX_PATH=/path/to/Qt6
        ```
3.  **Build the project:**
    ```bash
    cmake --build .
    ```
    *   On some systems, you might use a specific build tool like Make or Ninja:
        ```bash
        make  # If using Makefiles
        # or
        ninja # If using Ninja
        ```
    *   For Visual Studio, you can open the generated solution file (`Sketcher.sln`) in the build directory and build from there.

4.  **Run the application:**
    The executable will be located in the build directory (e.g., `build/Sketcher` or `build/Debug/Sketcher.exe` on Windows).

## Usage

After successfully building the project, you can run the application by executing the `Sketcher` (or `Sketcher.exe` on Windows) file located in your build directory (e.g., `build/` or `build/Debug/`).

The application will open a window where you can interact with the sketching and modeling tools provided. Explore the menus and toolbars to discover the available functionalities.

## Contributing

Contributions to the Sketcher project are welcome! If you'd like to contribute, please consider the following:

*   **Reporting Bugs:** If you find a bug, please create an issue in the project's issue tracker, providing detailed steps to reproduce the bug.
*   **Suggesting Enhancements:** Feel free to suggest new features or improvements by creating an issue.
*   **Pull Requests:** If you'd like to contribute code, please fork the repository and submit a pull request with your changes. Ensure your code follows the project's coding style and includes relevant tests if applicable.

## Browser demo

Build and test the Qt WebAssembly version with the instructions in [wasm/README.md](wasm/README.md).
The original Sketcher source is provided under [GPLv3](LICENSE). Third-party source and existing
model assets have their own terms. See [third-party notices](wasm/THIRD_PARTY.md).
