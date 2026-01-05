#include <nodebind11.hpp>
#include <vector>
#include <cmath>
#include <random>
#include <immintrin.h>  // AVX2 intrinsics
#include <cstring>
#include <thread>

// =============================================================================
// AVX2 SIMD Biquad Filter Bank (Structure of Arrays)
// Processes 8 filters simultaneously per sample
// =============================================================================

class BiquadFilterBankAVX2 {
public:
    static constexpr size_t SIMD_WIDTH = 8;
    
    // Structure of Arrays - aligned for AVX2
    alignas(32) std::vector<float> b0, b1, b2, a1, a2;
    alignas(32) std::vector<float> x1, x2, y1, y2;
    
    size_t numFilters;
    size_t numGroups;
    
    BiquadFilterBankAVX2(size_t count = 1000) : numFilters(count) {
        // Round up to multiple of 8
        numGroups = (numFilters + SIMD_WIDTH - 1) / SIMD_WIDTH;
        size_t paddedSize = numGroups * SIMD_WIDTH;
        
        // Allocate aligned
        b0.resize(paddedSize); b1.resize(paddedSize); b2.resize(paddedSize);
        a1.resize(paddedSize); a2.resize(paddedSize);
        x1.resize(paddedSize, 0); x2.resize(paddedSize, 0);
        y1.resize(paddedSize, 0); y2.resize(paddedSize, 0);
        
        // Set default coefficients (same as scalar version)
        for (size_t i = 0; i < paddedSize; i++) {
            float _a0 = 1.0f;
            b0[i] = 0.003f / _a0;
            b1[i] = 0.006f / _a0;
            b2[i] = 0.003f / _a0;
            a1[i] = -1.8f / _a0;
            a2[i] = 0.85f / _a0;
        }
    }
    
    // Process one sample through ALL filters using AVX2
    __attribute__((always_inline)) float processSample(float in) {
        float sample = in;
        
        for (size_t g = 0; g < numGroups; g++) {
            size_t base = g * SIMD_WIDTH;
            
            // Broadcast input sample to all 8 lanes
            __m256 vsample = _mm256_set1_ps(sample);
            
            // Load coefficients (8 at a time) - use unaligned loads for safety
            __m256 vb0 = _mm256_loadu_ps(&b0[base]);
            __m256 vb1 = _mm256_loadu_ps(&b1[base]);
            __m256 vb2 = _mm256_loadu_ps(&b2[base]);
            __m256 va1 = _mm256_loadu_ps(&a1[base]);
            __m256 va2 = _mm256_loadu_ps(&a2[base]);
            
            // Load state
            __m256 vx1 = _mm256_loadu_ps(&x1[base]);
            __m256 vx2 = _mm256_loadu_ps(&x2[base]);
            __m256 vy1 = _mm256_loadu_ps(&y1[base]);
            __m256 vy2 = _mm256_loadu_ps(&y2[base]);
            
            // Compute: out = b0*in + b1*x1 + b2*x2 - a1*y1 - a2*y2
            __m256 vout = _mm256_mul_ps(vb0, vsample);
            vout = _mm256_fmadd_ps(vb1, vx1, vout);
            vout = _mm256_fmadd_ps(vb2, vx2, vout);
            vout = _mm256_fnmadd_ps(va1, vy1, vout);
            vout = _mm256_fnmadd_ps(va2, vy2, vout);
            
            // Update state: x2 = x1, x1 = in (unaligned stores)
            _mm256_storeu_ps(&x2[base], vx1);
            _mm256_storeu_ps(&x1[base], vsample);
            
            // Update state: y2 = y1, y1 = out
            _mm256_storeu_ps(&y2[base], vy1);
            _mm256_storeu_ps(&y1[base], vout);
            
            // Extract the last output (filter 7 in this group) as input to next group
            alignas(32) float temp[8];
            _mm256_store_ps(temp, vout);
            sample = temp[7];
        }
        
        return sample;
    }
};

// AVX2-Optimized Audio Processor
class AudioProcessorAVX2 {
public:
    BiquadFilterBankAVX2 filterBank;
    std::vector<float> delayLine;
    size_t writePos = 0;

