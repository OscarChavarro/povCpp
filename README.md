# POV-Ray 1.0 — Modern C++ Rewrite

A faithful rewrite of [POV-Ray 1.0 (1992)](https://www.povray.org/) in modern C++.
The renderer is **100% compatible** with the original POV-Ray 1 scene description language and
produces **pixel-identical output** to the reference implementation across the full original
scene test suite (108 scenes).

| `iortest.pov` — refraction / IOR | `car.pov` — sample scene |
|:---:|:---:|
| ![iortest](doc/iortest.png) | ![car](doc/car.png) |

## What it is

POV-Ray 1 is a classic recursive ray tracer from 1992. This project reimplements the same
rendering algorithm and scene parser from scratch in idiomatic modern C++, replacing the
original monolithic C translation unit with a layered, object-oriented architecture while
preserving every visible behaviour: same primitives, same solid-texture pipeline, same
lighting model, same numerical output.

**Compatibility guarantees:**
- Scene files written for POV-Ray 1 render without modification. Both `color` and `colour`
  spellings are accepted everywhere in `.pov` files, as in the original.
- Output images are bit-for-bit identical to those produced by the reference build, verified
  with ImageMagick's `AE` (absolute error) metric against a golden image corpus.

## Features

**Geometry primitives**
- Sphere, box, infinite plane
- Quadric surfaces (general second-degree equation)
- Poly / quartic surfaces (higher-degree polynomial shapes)
- Blob (implicit metaball-style surfaces with configurable threshold)
- Height field (GIF, POT, TGA elevation maps)
- Triangle and smooth triangle (Phong normal interpolation)
- Bicubic Bézier patch
- CSG: union, intersection, difference, composite

**Solid textures**
- Procedural patterns: checker, marble, wood, granite, agate, bozo, onion, leopard,
  spotted, gradient
- Procedural bumps: ripples, waves, bumps, dents, wrinkles, bumpy1/2/3
- Image-based: `image_map` (planar, spherical, cylindrical, toroidal mapping),
  `bump_map`, `material_map`
- Color maps with linear interpolation

**Lighting & shading**
- Phong and Blinn-Phong specular highlights
- Lambertian diffuse
- Ambient light
- Point lights and spotlights with `falloff`, `tightness`, and `radius`
- Hard shadows
- Mirror reflection (recursive ray tracing)
- Refraction / transmission with index of refraction and Snell's law
- Exponential atmospheric fog

**Image output**
- Targa (TGA) — primary output format
- Raw dump (`.dis`) — scanline-based intermediate format
- IFF (Amiga) and raw RGB
- PNG (`+fn`), the default one with `--vulkan`

**Rendering on the GPU**
- `--vulkan` renders the same scenes with Vulkan 1.4 compute shaders, without
  a window; see [doc/vulkanRaytracer.md](doc/vulkanRaytracer.md)

## Architecture

The codebase is organised around five root packages inside `src`: `app`, `common`,
`environment`, `io`, and `render`. Dependencies mostly flow downward from orchestration
(`app`) to parsing / domain modelling (`io`, `environment`) and finally to the rendering
kernel (`render`) plus shared support code (`common`, external `vitral_base` and
`vitral_raycasting`). Geometry, CSG, bounds and ray-casting bodies live in the local `raycasting` extension;
the local environment contains the application scene extension and POV materials.

The diagram below predates the VITRAL extraction and was generated using
[dependencyGraphAnalyzer](https://github.com/OscarChavarro/dependencyGraphAnalyzer).

![Architecture diagram](doc/architectureDiagram.png)

<table>
  <thead>
    <tr>
      <th>Meta-layer</th>
      <th>Layer</th>
      <th>Package</th>
      <th>Responsibility</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td style="background-color:#f28682;color:#000;padding:8px">app</td>
      <td><strong>Application</strong></td>
      <td><code>src/app</code></td>
      <td><code>main.cpp</code> and <code>PovRayApplication</code> coordinate CLI parsing, file lookup, scene loading, renderer setup, and final image output; <code>src/app/options</code> contains the command-line parser</td>
    </tr>
    <tr>
      <td style="background-color:#ffff8f;color:#000;padding:8px">io</td>
      <td><strong>IO — POV-Ray scene input</strong></td>
      <td><code>src/io/pov</code></td>
      <td>Tokenizer, parser context, and specialised recursive-descent parsers for camera, geometry, lights, materials, declarations, and scene-level directives; these parsers build render-time objects directly rather than producing a separate AST</td>
    </tr>
    <tr>
      <td style="background-color:#ffff8f;color:#000;padding:8px">io</td>
      <td><strong>IO — Runtime support and image formats</strong></td>
      <td><code>src/io</code></td>
      <td><code>src/io/binaryIo</code> resolves include / asset paths, <code>src/io/context</code> stores mutable runtime state such as stop flags and max trace depth, and <code>src/io/image</code> implements <code>ImageOutput</code> backends for TGA, PNG, GIF, IFF, raw dump, and raw RGB data</td>
    </tr>
    <tr>
      <td style="background-color:#9bfc8c;color:#000;padding:8px">environment</td>
      <td><strong>Environment</strong></td>
      <td><code>src/environment</code></td>
      <td><code>Scene : SimpleScene</code> adds POV render settings and default-material lifetime management to the shared scene. Materials, pigments and normal evaluators remain application-specific. Bodies, geometry and CSG come from the local raycasting extension; base interfaces, lights and camera records come from VITRAL.</td>
    </tr>
    <tr>
      <td style="background-color:#7d7ef8;color:#000;padding:8px">render</td>
      <td><strong>Render</strong></td>
      <td><code>src/render</code></td>
      <td><code>RenderEngine</code> owns the trace loop, tile scheduling, adaptive antialiasing, per-thread workers, and output staging; <code>PovRenderContext</code> exposes immutable scene/config access plus shared statistics and texture services</td>
    </tr>
    <tr>
      <td style="background-color:#7d7ef8;color:#000;padding:8px">render</td>
      <td><strong>Shaders</strong></td>
      <td><code>src/render/shaders</code></td>
      <td>One class per shading step (ambient, direct light, Lambert, Phong, Blinn-Phong, shadowing, reflection, refraction, fog, bump handling) plus <code>TraceService</code>, the callback interface shaders use to request secondary rays without depending on <code>RenderEngine</code> directly</td>
    </tr>
    <tr>
      <td style="background-color:#7d7ef8;color:#000;padding:8px">render</td>
      <td><strong>Baked scene</strong></td>
      <td><code>src/render/bakedScene</code></td>
      <td>Pre-computes per-primitive intersection coefficients (planes, quadrics) and flattened CSG traversal structures once at render start, so the hot per-ray trace loop works against this cache instead of re-deriving geometry data on every ray; also implements ray-segment CSG combination and the Roth-style first-hit CSG traversal</td>
    </tr>
    <tr>
      <td style="background-color:#7d7ef8;color:#000;padding:8px">render</td>
      <td><strong>GPU raytracer</strong></td>
      <td><code>src/render/vulkan14</code></td>
      <td>Implementation of <code>DeviceRaytracer</code> with compute shaders: packs the parsed scene into the tables of VITRAL's <code>vulkan14</code> module, adds the CSG, materials and shading of POV in its own shaders, and hands the image to the same output classes</td>
    </tr>
    <tr>
      <td style="background-color:#99fcfe;color:#000;padding:8px">base</td>
      <td><strong>Common</strong></td>
      <td><code>src/common</code></td>
      <td>Small cross-cutting support code; today this is mostly configuration constants and the statistics subsystem used by both parsing and rendering</td>
    </tr>
    <tr>
      <td style="background-color:#99fcfe;color:#000;padding:8px">base</td>
      <td><strong>Base library</strong></td>
      <td><code>VITRAL/cpp/base/src/main/vsdk/toolkit</code></td>
      <td>Vitral toolkit: linear algebra (<code>Vector3Dd</code>, <code>Matrix4x4d</code>), image buffers, I/O primitives</td>
    </tr>
    <tr>
      <td style="background-color:#99fcfe;color:#000;padding:8px">base</td>
      <td><strong>Solid textures</strong></td>
      <td><code>VITRAL/cpp/base/src/main/vsdk/toolkit/media/solidTexture</code></td>
      <td>Solid texture evaluation (procedural noise, image-to-solid-texture projection), indexed palette images, image-map sampling</td>
    </tr>
    <tr>
      <td style="background-color:#99fcfe;color:#000;padding:8px">base</td>
      <td><strong>Processing</strong></td>
      <td><code>VITRAL/cpp/base/src/main/vsdk/toolkit/mathCore/numericalAnalysis/polynomial</code></td>
      <td>Sturm-sequence polynomial root solver used by quartics and polys</td>
    </tr>
  </tbody>
</table>

At runtime, `PovRayApplication` parses the command line into
`PovRayRendererConfiguration`, `FileLocator`, and `Scene`, then invokes the POV-Ray
parsers in `src/io/pov` to populate geometry, lights, materials, and camera data. The
renderer then traces the resulting `Scene` either serially or by dividing the image into
tiles. For each hit, `RayShaderPipeline` dispatches the shading stages, while reflection,
refraction, and shadow queries go back through `TraceService` so the shader code stays
decoupled from the top-level iterative trace loop in `RenderEngine`.

## Building

### Prerequisites

| Tool | Minimum version | Notes |
|---|---|---|
| C++ compiler | GCC 11 or Clang 14 | C++11 required |
| CMake | 3.16 | |
| ImageMagick | 6 or 7 | Required for `testAgainstGoldenImages.sh` and `viewImages.sh` |
| Vulkan SDK (loader, headers and `glslc`) | 1.4 | Optional, required for `--vulkan`; `-DPOVRAY_WITH_VULKAN=OFF` leaves it out |
| Python 3 with NumPy and Pillow | any recent | Optional, required for `testVulkan.py` |
| clang-tidy + clang-format | any recent | Optional, required for `lint.sh` |
| gcovr or lcov + genhtml | any | Optional, required for coverage reports |

### Linux / macOS

```bash
# 1. Clone
git clone https://github.com/OscarChavarro/povCpp.git
cd povCpp

# 2. Build (Vitral is cloned into ~/VITRAL/vitral the first time, see below)
./scripts/compile.sh -DVITRAL_BUILD_TESTS=OFF

# The binary is placed at build/povray
```

VITRAL is not copied into this repository. The `vitral_base` library and its
headers come from a checkout of [Vitral](https://github.com/OscarChavarro/vitral):
`VITRAL_HOME` (given with `-DVITRAL_HOME=<folder>` or as an environment
variable), by default `~/VITRAL/vitral`. When the folder does not exist, CMake
clones it there with git, as a partial clone of the folders the build needs
(`cmake/Vitral.cmake`). No Vitral version is pinned: a clean build (a new
build folder) brings the checkout to the latest commit of Vitral's `main`
when that is a fast-forward of a checkout on `main` without local changes
(`-DVITRAL_UPDATE=OFF` turns it off); any other checkout is used as it is. The library
is built inside the PovRay build tree, so building PovRay does not overwrite
VITRAL's own library.
See [the convergence plan](doc/vitralPlan.md) for the migration sequence.

### Running a scene

```bash
./build/povray \
    +l/path/to/include \
    +i scene.pov \
    +o output.tga \
    +w1280 +h800
```

Common options (inherited from the original POV-Ray 1 command-line interface):

| Option | Meaning |
|---|---|
| `+i<file>` | Input scene file |
| `+o<file>` | Output image file |
| `+l<path>` | Include search path |
| `+w<n>` | Image width in pixels |
| `+h<n>` | Image height in pixels |
| `-d` | Disable display output |
| `-v` | Verbose mode |
| `+ft` | Output format: Targa |
| `+x` | Enable early exit on error |
| `--vulkan` | Render on the GPU; PNG output unless `+f` says otherwise |

## Scripts

All scripts live in `scripts/` and are run from the repository root.

### `clean.sh`
Removes the `build/` and `output/` directories, generated `.tga` files, and editor
temporary files. Run this before a fresh build.

```bash
./scripts/clean.sh
```

### `compile.sh`
Configures and builds with CMake using all available CPU cores. Accepts any extra CMake
flags as arguments (forwarded verbatim to `cmake -S . -B build`). After a successful build,
copies `compile_commands.json` to the root for IDE and linter use.

```bash
./scripts/compile.sh
# With extra flags:
./scripts/compile.sh -DCMAKE_BUILD_TYPE=Debug
```

### `renderAll.sh`
Renders the full test suite of 108 `.pov` scenes drawn from the original POV-Ray 1
distribution, organised in four groups:

| Directory | Description |
|---|---|
| `etc/level1/` | Basic primitives, simple lighting, introductory textures |
| `etc/level2/` | CSG, height fields, spotlights, atmospheric effects |
| `etc/level3/` | Complex multi-object scenes (car, chess set, teapot, ionic column…) |
| `etc/math/` | Mathematical surfaces — quartics, Bézier patches, parametric shapes |

All scenes run in parallel and output TGA files to `output/`.

```bash
./scripts/renderAll.sh
```

### `testAgainstGoldenImages.sh`
Compares every generated `.tga` in `output/` against the reference corpus in
`../referenceTestImages/` using ImageMagick's `AE` (absolute pixel error) metric.
Exits with a non-zero status if any image differs or is missing.

```bash
./scripts/testAgainstGoldenImages.sh
# Expected output: Test passed.
```

### `renderAllVulkan.sh`
Renders the 108 scenes with `--vulkan` into `outputVulkan/`, without comparing them. The
argument is the number of scenes at the same time; the default one, 8, was the fastest in an
RTX 3060. All of them at once take twice the time and almost 12 GB of GPU memory.

```bash
./scripts/renderAllVulkan.sh         # or: renderAllVulkan.sh 4
```

### `testVulkan.py`
Renders the 108 scenes with `--vulkan` into `outputVulkan/` and compares them with the
golden images, within the limits of each scene in `scripts/vulkanLimits.txt`. The metrics are
the ones of `scripts/imageSimilarity.py` of VITRAL (`VITRAL_HOME`).

```bash
./scripts/testVulkan.py              # all; or: testVulkan.py level1/shapes math/torus
```

### `lint.sh`
Runs `clang-tidy` and `clang-format` against source files matched by a path or regex.
Two modes:

```bash
# Static analysis only (does not modify files):
./scripts/lint.sh --check src/render/.*

# Apply automatic fixes and reformat:
./scripts/lint.sh --fix src/render/.*
```

Override the check set or format style via environment variables:
```bash
LINT_CHECKS='modernize-*' ./scripts/lint.sh --fix src/.*
```

### `viewImages.sh`
Builds a side-by-side comparison (reference | generated | diff) for every scene and
displays the result in the terminal using [Sixel](https://en.wikipedia.org/wiki/Sixel)
graphics. Requires a Sixel-capable terminal (e.g. iTerm2, mlterm, xterm -ti vt340).

```bash
./scripts/viewImages.sh
```

### `renderAllWithCoverage.sh`
Recompiles the project with `gcov` instrumentation, runs the full render suite, and
generates an HTML coverage report under `build/coverage/index.html`. Requires `gcovr`
(preferred) or `lcov` + `genhtml`.

```bash
./scripts/renderAllWithCoverage.sh
open build/coverage/index.html
```

### `parseCoverage.sh`
Parses each `.pov` scene file through the tokenizer/parser only (no rendering) and
reports which scenes parse successfully. Useful for quickly iterating on parser changes.

```bash
./scripts/parseCoverage.sh
```

## Full verification workflow

```bash
./scripts/clean.sh
./scripts/compile.sh
./scripts/renderAll.sh
./scripts/testAgainstGoldenImages.sh
```

A passing run prints `Test passed.` with zero failures across all 108 scenes.

## Project objectives

The [design objectives assessment](doc/designObjectives.md) tracks the current strengths,
risks, and planned architectural improvements against these goals.

- **Education.** The primary goal is to serve as a learning resource for computer graphics
  courses. The codebase is intentionally structured so that each algorithm — BVH traversal,
  CSG evaluation, texture projection, the Phong shading model, Snell's law refraction — can
  be studied in isolation. A curated set of reference getMaterials is included in `doc/references/`,
  and specific sections of the source code are annotated with citations that link directly to
  the relevant pages of those texts.

- **Vulkan rendering variant.** The same scenes are rendered on the GPU with `--vulkan`,
  using the CPU renderer as the functional specification.

- **Case study for the Vitral library.** This project also acts as a real-world integration
  test for [Vitral](https://github.com/OscarChavarro/vitral), a companion C++ toolkit that
  provides the linear algebra, image buffer, and I/O primitives used here. Both projects share
  the same design principles and evolve together.

- **Fun.** POV-Ray is one of the most entertaining programs ever written. Watching a
  mathematically correct image of a glass teapot or a Steiner surface materialise one
  scanline at a time never gets old.

- **Tribute.** This project is dedicated to the original POV-Ray Team — David Buck,
  Aaron Collins, and all contributors who, in 1992, shipped a free, portable, cross-platform
  ray tracer of remarkable quality and made it available to the world. Their work has inspired
  countless developers and remains a landmark in the history of computer graphics. The
  [original POV-Ray 1 author list and contribution notes](doc/references/originalPovray1Authors.md)
  preserve the credits recovered from the original source comments.

The `raycasting` library is maintained locally in this repository during architecture
alignment. It depends on `vitral_base`; VITRAL does not depend on it. Geometry and
scene implementation convergence is reserved for a separate plan.
