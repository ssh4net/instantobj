# InstantOBJ Benchmarks

This document reports verified performance and memory measurements for **InstantOBJ** (`ssh4net/instantobj`), followed by the original upstream RapidOBJ historical benchmark charts for reference.

---

## 1. Head-to-Head Comparison (Import, GPU Mesh, Export)

### Test Environment

- **CPU / RAM:** AMD Ryzen 9 5950X (16C / 32T), 62 GiB DDR4
- **OS / Filesystem:** Linux (WSL2) on native `ext4` (`/tmp`, warm OS page cache; fresh subprocess per run for exact `ru_maxrss` Peak RSS; 99% idle host)
- **C++ Compilers & Flags:** `clang++ 20 -std=c++20 -O3 -march=native -DNDEBUG` (identical flags for all C++ libraries)
- **Engines Tested:**
  - **InstantOBJ** (`HEAD` `8850e11`)
  - **Upstream RapidOBJ** (`guybrush77/rapidobj` `master` `ccca162`)
  - **`fast_obj`** (vendored single-threaded C parser)
  - **Blender 5.3.1** (`bpy` C++ OBJ importer `wm.obj_import(validate_meshes=False)` and exporter `wm.obj_export(export_materials=True, export_uv=True, export_normals=False)`)

### Datasets

| Dataset | Size (MiB) | Vertices (`v`) | Faces / Triangles | Notes |
|---|---:|---:|---:|---|
| `sponza.obj` | 5.35 | 60,848 | 40,211 faces (66,450 tris) | 25 materials, mixed quads/tris, `v/vt` |
| `20210601-ME-500K.obj` | 54.57 | 249,854 | 499,245 tris | Photogrammetry scan (RealityScan), 17-digit scientific `v`, `v/vt` |
| `ME_MLT_TEXTURES_9UDIM.obj` | 901.21 | 5,725,973 | 11,446,716 tris | 9-UDIM high-res scan (Blender export), `v/vt` |
| `ME_MLT_TEXTURES_9UDIM_U.obj` | 1,437.09 | 11,753,382 | 16,000,947 tris | 16M-triangle MeshLab scan, CRLF, `v/vt` |

### Import / Parse Results