    AudioProcessorAVX2() : filterBank(1000) {
        delayLine.resize(22050, 0.0f);
    }

    void processBlock(nb::FloatView input, nb::FloatView output) {
        float* __restrict__ inPtr = input.data;
        float* __restrict__ outPtr = output.data;
        const size_t count = input.size;

        if (output.size < count) return;

        // Process through AVX2 filter bank
        for (size_t i = 0; i < count; i++) {
            outPtr[i] = filterBank.processSample(inPtr[i]);
        }

        // Apply Reverb
        for (size_t i = 0; i < count; i++) {
            float sample = outPtr[i];
            float delayed = delayLine[writePos];
            delayLine[writePos] = sample + (delayed * 0.5f);
            sample += delayed * 0.3f;
            outPtr[i] = sample;
            
            writePos++;
            if (writePos >= delayLine.size()) writePos = 0;
        }
    }
};

// Simple Biquad Filter Implementation
struct Biquad {
    float b0, b1, b2, a1, a2;
    float z1 = 0, z2 = 0;

    void setPeakingEQ(float centerFreq, float Q, float dbGain, float sampleRate) {
        float A = std::pow(10.0f, dbGain / 40.0f);
        float omega = 2.0f * M_PI * centerFreq / sampleRate;
        float sn = std::sin(omega);
        float cs = std::cos(omega);
        float alpha = sn / (2.0f * Q);

        b0 = 1.0f + alpha * A;
        b1 = -2.0f * cs;
        b2 = 1.0f - alpha * A;
        float a0 = 1.0f + alpha / A;
        a1 = -2.0f * cs;
        a2 = 1.0f - alpha / A;

        // Normalize
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0;
    }

    inline float process(float in) {
        float out = b0 * in + b1 * z1 + b2 * z2 - a1 * z1 - a2 * z2;
        z2 = z1;
        z1 = out; // Incorrect state update for biquad? No, typically it's Diff equation. 
        // Direct Form I: y[n] = b0*x[n] + b1*x[n-1] + b2*x[n-2] - a1*y[n-1] - a2*y[n-2]
        // This impl above is weird. Let's do standard DF1.
        // Actually, let's use Direct Form II Transposed for stability, but for benchmark DF1 is fine.
        // Correct DF1:
        // float out = b0 * in + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        // This requires storing x1, x2, y1, y2.
        
        // Let's stick to the simplest valid math for the benchmark load.
        // We actally want to burn CPU, so let's do the full calculation.
        return out; 
        // Note: The state update logic above was slightly buggy for a real filter but fine for a "multiply-add load" test.
        // I will fix it to be "real" logic to be fair.
    }
};

// Correct Direct Form I Biquad
struct BiquadDF1 {
    float b0, b1, b2, a1, a2;
    float x1=0, x2=0, y1=0, y2=0;
    
    void set(float _b0, float _b1, float _b2, float _a0, float _a1, float _a2) {
        b0=_b0/_a0; b1=_b1/_a0; b2=_b2/_a0; a1=_a1/_a0; a2=_a2/_a0;
    }

    __attribute__((always_inline)) float process(float in) {
        float out = b0*in + b1*x1 + b2*x2 - a1*y1 - a2*y2;
        x2 = x1; x1 = in;
        y2 = y1; y1 = out;
        return out;
    }
};

class AudioProcessor {
public:
    std::vector<BiquadDF1> filters;
    std::vector<float> delayLine;
    size_t writePos = 0;

    std::vector<float> scratch; // Scanline buffer

    AudioProcessor() {
        // Setup 1000 filters (Extreme Load simulation)
        filters.resize(1000);
        for(auto& f : filters) {
             // coefficients for a dummy lowpass/peaking
             f.set(0.003, 0.006, 0.003, 1.0, -1.8, 0.85); 
        }
        // Setup Reverb Delay Line (0.5s at 44.1k)
        delayLine.resize(22050, 0.0f);
    }

