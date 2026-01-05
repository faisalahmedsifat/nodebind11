#include <nodebind11.hpp>
#include <thread>
#include <chrono>

// Example: Async Task Runner using ThreadSafeCallback
class AsyncRunner {
public:
    // Run work on a background thread, call callback when done
    void runAsync(int workMs, nb::ThreadSafeCallback<int> onComplete) {
        std::thread([workMs, onComplete]() {
            // Simulate heavy work
            std::this_thread::sleep_for(std::chrono::milliseconds(workMs));
            int result = workMs * 2;
            
            // SAFE: Call JS from worker thread!
            onComplete(result);
        }).detach();
    }
    
    // Run multiple tasks in parallel, call progress callback for each
    void runBatch(int count, int workMs, nb::ThreadSafeCallback<int, int> onProgress) {
        for (int i = 0; i < count; i++) {
            std::thread([i, workMs, onProgress]() {
                std::this_thread::sleep_for(std::chrono::milliseconds(workMs));
                
                // Report progress from worker thread
                onProgress(i, i * workMs);
            }).detach();
        }
    }
    
    // Non-blocking variant - callback is queued but doesn't block thread
    void runNonBlocking(int value, nb::ThreadSafeCallback<int> callback) {
        std::thread([value, callback]() {
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            
            // Non-blocking: doesn't wait for JS to process
            callback.callNonBlocking(value * 10);
        }).detach();
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<AsyncRunner>(env, exports, "AsyncRunner")
        .constructor<>()
        .method("runAsync", &AsyncRunner::runAsync)
        .method("runBatch", &AsyncRunner::runBatch)
        .method("runNonBlocking", &AsyncRunner::runNonBlocking)
        .Init();
    return exports;
}

NODE_API_MODULE(async_addon, Init)