| Dataset | Engine / Mode | Time (ms) | Throughput | Peak RSS (MiB) | InstantOBJ Speedup |
|---|---|---:|---:|---:|---|
| **`sponza.obj`** | **InstantOBJ `ParseFile`** | **3.46** | **1.51 GB/s** | **11.3** | — |
| | Upstream RapidOBJ `ParseFile` | 4.65 | 1.12 GB/s | 25.9 | **1.34× faster**, 2.3× less RSS |
| | `fast_obj` | 7.73 | 0.68 GB/s | 8.8 | **2.23× faster** |
| | **InstantOBJ `Parse+Triangulate`** | **3.88** | **1.35 GB/s** | **11.2** | **1.73× faster** vs Upstream `Parse+Tri` (6.72 ms) |
| | **InstantOBJ `Parse+BuildGpuMesh`** | **7.91** | **0.66 GB/s** | **16.4** | **3.95× faster** & **28.6× less RAM** vs Blender |
| | Blender 5.3.1 `wm.obj_import` | 31.28 | 0.17 GB/s | 469.8 | **9.04×** (`ParseFile`) / **3.95×** (`BuildGpuMesh`) |
| **`20210601-ME-500K.obj`** | **InstantOBJ `ParseFile`** | **11.73** | **4.54 GB/s** | **80.1** | — |
| | Upstream RapidOBJ `ParseFile` | 25.89 | 2.06 GB/s | 185.9 | **2.21× faster**, 2.3× less RSS |
| | `fast_obj` | 57.27 | 0.93 GB/s | 45.3 | **4.88× faster** |
| | **InstantOBJ `Parse+Triangulate`** | **14.28** | **3.73 GB/s** | **80.3** | **1.91× faster** vs Upstream `Parse+Tri` (27.25 ms) |
| | **InstantOBJ `Parse+BuildGpuMesh`** | **57.82** | **0.92 GB/s** | **123.3** | **3.27× faster** & **5.1× less RAM** vs Blender |
| | Blender 5.3.1 `wm.obj_import` | 188.86 | 0.28 GB/s | 625.3 | **16.1×** (`ParseFile`) / **3.27×** (`BuildGpuMesh`) |
| **`ME_MLT_TEXTURES_9UDIM.obj`** | **InstantOBJ `ParseFile`** | **147.40** | **5.97 GB/s** | **1,536.2*** | — |
| | Upstream RapidOBJ `ParseFile` | 302.11 | 2.91 GB/s | 1,998.0 | **2.05× faster** |
| | `fast_obj` | 1,197.21 | 0.74 GB/s | 625.6 | **8.12× faster** |
| | **InstantOBJ `Parse+BuildGpuMesh`** | **891.35** | **0.99 GB/s** | **1,682.6*** | **5.60× faster** & **2.1× less RAM** vs Blender |
| | Blender 5.3.1 `wm.obj_import` | 4,993.78 | 0.18 GB/s | 3,580.7 | **33.9×** (`ParseFile`) / **5.60×** (`BuildGpuMesh`) |
| **`ME_MLT_TEXTURES_9UDIM_U.obj`** | **InstantOBJ `ParseFile`** | **195.80** | **7.17 GB/s** | **2,350.5*** | — |
| | Upstream RapidOBJ `ParseFile` | 411.64 | 3.41 GB/s | 2,977.9 | **2.10× faster** |
| | `fast_obj` | 1,627.61 | 0.86 GB/s | 899.1 | **8.31× faster** |
| | **InstantOBJ `Parse+Triangulate`** | **201.49** | **6.97 GB/s** | **2,350.5*** | **2.41× faster** vs Upstream `Parse+Tri` (486.17 ms) |
| | **InstantOBJ `Parse+BuildGpuMesh`** | **1,148.40** | **1.22 GB/s** | **2,452.7*** | **7.10× faster** & **2.1× less RAM** vs Blender |
| | Blender 5.3.1 `wm.obj_import` | 8,155.54 | 0.17 GB/s | 5,201.4 | **41.7×** (`ParseFile`) / **7.10×** (`BuildGpuMesh`) |

*\*Linux `ru_maxrss` note:* On this 62 GiB host (where RAM > 4× file size keeps low-RAM page eviction off), `ru_maxrss` counts read-only `mmap` file pages (`901 MiB` for `9UDIM`, `1,437 MiB` for `9UDIM_U`). Anonymous heap memory for the parsed result is only **~635 MiB** (`9UDIM`) and **~913 MiB** (`9UDIM_U`) — `1.00×` output size.

### Apples-to-Apples Export Results (`export_normals=False`)

None of the 4 input `.obj` files contain `vn` normals (`f v/vt` only), so Blender was invoked with `export_normals=False` to write the exact same vertex/UV/face data as InstantOBJ `WriteFile`.

| Dataset | Engine / Mode | Time (ms) | Write Rate | Output Size (MiB) | Peak RSS (MiB) | Notes |
|---|---|---:|---:|---:|---:|---|
| **`sponza.obj`** | **InstantOBJ `WriteFile` (`Fixed p=6` / `Shortest f32`)** | **23.55 / 25.97** | 0.19 / 0.17 GB/s | 4.50 | **10.8 / 11.4** | **1.19× / 1.08× faster**, 41× less RSS |
| | Blender 5.3.1 `wm.obj_export` | 28.08 | 0.13 GB/s | 3.81 | 464.3 | Deduplicates identical `vt` |
| **`20210601-ME-500K.obj`** | **InstantOBJ `WriteFile` (`Shortest f32` / `Fixed p=6`)** | **181.87 / 198.92** | 0.21 / 0.18 GB/s | 39.3 / 36.0 | **79.8 / 79.1** | **1.06×** (f32), 7.5× less RSS, lossless f32 |
| | Blender 5.3.1 `wm.obj_export` | 192.58 | 0.18 GB/s | 36.26 | 599.9 | Fixed `%.6f` |
| **`ME_MLT_TEXTURES_9UDIM.obj`** | **InstantOBJ `WriteFile` (`Fixed p=6` / `Shortest f32`)** | **1,586.7 / 2,796.5** | 0.55 / 0.31 GB/s | 897 / 897 | **1,534.7*** | **2.47× / 1.40× faster**, 2.3× less RSS |
| | Blender 5.3.1 `wm.obj_export` | 3,913.32 | 0.22 GB/s | 901.21 | 3,581.9 | Fixed `%.6f` |
| **`ME_MLT_TEXTURES_9UDIM_U.obj`** | **InstantOBJ `WriteFile` (`Shortest f32` / `Fixed p=6`)** | **3,338.7 / 4,142.2** | 0.41 / 0.32 GB/s | 1,390 / 1,337 | **2,350.5*** | WSL2 VHDX ~400 MB/s write cap (see NVMe below) |
| | Blender 5.3.1 `wm.obj_export` | 3,507.86 | 0.37 GB/s | 1,343.37 | 5,199.2 | Fixed `%.6f` |

