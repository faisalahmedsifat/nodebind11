# 🚀 NodeBind11 Performance Benchmarks

## Executive Summary

| Benchmark | JS Time | C++ Time | Speedup | Notes |
|:---|:---|:---|:---|:---|
| **Matrix Mult (500×500)** | 836ms | 83ms | **10.1x** | Cache-friendly dense compute |
| **JSON Parse (simdjson)** | 497ms | 67ms | **6.3x** | SIMD-optimized algorithm |
| **Image Resize (stb)** | 9ms | 5ms | **1.8x** | Native library + zero-copy |
| **Audio DSP (Scalar)** | 1.08ms | 1.25ms | **0.86x** | V8 JIT is competitive! |
| **Audio DSP (AVX2)** | 1.08ms | 0.88ms | **1.23x** | Hand-tuned SIMD wins |
| **Parallel Batch (8-core)** | 459ms | 63ms | **7.3x** | Multi-threading FTW |

---

## Tier 1: Binding Overhead

```
Test                      | Runs     | Latency     | Throughput
--------------------------|----------|-------------|------------
JS: noop()                | 10M      | 3.16 ns/op  | 316 M/s
C++: noop()               | 10M      | 178 ns/op   | 5.6 M/s
JS: add(1, 2)             | 10M      | 9.24 ns/op  | 108 M/s
C++: add(1, 2)            | 10M      | 239 ns/op   | 4.2 M/s
```

**Insight**: The "Boundary Tax" is ~200ns per call. This is negligible for bulk operations but significant for micro-operations.

---

## Tier 1.5: Callback Overhead

```
Test                      | Runs     | Latency      | Throughput
--------------------------|----------|--------------|------------
C++ invokeVoid()          | 100K     | 741 ns/op    | 1.35 M/s
C++ invokeCompute()       | 100K     | 1661 ns/op   | 0.60 M/s
C++ transform(100 items)  | 10K      | 71844 ns/op  | 0.01 M/s
```

**Insight**: Calling JS from C++ via `std::function` adds ~750ns overhead per call. For array transforms, the per-element callback overhead dominates.

---

## Tier 2: Compute-Intensive

### Matrix Multiplication (N=500)
```
JS Time (Native Loop): 836ms
C++ Time (std::vector): 83ms
⚡ Speedup: 10.1x
```

### JSON Parsing (simdjson)
```
Payload: ~500KB nested JSON (100 iterations)
JS Time (JSON.parse): 497ms
C++ Time (simdjson):  67ms
⚡ Speedup: 6.3x
```

### Image Resize (stb_image_resize)
```
Operation: 1000×1000 → 500×500 (Bilinear)
JS Time (Nearest Neighbor): 9ms
C++ Time (Zero-Copy ImageView): 5ms
⚡ Speedup: 1.8x
```

---

## Tier 3: Real-Time Audio DSP (The Killer Demo)

**Scenario**: 1000-band EQ + Reverb, 128 samples/block, 10,000 blocks

| Implementation | Latency/Block | vs JS | Notes |
|:---|:---|:---|:---|
| **JavaScript** | 1.081 ms | baseline | V8 TurboFan JIT |
| **C++ Scalar** | 1.252 ms | 0.86x | GCC -O3 -ffast-math |
| **C++ AVX2 SIMD** | **0.876 ms** | **1.23x** | 8-filter parallel |

### Why V8 is Competitive (Scalar)
- V8's TurboFan JIT generates equivalent SSE code to GCC -O3
- Both produce scalar `mulss`/`addss` instructions
- IIR filter dependency prevents sample-level SIMD

### Why AVX2 Wins
- Processes 8 filters simultaneously using `_mm256_fmadd_ps`
- Structure-of-Arrays (SoA) layout for SIMD-friendly access
- 125 groups × 128 samples (vs 1000 filters × 128 samples)

---

## When to Use NodeBind11

### ✅ Use Native Bindings When
- **Compute-intensive**: Matrix ops, signal processing, ML inference
- **Algorithmic advantage**: simdjson, native libraries (OpenCV, FFmpeg)
- **SIMD optimization**: Hand-tuned AVX2/AVX-512 code
- **Zero-copy buffers**: Large audio/image data
- **Existing C++ ecosystem**: Wrapping mature libraries

### ❌ Stick with JavaScript When
- Simple arithmetic loops (V8 is excellent)
- Prototyping (faster iteration)
- Cross-platform without native deps
- Small data transformations

---

## Key Learnings

1. **V8 is incredibly fast** - Don't blindly rewrite in C++
2. **Boundary overhead (~200ns) is negligible** for bulk work
3. **Zero-copy is essential** for buffer-heavy workloads
4. **SIMD requires manual intrinsics** - GCC won't auto-vectorize IIR filters
5. **Compiler flags matter** - Always use `-O3 -march=native -ffast-math`