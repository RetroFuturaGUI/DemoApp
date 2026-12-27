# DemoApp

A project to test, help, develope, and demonstrate RetroFuturaGUI.

Check out the repository recursively (`git clone --recursive`, or `git submodule update --init --recursive` afterwards).

## Building with Roux

Roux (the `Roux/` submodule) checks the tools, generates the CMake files and builds. It needs Node 22 or newer:

```
cd Roux
npm install
npm run serve
```

This opens Roux in the browser. Setup checks the tools. The Build tab runs Generate, Configure, Build and Run for the
platform and build type chosen there, in `build/<Platform>-<BuildType>`.

`node Roux/cli/out/main.js generate` (from the project folder) only generates, from `Project.bechaml` and the .bechaml
files in `source/code/`:
- `source/generated/Project.cmake` and the regions in `CMakeLists.txt` marked `# >>> Roux: <name>` … `# <<< Roux`. Lines
  outside the regions are the project's own and stay as they are; inside a region, only lines between `#<!--` and `#-->`
  are kept.
- The scenes and windows in `source/generated/impl/`, and the start function `main.cpp` calls.

You can install Roux as a VS Code extension by installing `Roux/dist/roux-vscpde-<version>.vsix` or install it as a Jetbrains plugin by installing `Roux/dist/roux-jetbrains-<version>.zip`.

## The test app

One window, ***MainWindow***, in RetroFuturaGUI's *FlatDesign* Aesthetic, with a title bar (title, drag, minimize, maximize, close) and a main menu whose buttons load a
scene:
- ***Colorful Pop*** (a window featuring the [*Colorful Pop* aesthetic](https://aesthetics.fandom.com/wiki/Colorful_Pop))
- ***Text***: A scene to test text: sample scripts and flow directions, fonts, colors per state, outline, shadow and glows, raster, fog, glass and images or masks in the glyphs.
- ***Widget shapes***: A scene to test widget shapes: corner radii, cut corners, skew, border width and gap, background and border colors and raster, images, glass, pixelation, CRT lines, fog, drop shadow and glows, on a Button, CheckBox, Slider, ComboBox and ProgressBar.
- ***Scroll views***: A ScrollView with layers of buttons stacked along Z (or X or Y) and a nested ScrollView, a scroll bar per axis (Z included) and check boxes to switch each axis on and off.
- ***Graphs***: A LineDiagram of up to three generated or streamed series and a Histogram of binned samples, with their ranges, axes, point markers, colors, labels, hover read-outs and bar styles.
- ***Window*** (desktop only): The window's own corner radii, cut corners, skew, frame width, the gap between frame and scenes, and its colors; a second window to open, dock to any edge and undock.
- ***Controller***: Every value of the first connected game controller, live: its buttons, stick graphs, trigger bars and details in StringLists, a cube the sticks, shoulders and directional pad move and turn, a camera the right stick turns around it, and two sliders for the rumble. A second page shows the Wii Remote: its camera's dots, acceleration, MotionPlus turning, rumble, and a 3D view of where it is in front of the sensor bar with its path. A third page lays out a GameCube controller.
- ***Effects***: Pictures on their own, in backgrounds and in a border, beside rasters, fog and text effects, without controls, to compare how the platforms draw them.
- ***Text boxes***: Text boxes of one line and of several: empty with a placeholder, a text longer than its box, a number that other text turns invalid, one with its own colors and caret, and a disabled one.
- ***Television*** (GameCube only, its first scene): Widescreen, progressive scan and 50 or 60 Hz, switched while the app runs. A new signal is taken back after ten seconds unless you keep it.
- ***Y2K Futurism***: A Scene featuring the [*Y2K Futurism* aesthetic](https://aesthetics.fandom.com/wiki/Y2K_Futurism) (WIP).
- ***Synthwave***: A Scene featuring the Synthwave aesthetic, a flight through a wireframe valley toward a setting sun (WIP).
- **Markup:** `source/code/Windows/MainWindow.bechaml`, `source/code/Scenes/*.bechaml`.


## Building by hand

Run ***Generate*** first whenever `Project.bechaml` changed. On Windows, run CMake from the Visual Studio developer
environment (`vcvars64.bat`), or the compiler can't find its headers and libraries.

Windows:

```
cmake -S . -B build/Windows-Debug -G Ninja -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows -DTARGETPLATFORM=x64-windows -DROUX_PLATFORM=Windows -DCMAKE_BUILD_TYPE=Debug
cmake --build build/Windows-Debug
build/Windows-Debug/DemoApp.exe
```

Linux:

(implementation might be slightly behind)

```
cmake -S . -B build/Linux-Debug -G Ninja -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-linux -DTARGETPLATFORM=x64-linux -DROUX_PLATFORM=Linux -DCMAKE_BUILD_TYPE=Debug
cmake --build build/Linux-Debug
./build/Linux-Debug/DemoApp
```

For a release build, use `Release` in the folder name and in `-DCMAKE_BUILD_TYPE`.

## The shared library for C#, Python and Rust

Set the platform's language in `Project.bechaml` (Roux's Project tab) to C#, Python or Rust and run Generate: the build then makes the shared library `DemoAppNative` and runs the language's steps at
the end of `CMakeLists.txt` (copying the binding file and the build output into `source/code/CSharpProject`,
`source/code/RustProject` or `source/code/Python`).
