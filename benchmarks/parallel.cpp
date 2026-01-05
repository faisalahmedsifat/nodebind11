#include <nodebind11.hpp>
#include <thread>
#include <vector>
#include <cmath>
#include <atomic>
#include <future>

// =============================================================================
// Multi-Threaded Batch Processor
// Demonstrates C++ parallelism while Node.js main thread stays responsive
// =============================================================================

class ParallelProcessor {
public:
    // Returns hardware concurrency for benchmarking info
    int getThreadCount() {
        return std::thread::hardware_concurrency();
    }

    // Heavy CPU work simulation (compute-bound task)
    float heavyCompute(float input, int iterations) {
        float result = input;
        for (int i = 0; i < iterations; i++) {
            result = std::sin(result) * std::cos(result) + std::sqrt(std::abs(result) + 1.0f);
        }
        return result;
    }

    // Process a batch of floats - SINGLE THREADED (baseline)
    std::vector<float> processSequential(const std::vector<float>& inputs, int workPerItem) {
        std::vector<float> results(inputs.size());
        for (size_t i = 0; i < inputs.size(); i++) {
            results[i] = heavyCompute(inputs[i], workPerItem);
        }
        return results;
    }

    // Process a batch of floats - MULTI-THREADED
    std::vector<float> processParallel(const std::vector<float>& inputs, int workPerItem) {
        const size_t numItems = inputs.size();
        std::vector<float> results(numItems);
        
        // Use hardware concurrency
        const size_t numThreads = std::thread::hardware_concurrency();
        const size_t chunkSize = (numItems + numThreads - 1) / numThreads;
        
        std::vector<std::thread> threads;
        threads.reserve(numThreads);
        
        for (size_t t = 0; t < numThreads; t++) {
            size_t start = t * chunkSize;
            size_t end = std::min(start + chunkSize, numItems);
            
            if (start >= numItems) break;
            
            threads.emplace_back([&, start, end]() {
                for (size_t i = start; i < end; i++) {
                    results[i] = heavyCompute(inputs[i], workPerItem);
                }
            });
        }
        
        // Wait for all threads to complete
        for (auto& t : threads) {
            t.join();
        }
        
        return results;
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<ParallelProcessor>(env, exports, "ParallelProcessor")
        .constructor<>()
        .method("getThreadCount", &ParallelProcessor::getThreadCount)
        .method("processSequential", &ParallelProcessor::processSequential)
        .method("processParallel", &ParallelProcessor::processParallel)
        .Init();
    return exports;
}

NODE_API_MODULE(parallel_addon, Init)
