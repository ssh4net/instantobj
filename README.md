# InstantOBJ

[![Standard](https://img.shields.io/badge/standard-C%2B%2B17%20%7C%20C%2B%2B20-blue)](https://en.wikipedia.org/wiki/C%2B%2B17)
[![License](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)
![Platform](https://img.shields.io/badge/platform-windows%20%7C%20macos%20%7C%20linux%20%7C%20wasm-blue)
[![Build Status](https://github.com/ssh4net/instantobj/actions/workflows/build.yml/badge.svg?event=push)](https://github.com/ssh4net/instantobj/actions/workflows/build.yml)

**InstantOBJ** is a high-performance, zero-dependency, single-header C++17/20 library for **parsing**, **GPU-preparing**, and **exporting** [Wavefront `.obj` / `.mtl`](https://en.wikipedia.org/wiki/Wavefront_.obj_file) 3D geometry files.

> **Fork Notice:** InstantOBJ (`ssh4net/instantobj`) is an **independent, disconnected fork** of [RapidOBJ](https://github.com/guybrush77/rapidobj) originally created by Slobodan Pavlic (MIT License). It is developed independently and does not track upstream PRs or release cadence, while intentionally keeping **100% drop-in source and CMake compatibility** with RapidOBJ (`#include "rapidobj/rapidobj.hpp"`, `namespace rapidobj`, `find_package(RapidObj)`, `rapidobj::rapidobj`).

- [About](#about)
  - [What's Different from Upstream RapidOBJ](#whats-different-from-upstream-rapidobj)
- [Benchmarks](#benchmarks)
- [Integration](#integration)
  - [Prerequisites](#prerequisites)
  - [Manual Integration](#manual-integration)
  - [CMake Integration](#cmake-integration)
- [API](#api)
  - [Parsing (`ParseFile`, `ParseStream`, `ParseBuffer`)](#parsing)
  - [ParseOptions & Custom Allocators](#parseoptions--custom-allocators)
  - [MaterialLibrary & Load Policy](#materiallibrary--load-policy)
  - [Triangulate](#triangulate)
  - [GPU Mesh Preparation (`BuildGpuMesh`)](#gpu-mesh-preparation-buildgpumesh)
  - [Exporting (`WriteFile`, `WriteStream`, `WriteBuffer`, `WriteMtl*`)](#exporting)
- [Data Layout](#data-layout)
  - [Result](#result)
  - [Attributes](#attributes)
  - [Shape, Mesh, Lines, Points](#shape)
  - [Materials](#materials)
- [Examples](#examples)
- [Architecture, SIMD & Platform Support](#architecture-simd--platform-support)
- [Attribution & Third-Party Resources](#attribution--third-party-resources)

---

## About

Wavefront `.obj` is a text format from the early 1990s: huge meshes take gigabytes of ASCII text, parse slowly in traditional loaders, and still require expensive post-processing (triangulation, vertex deduplication, attribute packing, bounds, meshlets) before a modern GPU API can render them.

InstantOBJ turns `.obj`/`.mtl` I/O into a memory-bandwidth-class operation on modern CPUs—scaling from tiny assets to multi-gigabyte scans on both high-RAM workstations and memory-constrained systems (such as 8 GiB ARM boards)—while staying a **single header with zero external dependencies**.

### What's Different from Upstream RapidOBJ

| Area | Upstream RapidOBJ | InstantOBJ (`ssh4net/instantobj`) |
|---|---|---|
| **Parsing Engine** | Multi-threaded chunked parse + per-thread merge buffers | **Adaptive Two-Pass Direct-to-Result** engine writing directly to final output arrays (`1.00×` anonymous heap RAM) + small-file zero-overhead fast path |
| **SIMD & Number Parsing** | Scalar + `fast_float` | Portable **AVX-512BW / AVX2 / SSE2** (runtime CPUID dispatch on x86-64) + **ARM64 NEON** scanners, non-temporal L1-staged DRAM stores, 4-op **SWAR** int/float parsers, SIMD triangle fast path |
| **Low-RAM Handling** | Loads full file + temporary copies | Memory-mapped I/O (`mmap` / chunked `MapViewOfFile`) with Pass 1 `MADV_DONTNEED` page eviction on low-RAM hosts |
| **Parse Control & Zero-Copy** | Fixed parse behavior | `ParseBuffer`, `ParseOptions` (skip unused attributes/materials/smoothing, flip UV `v`, fused triangulation, `max_threads`), and `BufferAllocator` (`BufferKind`-tagged 16B-aligned custom / bump-arena allocation) |
| **GPU Mesh Builder** | `Triangulate()` only | **`BuildGpuMesh()`**: deterministic zero-atomic vertex deduplication, compact SoA formats (`OctahedralS16`, `Float16x2`, `Rgba8Unorm`, `float4` positions, `uint16`/`uint32` indices), smooth normal generation, material submesh bucketing + AABB/sphere bounds, and parallel `64v/124t` **meshlets + backface culling cones** |
| **OBJ / MTL Exporter** | None (loader only) | **`WriteFile` / `WriteStream` / `WriteBuffer`** + **`WriteMtl*`**: parallel bounded-RAM exporter with explicit `FloatFormat` (`Auto`, `Shortest` lossless IEEE-754 f32, `Fixed`, `FixedPadded`, `Scientific`), full Phong + PBR + `TextureOption` `.mtl` serialization |
| **Determinism & Build Quality** | Standard builds | Bit-exact IEEE-754 determinism verified across x86-64 (MSVC, Clang, GCC) and ARM64 (Apple M4, Cortex-A76); strict warnings-as-errors (`/W4 /WX`, `-Wall -Wextra -Wpedantic -Werror`) by default |

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for implementation details.

---

## Benchmarks

On an AMD Ryzen 9 5950X (16C/32T, Linux ext4 cached, Clang 20 `-O3 -march=native`):

| Dataset | InstantOBJ `ParseFile` | Upstream RapidOBJ | `fast_obj` | InstantOBJ `Parse+BuildGpuMesh` | Blender 5.3.1 `wm.obj_import` |
|---|---:|---:|---:|---:|---:|
| **`sponza.obj`** (5.35 MiB, 66.5K tris) | **1.91 ms** (2.74 GB/s) | 4.65 ms (2.43× slower) | 7.73 ms (4.05×) | **9.07 ms** (10.6 MiB RSS) | 31.28 ms (470 MiB RSS) |
| **`20210601-ME-500K.obj`** (54.57 MiB, 499K tris) | **12.09 ms** (4.41 GB/s) | 25.89 ms (2.14× slower) | 57.27 ms (4.74×) | **33.30 ms** (90.8 MiB RSS) | 188.86 ms (625 MiB RSS) |
| **`ME_MLT_TEXTURES_9UDIM.obj`** (901 MiB, 11.45M tris) | **117.47 ms** (7.49 GB/s) | 302.11 ms (2.57× slower) | 1,197 ms (10.2×) | **394.20 ms** (1.68 GiB RSS*) | 4,994 ms (3.58 GiB RSS) |
| **`ME_MLT_TEXTURES_9UDIM_U.obj`** (1.44 GiB, 16.0M tris) | **174.72 ms** (8.03 GB/s) | 411.64 ms (2.36× slower) | 1,628 ms (9.32×) | **305.15 ms** (2.29 GiB RSS*) | 8,156 ms (5.20 GiB RSS) |

* Peak parse throughput across tested hardware reaches **11.44 GB/s on Apple M4 NEON**, **8.03 GB/s on Ryzen 9 5950X** (**7.82 GB/s** even in portable x86-64 builds without `-march=native`), **7.40 GB/s on AMD Zen 4 AVX-512BW**, and **2.03 GB/s on Raspberry Pi 5 (Cortex-A76 NEON)**.
* `BuildGpuMesh` reaches **146.5M–159.3M tri/s** (`100–113 ms` for 16M triangles / 11.75M vertices) on 1:1 meshes and **37.9M tri/s** (`302 ms` for 11.45M triangles) on full UV-seam deduplication meshes.
* Parallel `WriteFile` with double-buffered async I/O reaches **2.53 GB/s** on Windows NVMe (**535.7 ms** for a lossless 1.39 GiB / 16M-triangle export; **519.5 ms** at `Fixed p=6`).

See [docs/BENCHMARKS.md](docs/BENCHMARKS.md) for the complete methodology, apples-to-apples Blender 5.3.1 export results, GPU mesh numbers, and multi-architecture fleet data.

---

## Integration

InstantOBJ keeps the original header path (`rapidobj/rapidobj.hpp`), C++ namespace (`rapidobj::`), and CMake package/target names (`RapidObj` / `rapidobj::rapidobj`) so existing RapidOBJ users can migrate as a drop-in replacement without editing source files.

### Prerequisites

A C++17 (or C++20) compiler:
- GCC 8 or higher
- Clang 7 or higher (or AppleClang)
- MSVC 19.14 or higher

If using CMake, CMake 3.20 or higher is required. First-party targets in this repository enable warnings as errors by default (`/W4 /WX` on MSVC, `-Wall -Wextra -Wpedantic -Werror` on GCC/Clang/AppleClang).

### Manual Integration

Copy [`include/rapidobj/rapidobj.hpp`](include/rapidobj/rapidobj.hpp) into your project's include path and include it directly:

```cpp
#include "rapidobj/rapidobj.hpp"
```

Compile with `-std=c++17` (or `-std=c++20` / `/std:c++17`). On Linux, link `-pthread`:

```bash
g++ -std=c++17 -O3 my_src.cpp -pthread -o my_app
```

> **Note:** On x86-64, hot Pass 1/Pass 2 scanners (`ScanDirectPass1`, `FindNewlineFast`, `NonDigitMask64`), non-temporal streaming stores, triangulation checks, GPU bounds, and `F16C` half-float packing all use runtime CPUID/XGETBV dispatch to automatically select AVX-512BW / AVX2 / F16C even in portable builds without `-march=native`. Compiling with `-march=native` (or `/arch:AVX2`) additionally inlines `FindNewlineFast` and `NonDigitMask64` directly at call sites.

> **GCC 8:** Link `-lstdc++fs` (`std::filesystem` moved into `libstdc++` in GCC 9).

> **Emscripten (WebAssembly):** Compile and link with `-pthread`, `-sPTHREAD_POOL_SIZE=<n>`, and `-sALLOW_MEMORY_GROWTH=1` (plus `-sNODERAWFS=1` under Node.js):
> ```bash
> em++ -std=c++17 my_src.cpp -pthread -sPTHREAD_POOL_SIZE=<n> -sALLOW_MEMORY_GROWTH=1 -o my_app.js
> ```

### CMake Integration

#### FetchContent (Recommended)

```cmake
include(FetchContent)

FetchContent_Declare(instantobj
    GIT_REPOSITORY https://github.com/ssh4net/instantobj.git
    GIT_TAG        master)

FetchContent_MakeAvailable(instantobj)

target_link_libraries(my_app PRIVATE rapidobj::rapidobj)
```

#### Subdirectory (Embedded)

```cmake
add_subdirectory(thirdparty/instantobj)
target_link_libraries(my_app PRIVATE rapidobj::rapidobj)
```

#### External / Installed Package

```bash
cmake -B build -DCMAKE_INSTALL_PREFIX=${HOME}/local .
cmake --build build
cmake --install build
```

Then in your project's `CMakeLists.txt`:

```cmake
find_package(RapidObj REQUIRED HINTS $ENV{HOME}/local/lib/cmake)
target_link_libraries(my_app PRIVATE rapidobj::rapidobj)
```

Optional CMake cache variables:
- `RAPIDOBJ_BuildTests` (`OFF` by default) — builds unit & functional tests (`ctest`)
- `RAPIDOBJ_BuildTools` (`OFF` by default) — builds benchmark & comparison tools
- `RAPIDOBJ_BuildExamples` (`OFF` by default) — builds example binaries
- `RAPIDOBJ_INCLUDE_DIR` / `RAPIDOBJ_CMAKE_DIR` — custom install destinations

---

## API

All public symbols live in `namespace rapidobj`.

### Parsing

#### `ParseFile`

Loads and parses a Wavefront `.obj` file from disk using memory-mapped I/O (with automatic low-RAM streaming and small-file fast path).

```cpp
Result ParseFile(
    const std::filesystem::path& obj_filepath,
    const MaterialLibrary&       mtl_library = MaterialLibrary::Default());

Result ParseFile(
    const std::filesystem::path& obj_filepath,
    const MaterialLibrary&       mtl_library,
    const ParseOptions&          options);
```

#### `ParseStream`

Parses `.obj` data from any `std::istream`. Seekable streams use the fast multi-threaded direct engine; non-seekable streams fall back to sequential buffering.

```cpp
Result ParseStream(
    std::istream&          obj_stream,
    const MaterialLibrary& mtl_library = MaterialLibrary::Default());

Result ParseStream(
    std::istream&          obj_stream,
    const MaterialLibrary& mtl_library,
    const ParseOptions&    options);
```

#### `ParseBuffer`

Parses an in-memory `.obj` byte span with zero file I/O (ideal for virtual filesystems, archives, or network buffers).

```cpp
Result ParseBuffer(
    std::string_view       obj_data,
    const MaterialLibrary& mtl_library = MaterialLibrary::Default(),
    const ParseOptions&    options     = ParseOptions{});
```

---

### `ParseOptions` & Custom Allocators

`ParseOptions` lets you skip unneeded data during Pass 1/Pass 2, fuse common transforms, bound thread count, and route every output `Array<T>` into a custom allocator or GPU staging arena.

```cpp
struct ParseOptions final {
    bool            skip_texcoords  = false; // Omit 'vt' and set texcoord_index = -1
    bool            skip_normals    = false; // Omit 'vn' and set normal_index = -1
    bool            skip_colors     = false; // Omit per-vertex RGB colors
    bool            skip_smoothing  = false; // Omit Mesh::smoothing_group_ids
    bool            skip_materials  = false; // Omit Mesh::material_ids and skip .mtl loading
    bool            skip_lines      = false; // Omit polyline ('l') primitives
    bool            skip_points     = false; // Omit point ('p') primitives
    bool            flip_texcoord_v = false; // Flip UV v -> 1.0f - v during parse (Vulkan/Metal/D3D)
    bool            triangulate     = false; // Fuse Triangulate() into the parse call
    size_t          max_threads     = 0;     // 0 = auto (std::thread::hardware_concurrency)
    BufferAllocator allocator       = {};    // Optional custom allocator for output Array<T> buffers
};
```

#### `BufferKind` & `BufferAllocator`

Every large output array in `Result` and `GpuMesh` is allocated through `BufferAllocator` when provided, tagged with its semantic `BufferKind` and guaranteed at least 16-byte alignment (`max(alignof(T), 16)`):

```cpp
enum class BufferKind : uint8_t {
    // Result buffers
    Positions, Texcoords, Normals, Colors,
    MeshIndices, MeshFaceVertices, MeshMaterialIds, MeshSmoothingGroupIds,
    LineIndices, LineVertices, PointIndices,
    // GpuMesh buffers
    GpuPositions, GpuNormals, GpuTexcoords, GpuColors, GpuIndices,
    GpuMeshlets, GpuMeshletVertices, GpuMeshletTriangles, GpuMeshletBounds,
};

struct BufferAllocator final {
    using AllocateFn   = void* (*)(size_t bytes, size_t alignment, BufferKind kind, void* user_data) noexcept;
    using DeallocateFn = void (*)(void* ptr, size_t bytes, size_t alignment, BufferKind kind, void* user_data) noexcept;

    AllocateFn   allocate{};
    DeallocateFn deallocate{}; // May be nullptr for bump/staging arenas
    void*        user_data{};

    explicit operator bool() const noexcept { return allocate != nullptr; }
};
```

- Setting `deallocate = nullptr` is explicitly supported for **bump / linear staging arenas** (e.g., mapped GPU upload buffers in Vulkan, Metal 4, Direct3D 12, or wrappers like NoGraphicsAPI).
- If `allocate` returns `nullptr`, parsing/building cleans up cleanly and returns `std::errc::not_enough_memory` in `error.code`.

---

### `MaterialLibrary` & Load Policy

Controls how `.mtl` files referenced by `mtllib` are located and loaded.

```cpp
enum class Load { Mandatory, Optional };

struct MaterialLibrary final {
    static MaterialLibrary Default();
    static MaterialLibrary Default(Load policy);
    static MaterialLibrary SearchPath(std::filesystem::path path, Load policy = Load::Mandatory);
    static MaterialLibrary SearchPaths(std::vector<std::filesystem::path> paths, Load policy = Load::Mandatory);
    static MaterialLibrary String(std::string_view text);
    static MaterialLibrary Ignore();
};
```

- `Default()` — For `ParseFile`, searches the `.obj` file's parent directory (`Load::Mandatory`). For `ParseStream`/`ParseBuffer`, skips `.mtl` file loading while still populating `Mesh::material_ids`.
- `Default(Load::Optional)` — Continues without error if the `.mtl` file is missing (`Result::materials` stays empty; `Mesh::material_ids` still receives sequential IDs).
- `SearchPath(path, policy)` / `SearchPaths(paths, policy)` — Searches relative (to the `.obj` directory) or absolute folders in order.
- `String(text)` — Parses inline `.mtl` text directly from memory.
- `Ignore()` — Ignores all `mtllib`/`usemtl` directives (`materials` and `material_ids` remain empty).

---

### `Triangulate`

Triangulates all polygon faces (`num_face_vertices > 3`) in `result.shapes` using a SIMD all-triangles early exit, fast quad splitting, and `earcut` for general concave n-gons.

```cpp
bool Triangulate(Result& result);
```

Returns `true` on success; on error, returns `false` and populates `result.error`.

---

### GPU Mesh Preparation (`BuildGpuMesh`)

Converts a parsed `Result` into GPU-ready, de-duplicated Structure-of-Arrays (SoA) vertex/index buffers, material submeshes, spatial bounds, and optional meshlets—designed for modern graphics APIs (Vulkan, Metal, Direct3D 12, WebGPU) with zero extra dependencies.

```cpp
GpuMesh BuildGpuMesh(const Result& result, const GpuMeshOptions& options = GpuMeshOptions{});
```

#### `GpuMeshOptions`

```cpp
enum class GpuNormalFormat   : uint8_t { Float3, OctahedralS16 }; // 12 B/v or 4 B/v snorm16
enum class GpuTexcoordFormat : uint8_t { Float2, Float16x2 };     //  8 B/v or 4 B/v binary16
enum class GpuColorFormat    : uint8_t { Float3, Rgba8Unorm };    // 12 B/v or 4 B/v RGBA8

struct GpuMeshOptions final {
    GpuNormalFormat   normal_format               = GpuNormalFormat::Float3;
    GpuTexcoordFormat texcoord_format             = GpuTexcoordFormat::Float2;
    GpuColorFormat    color_format                = GpuColorFormat::Float3;
    bool              pad_positions_to_vec4       = false; // true -> float4 (w = 1.0f) for 16B alignment / raytracing
    bool              prefer_uint16_indices       = true;  // Uses indices16 when vertex_count <= 65535
    bool              split_by_material           = true;  // Groups draw ranges into GpuSubmesh per material
    bool              merge_shapes                = false; // Merges all shapes into unified submeshes
    bool              generate_normals_if_missing = false; // Area-weighted smooth normals if Result has no normals
    bool              build_meshlets              = false; // Generates meshlet descriptors, local tris & backface cones
    uint32_t          max_meshlet_vertices        = 64;    // Typical HW sweet spot: 64 vertices
    uint32_t          max_meshlet_triangles       = 124;   // Typical HW sweet spot: 124 (or 126) triangles
    size_t            max_threads                 = 0;     // 0 = auto
    BufferAllocator   allocator                   = {};    // Optional custom / GPU staging allocator
};
```

#### `GpuMesh` Output

```cpp
struct GpuBounds final {
    float aabb_min[3]{};
    float aabb_max[3]{};
    float sphere_center[3]{};
    float sphere_radius{};
};

struct GpuSubmesh final {
    uint32_t  shape_index{};
    int32_t   material_id{ -1 };
    uint32_t  first_index{};
    uint32_t  index_count{};
    uint32_t  first_meshlet{};
    uint32_t  meshlet_count{};
    GpuBounds bounds{};
};

struct GpuMeshlet final {
    uint32_t vertex_offset;   // Offset into GpuMesh::meshlet_vertices
    uint32_t triangle_offset; // Byte offset into GpuMesh::meshlet_triangles (3 bytes/tri)
    uint32_t vertex_count;
    uint32_t triangle_count;
};

struct GpuMeshletBounds final {
    float  center[3];
    float  radius;
    float  cone_apex[3];
    float  cone_cutoff;       // cos(angle + pi/2); >= 1.0 means degenerate / do not cull
    int8_t cone_axis_s8[3];   // Quantized snorm8 cone axis
    int8_t cone_cutoff_s8;    // Quantized snorm8 cutoff
};

struct [[nodiscard]] GpuMesh final {
    uint32_t vertex_count{};
    uint32_t index_count{};
    uint32_t position_stride_floats{ 3 }; // 3 or 4

    Array<float>    positions;
    Array<float>    normals_f32;
    Array<int16_t>  normals_oct16;
    Array<float>    texcoords_f32;
    Array<uint16_t> texcoords_f16;
    Array<float>    colors_f32;
    Array<uint8_t>  colors_rgba8;

    Array<uint32_t> indices32;
    Array<uint16_t> indices16;

    std::vector<GpuSubmesh> submeshes;
    GpuBounds               bounds{};

    Array<GpuMeshlet>       meshlets;
    Array<uint32_t>         meshlet_vertices;
    Array<uint8_t>          meshlet_triangles;
    Array<GpuMeshletBounds> meshlet_bounds;

    Error error{};
};
```

- **Deterministic across thread counts & ISAs:** `BuildGpuMesh` produces bit-identical vertex order, indices, packed attributes, and meshlet layouts regardless of `max_threads` or CPU architecture (verified across Apple M4, AMD Zen 4, Intel Xeon, and Windows x86-64).

---

### Exporting

Fast parallel, deterministic Wavefront `.obj` and `.mtl` serialization with bounded `O(max_threads)` scratch memory.

```cpp
Error WriteFile(
    const std::filesystem::path& obj_filepath,
    const Result&                result,
    const WriteOptions&          options = WriteOptions{});

Error WriteStream(
    std::ostream&       obj_stream,
    const Result&       result,
    const WriteOptions& options = WriteOptions{});

Error WriteBuffer(
    std::string&        out_obj,
    const Result&       result,
    const WriteOptions& options = WriteOptions{});

Error WriteMtlFile(
    const std::filesystem::path& mtl_filepath,
    const Materials&             materials,
    bool                         use_crlf        = false,
    FloatFormat                  float_format    = FloatFormat::Auto,
    uint8_t                      float_precision = 0);

Error WriteMtlStream(
    std::ostream&    mtl_stream,
    const Materials& materials,
    bool             use_crlf        = false,
    FloatFormat      float_format    = FloatFormat::Auto,
    uint8_t          float_precision = 0);

Error WriteMtlBuffer(
    std::string&     out_mtl,
    const Materials& materials,
    bool             use_crlf        = false,
    FloatFormat      float_format    = FloatFormat::Auto,
    uint8_t          float_precision = 0);
```

#### `FloatFormat` & `WriteOptions`

```cpp
enum class FloatFormat : uint8_t {
    Auto,        // Shortest exact IEEE-754 when float_precision == 0; trimmed fixed when 1..9
    Shortest,    // Shortest exact IEEE-754 f32 round-trip (fixed or scientific, whichever is shorter)
    Fixed,       // Non-scientific decimal with trailing fractional zeros trimmed (default precision 6 if 0)
    FixedPadded, // Non-scientific decimal with exact decimal places zero-padded (default precision 6 if 0)
    Scientific,  // Explicit scientific notation (shortest exact if float_precision == 0, else 1..9 fractional digits)
};

struct WriteOptions final {
    bool        write_texcoords = true;
    bool        write_normals   = true;
    bool        write_colors    = true;
    bool        write_smoothing = true;
    bool        write_materials = true;
    bool        write_lines     = true;
    bool        write_points    = true;
    bool        flip_texcoord_v = false;
    bool        use_crlf        = false;
    FloatFormat float_format    = FloatFormat::Auto;
    uint8_t     float_precision = 0; // 0 = shortest (Auto/Shortest/Scientific) or 6 (Fixed/FixedPadded); 1..9 = digits
    std::string mtl_filename    = {}; // Empty = auto sibling "<stem>.mtl" when write_materials && !materials.empty()
    size_t      max_threads     = 0;  // 0 = auto
};
```

- **Lossless IEEE-754 f32 round-trip:** With the default `FloatFormat::Auto` and `float_precision = 0` (or `FloatFormat::Shortest`), every `float` parses back to the exact same 32-bit IEEE-754 bit pattern while typically shrinking verbose `.obj` files by 3%–28%.
- **Legacy DCC compatibility:** Use `FloatFormat::Fixed` / `FixedPadded` if a downstream tool rejects scientific notation, or `FloatFormat::Scientific` if a downstream tool expects explicit exponents.
- **Complete `.mtl` export:** `WriteFile` automatically writes the companion `.mtl` file (including Phong parameters, PBR extensions `Pr`/`Pm`/`Ps`/`Pc`/`Pcr`/`aniso`/`anisor`/`norm`, and all `TextureOption` flags) whenever `write_materials` is `true` and `result.materials` is non-empty.

---

## Data Layout

### `Result`

`Result` holds the parsed `.obj` and `.mtl` data in flat contiguous arrays (`Array<T>`).

![rapidobj::Result](data/images/docs/result-light.png#gh-light-mode-only)
![rapidobj::Result](data/images/docs/result-dark.png#gh-dark-mode-only)

### `Attributes`

Four flat `Array<float>` buffers (only `positions` is mandatory; others may be empty):

- `Attributes::positions` — `{ x, y, z }` per vertex (`v`)
- `Attributes::texcoords` — `{ u, v }` per texcoord (`vt`)
- `Attributes::normals` — `{ x, y, z }` per normal (`vn`)
- `Attributes::colors` — `{ r, g, b }` per vertex (vertex color extension on `v`)

### `Shape`

Each `Shape` has a `name`, a polyhedral `Mesh`, polylines (`Lines`), and point clouds (`Points`):

- **`Mesh`**:
  - `indices` (`Array<Index>`) — Flat face vertex indices (`position_index`, `texcoord_index`, `normal_index`; `-1` when absent)
  - `num_face_vertices` (`Array<uint8_t>`) — Vertex count per face (`3` = triangle, `4` = quad, ..., `255`)
  - `material_ids` (`Array<int32_t>`) — Material index per face (`-1` when unassigned)
  - `smoothing_group_ids` (`Array<uint32_t>`) — Smoothing group per face (`0` = off)
- **`Lines`**:
  - `indices` (`Array<Index>`) — Polyline vertex indices
  - `num_line_vertices` (`Array<int32_t>`) — Vertex count per polyline
- **`Points`**:
  - `indices` (`Array<Index>`) — Point vertex indices

### `Materials`

`Result::materials` is a `std::vector<Material>` supporting standard Wavefront `.mtl` parameters, PBR extensions, and full `TextureOption` modifiers.

<details>
<summary><i>Show full Material & TextureOption parameter tables</i></summary>

#### Standard Material Parameters

| Parameter | Keyword | Type | Description |
|---|---|---|---|
| `ambient` | `Ka` | `Float3` | Ambient reflectance |
| `diffuse` | `Kd` | `Float3` | Diffuse reflectance |
| `specular` | `Ks` | `Float3` | Specular reflectance |
| `transmittance` | `Kt` | `Float3` | Transparency |
| `emission` | `Ke` | `Float3` | Emissive coefficient |
| `shininess` | `Ns` | `float` | Specular exponent |
| `ior` | `Ni` | `float` | Index of refraction |
| `dissolve` | `d` | `float` | Dissolve / opacity |
| `illum` | `illum` | `int` | Illumination model |
| `ambient_texname` / `_texopt` | `map_Ka` | `std::string` / `TextureOption` | Ambient texture |
| `diffuse_texname` / `_texopt` | `map_Kd` | `std::string` / `TextureOption` | Diffuse texture |
| `specular_texname` / `_texopt` | `map_Ks` | `std::string` / `TextureOption` | Specular texture |
| `specular_highlight_texname` / `_texopt` | `map_Ns` | `std::string` / `TextureOption` | Specular highlight texture |
| `bump_texname` / `_texopt` | `map_bump` | `std::string` / `TextureOption` | Bump map texture |
| `displacement_texname` / `_texopt` | `disp` | `std::string` / `TextureOption` | Displacement texture |
| `alpha_texname` / `_texopt` | `map_d` | `std::string` / `TextureOption` | Alpha texture |
| `reflection_texname` / `_texopt` | `refl` | `std::string` / `TextureOption` | Reflection texture |

#### PBR Extension Parameters

| Parameter | Keyword | Type | Description |
|---|---|---|---|
| `roughness` | `Pr` | `float` | Surface roughness |
| `metallic` | `Pm` | `float` | Surface metalness |
| `sheen` | `Ps` | `float` | Soft grazing reflection |
| `clearcoat_thickness` | `Pc` | `float` | Clearcoat layer thickness |
| `clearcoat_roughness` | `Pcr` | `float` | Clearcoat layer roughness |
| `anisotropy` | `aniso` | `float` | Anisotropic specular strength |
| `anisotropy_rotation` | `anisor` | `float` | Anisotropy rotation |
| `roughness_texname` / `_texopt` | `map_Pr` | `std::string` / `TextureOption` | Roughness texture |
| `metallic_texname` / `_texopt` | `map_Pm` | `std::string` / `TextureOption` | Metalness texture |
| `sheen_texname` / `_texopt` | `map_Ps` | `std::string` / `TextureOption` | Sheen texture |
| `emissive_texname` / `_texopt` | `map_Ke` | `std::string` / `TextureOption` | Emissive texture |
| `normal_texname` / `_texopt` | `norm` | `std::string` / `TextureOption` | Tangent-space normal map |

#### `TextureOption`

| Parameter | Keyword | Type | Description |
|---|---|---|---|
| `type` | `-type` | `TextureType` | Mapping type (`None`, `Sphere`, `CubeTop`..`CubeRight`) |
| `sharpness` | `-boost` | `float` | Mip-map sharpness boost |
| `brightness` / `contrast` | `-mm` | `float` | Base / gain modifiers |
| `origin_offset` | `-o` | `Float3` | Texture origin offset |
| `scale` | `-s` | `Float3` | Texture scale |
| `turbulence` | `-t` | `Float3` | Texture turbulence |
| `texture_resolution` | `-texres` | `int` | Texture resolution |
| `clamp` | `-clamp` | `bool` | Clamp texel coordinates |
| `imfchan` | `-imfchan` | `char` | Channel selector |
| `blendu` / `blendv` | `-blendu` / `-blendv` | `bool` | Horizontal / vertical blending |
| `bump_multiplier` | `-bm` | `float` | Bump map multiplier |

</details>

---

## Examples

### 1. Drop-In RapidOBJ Parsing & Triangulation

```cpp
#include "rapidobj/rapidobj.hpp"
#include <iostream>

int main()
{
    rapidobj::Result result = rapidobj::ParseFile("/path/to/model.obj");
    if (result.error) {
        std::cerr << result.error.code.message() << " (line " << result.error.line_num << ")\n";
        return EXIT_FAILURE;
    }

    if (!rapidobj::Triangulate(result)) {
        std::cerr << result.error.code.message() << '\n';
        return EXIT_FAILURE;
    }

    size_t triangles = 0;
    for (const auto& shape : result.shapes) {
        triangles += shape.mesh.num_face_vertices.size();
    }

    std::cout << "Shapes: " << result.shapes.size()
              << ", Materials: " << result.materials.size()
              << ", Triangles: " << triangles << '\n';
}
```

### 2. Direct-to-GPU Compact Mesh + Meshlets

```cpp
#include "rapidobj/rapidobj.hpp"

rapidobj::ParseOptions parse_opts{};
parse_opts.flip_texcoord_v = true; // Vulkan / Metal / D3D UV origin
parse_opts.skip_smoothing  = true;

rapidobj::Result parsed = rapidobj::ParseFile("scene.obj", rapidobj::MaterialLibrary::Default(rapidobj::Load::Optional), parse_opts);
if (!parsed.error) {
    rapidobj::GpuMeshOptions gpu_opts{};
    gpu_opts.normal_format               = rapidobj::GpuNormalFormat::OctahedralS16;
    gpu_opts.texcoord_format             = rapidobj::GpuTexcoordFormat::Float16x2;
    gpu_opts.color_format                = rapidobj::GpuColorFormat::Rgba8Unorm;
    gpu_opts.generate_normals_if_missing = true;
    gpu_opts.build_meshlets              = true;

    rapidobj::GpuMesh gpu = rapidobj::BuildGpuMesh(parsed, gpu_opts);
    // Upload gpu.positions, gpu.normals_oct16, gpu.texcoords_f16,
    // gpu.indices16/indices32, gpu.submeshes, and gpu.meshlets directly to GPU buffers.
}
```

### 3. Fast Parallel `.obj` / `.mtl` Export

```cpp
#include "rapidobj/rapidobj.hpp"

rapidobj::WriteOptions write_opts{};
write_opts.float_format    = rapidobj::FloatFormat::Shortest; // Lossless IEEE-754 f32 round-trip
write_opts.write_materials = true;                            // Also writes companion .mtl

rapidobj::Error err = rapidobj::WriteFile("output.obj", parsed, write_opts);
```

---

## Architecture, SIMD & Platform Support

### Supported Operating Systems & Architectures

- **Windows** (x86-64, ARM64 — MSVC, Clang/clang-cl)
- **Linux** (x86-64, ARM64 — GCC, Clang with `libstdc++` or `libc++`)
- **macOS** (Apple Silicon ARM64, x86-64 — AppleClang)
- **Emscripten** (WebAssembly with `-pthread`)

### SIMD Coverage

- **x86-64:** Runtime CPUID + XGETBV dispatch for **AVX-512BW** and **AVX2**, with **SSE2** baseline fallback.
- **ARM64:** Native **NEON** (`vceqq_u8`, `vqtbl1q_u8`, `vpaddq_u8`, `vminvq_u8`).
- **Portable SWAR:** 64-bit register 8-digit integer & float parsing across all little-endian targets.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for a deep dive into the two-pass engine, memory model, and determinism guarantees.

---

## Attribution & Third-Party Resources

InstantOBJ is a disconnected fork of [RapidOBJ](https://github.com/guybrush77/rapidobj) (`Copyright (c) 2024 Slobodan Pavlic`), distributed under the [MIT License](LICENSE).

Embedded / test / tooling third-party components:
- [earcut.hpp](https://github.com/mapbox/earcut.hpp) — polygon triangulation (embedded in header)
- [fast_float](https://github.com/fastfloat/fast_float) — fallback exact IEEE-754 decimal float parsing (embedded in header)
- [CMake](https://cmake.org/) — build automation
- [doctest](https://github.com/onqtam/doctest), [cereal](https://uscilab.github.io/cereal/), [cxxopts](https://github.com/jarro2783/cxxopts), [xxHash](https://github.com/Cyan4973/xxHash), [tinyobjloader](https://github.com/tinyobjloader/tinyobjloader), [fast_obj](https://github.com/thisistherk/fast_obj) — used only in optional tests and benchmark tools (not required to use the header)
- [McGuire Computer Graphics Archive](https://casual-effects.com/data/) — reference 3D scenes