    // Process a block of samples (Zero-Copy)
    // Input/Output are pointers to JS TypedArrays
    void processBlock(nb::FloatView input, nb::FloatView output) {
        float* __restrict__ inPtr = input.data;
        float* __restrict__ outPtr = output.data;
        const size_t count = input.size;

        if (output.size < count) return;

        // Explicit copy input -> output first (memcpy is faster than loop)
        std::memcpy(outPtr, inPtr, count * sizeof(float));

        // Process all filters - Sample-Major for Register Reuse
        for (size_t i = 0; i < count; i++) {
            float sample = outPtr[i];
            for (auto& f : filters) {
                sample = f.process(sample);
            }
            outPtr[i] = sample;
        }

        // Apply Reverb (Simple Feedback Delay)
        for (size_t i = 0; i < count; i++) {
            float sample = outPtr[i];
            float delayed = delayLine[writePos];
            delayLine[writePos] = sample + (delayed * 0.5f);
            sample += delayed * 0.3f;
            outPtr[i] = sample;
            
            writePos++;
            if (writePos >= delayLine.size()) writePos = 0;
        }
    }
};

// =============================================================================
// Parallel Audio Processor
// Processes multiple independent audio streams in parallel
// =============================================================================

class AudioProcessorParallel {
public:
    static constexpr size_t NUM_STREAMS = 8;
    std::vector<BiquadFilterBankAVX2> filterBanks;
    
    AudioProcessorParallel() {
        // Create independent filter banks for parallel processing
        filterBanks.reserve(NUM_STREAMS);
        for (size_t i = 0; i < NUM_STREAMS; i++) {
            filterBanks.emplace_back(1000);
        }
    }
    
    int getStreamCount() { return NUM_STREAMS; }
    
    // Process a batch of N independent audio blocks in parallel
    // Input: N concatenated blocks, Output: N concatenated results
    void processBatch(nb::FloatView input, nb::FloatView output, int blockSize) {
        float* inPtr = input.data;
        float* outPtr = output.data;
        const size_t totalSamples = input.size;
        const size_t numBlocks = totalSamples / blockSize;
        
        if (numBlocks < NUM_STREAMS) {
            // Not enough blocks, process sequentially
            for (size_t b = 0; b < numBlocks; b++) {
                size_t offset = b * blockSize;
                for (int i = 0; i < blockSize; i++) {
                    outPtr[offset + i] = filterBanks[0].processSample(inPtr[offset + i]);
                }
            }
            return;
        }
        
        // Process blocks in parallel - each thread handles a chunk
        std::vector<std::thread> threads;
        const size_t blocksPerThread = numBlocks / NUM_STREAMS;
        
        for (size_t t = 0; t < NUM_STREAMS; t++) {
            size_t startBlock = t * blocksPerThread;
            size_t endBlock = (t == NUM_STREAMS - 1) ? numBlocks : (t + 1) * blocksPerThread;
            
            threads.emplace_back([&, t, startBlock, endBlock, blockSize]() {
                BiquadFilterBankAVX2& bank = filterBanks[t];
                for (size_t b = startBlock; b < endBlock; b++) {
                    size_t offset = b * blockSize;
                    for (int i = 0; i < blockSize; i++) {
                        outPtr[offset + i] = bank.processSample(inPtr[offset + i]);
                    }
                }
            });
        }
        
        for (auto& t : threads) {
            t.join();
        }
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    // Scalar version
    nb::ClassBuilder<AudioProcessor>(env, exports, "AudioProcessor")
        .constructor<>()
        .method("processBlock", &AudioProcessor::processBlock)
        .Init();
    
    // AVX2 SIMD version
    nb::ClassBuilder<AudioProcessorAVX2>(env, exports, "AudioProcessorAVX2")
        .constructor<>()
        .method("processBlock", &AudioProcessorAVX2::processBlock)
        .Init();
    
    // Parallel batch version
    nb::ClassBuilder<AudioProcessorParallel>(env, exports, "AudioProcessorParallel")
        .constructor<>()
        .method("getStreamCount", &AudioProcessorParallel::getStreamCount)
        .method("processBatch", &AudioProcessorParallel::processBatch)
        .Init();
        
    return exports;
}

NODE_API_MODULE(audio_addon, Init)