### Native Windows NVMe Export (WD SN850X, Ryzen 9 5950X)

Without WSL2's virtual disk write ceiling, `WriteFile` scales directly with NVMe bandwidth:

| Dataset | Mode | Clang 20 Win | MSVC 19.52 | Write Rate | Output Size |
|---|---|---:|---:|---:|---:|
| `20210601-ME-500K.obj` | `Fixed p=6` | 58.74 ms | 58.74 ms | 0.60 GB/s | 36.02 MiB |
| `20210601-ME-500K.obj` | `Shortest` (exact f32) | 69.77 ms | 69.77 ms | 0.55 GB/s | 39.29 MiB |
| `ME_MLT_TEXTURES_9UDIM.obj` | `Fixed p=6` | **836.23 ms** | 848.91 ms | **1.05 GB/s** | 897.26 MiB |
| `ME_MLT_TEXTURES_9UDIM_U.obj` | `Fixed p=6` | **1,163.53 ms** | 1,216.09 ms | **1.12 GB/s** | 1,337.14 MiB |
| `ME_MLT_TEXTURES_9UDIM_U.obj` | `Shortest` (exact f32) | **1,472.34 ms** | 1,541.38 ms | **0.92 GB/s** | 1,389.93 MiB |

---

## 2. `BuildGpuMesh` Performance (Wave 6A — Ryzen 9 5950X, Clang 20)

Building deduplicated compact SoA buffers (`OctahedralS16` normals + hardware F16C/NEON `Float16x2` UVs + material submeshes + parallel SIMD bounds) and optional `64v/124t` meshlets + backface culling cones into a zero-free GPU bump arena:

| Dataset | Output Vertices / Tris | Compact SoA (`BuildGpuMesh`) | Compact SoA + Meshlets (`64v/124t`) | Output VRAM Footprint |
|---|---:|---:|---:|---:|
| `sponza.obj` (Apple M4 / Zen 4) | 61.4K v / 66.5K tri | **1.55 ms** (M4) / **1.37 ms** (Zen 4) | **5.44 ms** (M4) / **6.28 ms** (Zen 4) | 1.3 MiB (1.9 MiB w/ meshlets) |
| `20210601-ME-500K.obj` (UV-seam dedup) | 456.5K v / 499.2K tri | **11.59 ms** (43.1M tri/s) | **39.29 ms** (15,491 meshlets) | 12.7 MiB (18.6 MiB w/ meshlets) |
| `ME_MLT_TEXTURES_9UDIM.obj` (UV-seam dedup) | 9.96M v / 11.45M tri | **316.96 ms** (36.1M tri/s) | **628.97 ms** (428,022 meshlets) | 283.0 MiB (440.2 MiB w/ meshlets) |
| `ME_MLT_TEXTURES_9UDIM_U.obj` (1:1 identity) | 11.75M v / 16.00M tri | **160.38 ms** (**99.8M tri/s**) | **706.80 ms** (587,413 meshlets) | 362.5 MiB (579.0 MiB w/ meshlets) |

---

## 3. Multi-Architecture Hardware Fleet (`ParseFile`)

Verified bit-exact IEEE-754 output across all 5 architectures and compilers:

