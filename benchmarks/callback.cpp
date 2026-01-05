#include <nodebind11.hpp>
#include <vector>
#include <functional>

// Callback benchmark class
class CallbackBench {
public:
    // Simple callback (no args, no return)
    void invokeVoid(std::function<void()> callback) {
        callback();
    }
    
    // Callback with args and return
    int invokeCompute(std::function<int(int, int)> callback) {
        return callback(10, 20);
    }
    
    // Callback that transforms an array
    std::vector<float> invokeTransform(const std::vector<float>& data,
                                        std::function<float(float)> transformer) {
        std::vector<float> result;
        result.reserve(data.size());
        for (float val : data) {
            result.push_back(transformer(val));
        }
        return result;
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<CallbackBench>(env, exports, "CallbackBench")
        .constructor<>()
        .method("invokeVoid", &CallbackBench::invokeVoid)
        .method("invokeCompute", &CallbackBench::invokeCompute)
        .method("invokeTransform", &CallbackBench::invokeTransform)
        .Init();
    return exports;
}

NODE_API_MODULE(callback_addon, Init)
