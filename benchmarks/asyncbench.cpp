#include <nodebind11.hpp>
#include <thread>
#include <chrono>
#include <atomic>

// Benchmark for ThreadSafeCallback
class AsyncBench {
public:
    // Measure latency of calling back to JS from worker thread
    void asyncRoundtrip(nb::ThreadSafeCallback<> callback) {
        std::thread([callback]() {
            callback();  // Call JS from worker thread
        }).detach();
    }
    
    // Callback with args from worker thread
    void asyncWithArgs(nb::ThreadSafeCallback<int, int> callback) {
        std::thread([callback]() {
            callback(42, 100);
        }).detach();
    }
    
    // Batch: Fire N callbacks from worker threads
    void asyncBatch(int count, nb::ThreadSafeCallback<int> callback) {
        for (int i = 0; i < count; i++) {
            std::thread([i, callback]() {
                callback(i);
            }).detach();
        }
    }
    
    // Measure throughput: blocking version (waits for each callback)
    void syncRoundtrip(nb::ThreadSafeCallback<> callback) {
        callback();  // Blocking call from main thread
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<AsyncBench>(env, exports, "AsyncBench")
        .constructor<>()
        .method("asyncRoundtrip", &AsyncBench::asyncRoundtrip)
        .method("asyncWithArgs", &AsyncBench::asyncWithArgs)
        .method("asyncBatch", &AsyncBench::asyncBatch)
        .method("syncRoundtrip", &AsyncBench::syncRoundtrip)
        .Init();
    return exports;
}

NODE_API_MODULE(asyncbench_addon, Init)