| Host / Architecture | SIMD ISA | Compiler | Dataset | Time (ms) | Throughput |
|---|---|---|---|---:|---:|
| **Apple M4** (10C, macOS APFS) | ARM64 NEON | AppleClang 21 | `sponza.obj` (5.35 MiB) | **0.79 ms** | **6.59 GB/s** |
| **Apple M4** (10C, macOS APFS) | ARM64 NEON | AppleClang 21 | `synth_529m.obj` (529 MiB) | **45.17 ms** | **11.44 GB/s** |
| **AMD Ryzen 9 5950X** (16C/32T, Windows) | x86-64 AVX2 | Clang 20 / MSVC 19.52 | `ME_MLT_TEXTURES_9UDIM_U.obj` (1.44 GiB) | **184.66 / 186.73 ms** | **7.60 / 7.52 GB/s** |
| **AMD Zen 4** (8C/16T, Linux tmpfs) | x86-64 AVX-512BW | Clang 20 | `synth_529m.obj` (529 MiB) | **69.84 ms** | **7.40 GB/s** |
| **AMD Zen 4** (8C/16T, Linux tmpfs) | x86-64 AVX-512BW | Clang 20 | `sponza.obj` (5.35 MiB) | **0.92 ms** | **5.67 GB/s** |
| **Intel Xeon E-2136** (6C/12T, Linux tmpfs) | x86-64 AVX2 | Clang 20 | `synth_310m.obj` (310 MiB) | **135.74 ms** | **2.23 GB/s** |
| **Raspberry Pi 5** (4C Cortex-A76, 8 GiB, Linux) | ARM64 NEON | Clang 20 | `synth_310m.obj` (310 MiB) | **149.02 ms** | **2.03 GB/s** |

---

## 4. Original Upstream RapidOBJ Benchmarks (Historical Reference)

The section below preserves the original benchmark suite published by upstream [guybrush77/rapidobj](https://github.com/guybrush77/rapidobj) (`7a86567`) comparing upstream RapidOBJ against `fast_obj` (`85778da`) and `tinyobjloader` (`2f94771`) on AMD Ryzen 9 7950X / Ubuntu 22.04.1 LTS / `g++-12 -O3 -DNDEBUG` (cold OS page cache, average of 10 runs).

<details>
<summary><i>Show original upstream RapidOBJ benchmark charts</i></summary>

<img align="left" hspace="10px" src="../data/images/Rungholt.jpg">

URL: https://casual-effects.com/g3d/data10/research/model/rungholt/rungholt.zip
Shapes: 84 · Triangles: 6,704,264 · Size on disk: 236,055,639 bytes

<br clear="left"/>

![rungholt.obj](../data/images/benchmarks/rungholt-light.svg#gh-light-mode-only)![rungholt.obj](../data/images/benchmarks/rungholt-dark.svg#gh-dark-mode-only)

<img align="left" hspace="10px" src="../data/images/Powerplant.jpg">

URL: https://casual-effects.com/g3d/data10/research/model/powerplant/powerplant.zip
Shapes: 21 · Triangles: 12,759,246 · Size on disk: 817,891,724 bytes

<br clear="left"/>

![powerplant.obj](../data/images/benchmarks/powerplant-light.svg#gh-light-mode-only)![powerplant.obj](../data/images/benchmarks/powerplant-dark.svg#gh-dark-mode-only)

<img align="left" hspace="10px" src="../data/images/SanMiguel.jpg">

URL: https://casual-effects.com/g3d/data10/research/model/San_Miguel/San_Miguel.zip
Shapes: 2,203 · Triangles: 9,980,699 · Size on disk: 1,143,041,382 bytes

<br clear="left"/>

![san-miguel.obj](../data/images/benchmarks/san-miguel-light.svg#gh-light-mode-only)![san-miguel.obj](../data/images/benchmarks/san-miguel-dark.svg#gh-dark-mode-only)

<img align="left" hspace="10px" src="../data/images/SpriteFright.jpg">

Shapes: 24,257 · Triangles: 28,501,624 · Size on disk: 2,564,449,006 bytes

<br clear="left"/>

![sprite-fright.obj](../data/images/benchmarks/sprite-fright-light.svg#gh-light-mode-only)![sprite-fright.obj](../data/images/benchmarks/sprite-fright-dark.svg#gh-dark-mode-only)

</details>
