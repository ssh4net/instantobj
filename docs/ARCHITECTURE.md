# InstantOBJ Architecture

This document summarizes the internal architecture of **InstantOBJ** ([`include/rapidobj/rapidobj.hpp`](../include/rapidobj/rapidobj.hpp)).

---

## 1. Adaptive Two-Pass Direct-to-Result Parser

Classic parallel `.obj` loaders parse file chunks into per-thread temporary `std::vector` buffers and merge them afterwards, peaking at **2×–3×** final output RAM and doubling DRAM traffic.

InstantOBJ uses an **Adaptive Two-Pass Direct-to-Result** architecture for files above the small-file threshold:

1. **Small-file fast path:** Tiny files bypass thread-pool startup and multi-pass overhead, running directly on the caller thread.
2. **Pass 1 (Parallel SIMD Count & Bounds Scan):**
   - Workers scan 64-byte blocks in parallel to count exact element totals per chunk (`v`, `vt`, `vn`, `c`, faces, face vertices, lines, points, shapes, material/smoothing runs) and detect whether negative relative indices exist.
   - A fast prefix sum computes exact write offsets into the final `Result` arrays.
3. **Single Exact Allocation:**
   - Every output `Array<T>` is allocated **once** to its exact final size (either via `new T[n]` or the user's `BufferAllocator` with `BufferKind` tagging and `>= 16B` alignment).
   - Anonymous heap usage stays at **`1.00×`** final output size.
4. **Pass 2 (Parallel Direct Write):**
   - Workers parse directly into their disjoint slices of the final `Result` buffers—zero locks, zero atomics, zero merge copies.
   - For large outputs (`>= 32 MiB`) on x86-64, writes are staged in 64-byte L1-resident scratch buffers and flushed with non-temporal streaming stores (`_mm512_stream_si512` / `_mm256_stream_si256` / `_mm_stream_si128`) to eliminate Write-Allocate DRAM read traffic. On Apple Silicon, direct write-back stores are used (benchmarked faster than `stnp` on M-series unified memory).
   - `ParseOptions` is specialized via a compile-time `kHasOptions` template flag so default parsing pays zero branch overhead.

### Low-RAM & Memory-Mapped I/O

- **POSIX (`Linux` / `macOS`):** Uses read-only `mmap`. When host physical RAM is below `4×` file size, Pass 1 periodically calls `madvise(..., MADV_DONTNEED)` behind the scan cursor to keep resident file pages bounded without thrashing swap.
- **Windows:** Uses `CreateFileMapping` / `MapViewOfFile`, automatically switching to rolling chunked views for very large files or low-memory systems.
- **Streams & Buffers:** Seekable `std::istream` streams use the multi-threaded direct engine; `ParseBuffer` operates zero-copy on caller memory.

---

## 2. Multi-ISA SIMD & SWAR Primitives

InstantOBJ carries its own zero-dependency SIMD layer rather than requiring external SIMD libraries:

| Component | x86-64 | ARM64 | Dispatch |
|---|---|---|---|
| **Pass 1 64B Block Scanner** (`\n`, whitespace LUT, `-`) | AVX-512BW / AVX2 / SSE2 | NEON (`vqtbl1q_u8` + `vpaddq_u8`) | Runtime CPUID+XGETBV (x86-64) |
| **Non-Temporal Streaming Stores & Fills** | AVX-512 / AVX2 / SSE2 | Direct WB / NEON | Runtime CPUID+XGETBV (x86-64) |
| **All-Triangles Check (`IsAllTrianglesFast`)** | AVX-512BW / AVX2 / SSE2 | NEON (`vminvq_u8`) | Runtime CPUID+XGETBV (x86-64) |
| **Triangle Fast-Path (`NonDigitMask64`)** | AVX-512BW / AVX2 / SSE2 | NEON | Compile-time |
| **Newline Scan (`FindNewlineFast`)** | AVX-512BW / AVX2 / SSE2 | NEON | Compile-time |
| **8-Digit Integer & Float Parsing** | 64-bit SWAR (`ParseFastInt` / `ParseFastFloat`) | 64-bit SWAR | Portable (all little-endian) |

- **Bit-Exact IEEE-754 Parsing:** `ParseFastFloat` handles common fixed-point coordinates in 64-bit SWAR with exact IEEE-754 rounding and falls back to the embedded `fast_float` implementation for scientific notation, long mantissas, or subnormal edge cases—guaranteeing identical 32-bit float bits across all platforms and compilers.

---

## 3. Zero-Atomic GPU Mesh Builder (`BuildGpuMesh`)

`BuildGpuMesh` converts multi-indexed OBJ topology (`position_index` / `texcoord_index` / `normal_index`) into unified GPU-ready vertex and index streams:

1. **Deterministic Vertex Unification (No Atomics):**
   - For small-to-medium meshes (`<= 65,536` positions): direct-slot L2-resident open addressing.
   - For huge meshes (`> 65,536` positions): parallel **64-bucket spatial partitioning** by `position_index`, deduplicating each bucket independently in parallel with bounded RAM, followed by deterministic prefix-sum compaction.
2. **Compact GPU Attribute Packing:**
   - Positions: `float3` or 16-byte padded `float4` (`w = 1.0f`).
   - Normals: `float3` or 4-byte `OctahedralS16` (`int16_t[2]` snorm16). Optional area-weighted smooth normal generation when normals are absent.
   - Texcoords: `float2` or 4-byte IEEE-754 `Float16x2`.
   - Colors: `float3` or 4-byte `Rgba8Unorm`.
   - Indices: `uint16_t` when `vertex_count <= 65,535` and `prefer_uint16_indices` is enabled, otherwise `uint32_t`.
3. **Submesh Bucketing & Bounds:**
   - Groups triangles by `(shape, material_id)` (or merged globally) and computes per-submesh and global AABB + bounding sphere.
4. **Parallel Meshlet Generation (`64v / 124t`):**
   - Processes submeshes in parallel using an L1-sized per-meshlet vertex hash table (`64` unique vertices, `124` triangles default) and computes per-meshlet bounding spheres plus quantized `int8_t` backface culling cones (`GpuMeshletBounds`).

---

## 4. Parallel Bounded-RAM Exporter (`WriteFile` / `WriteStream` / `WriteBuffer`)

- **65,536-Item Chunk Batching:** Attributes and faces are formatted in parallel across worker threads into reusable per-worker buffers, flushed sequentially in deterministic chunk order to keep scratch RAM strictly `O(max_threads)` even on 1.5+ GiB exports.
- **Fast Number Formatting:**
  - Integers use a 2-digit lookup table.
  - `FloatFormat::Auto` / `Shortest` uses `std::to_chars(float)` (Ryu / Dragonbox) for shortest bit-exact IEEE-754 round-trip across MSVC STL, `libstdc++`, and `libc++`.
  - `FloatFormat::Fixed` / `FixedPadded` uses a fast pure-integer decimal formatter for typical coordinate magnitudes with safe fallback for extreme ranges.
  - `FloatFormat::Scientific` emits explicit scientific notation (`std::chars_format::scientific`) for both `.obj` and `.mtl` files.
- **Zero-Copy OS Sinks:** `WriteFile` writes directly through Win32 `WriteFile` / POSIX `write` in 2 MiB batches without `std::ofstream` locale/buffering overhead.
