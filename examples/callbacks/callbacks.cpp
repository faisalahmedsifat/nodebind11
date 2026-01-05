#include <nodebind11.hpp>
#include <vector>

// Event-driven class that uses callbacks
class Button {
public:
    // Simple callback with no args
    void onClick(std::function<void()> callback) {
        // Simulate a click event
        callback();
    }
    
    // Callback with arguments
    void onHover(std::function<void(int, int)> callback) {
        // Simulate hover at position (100, 200)
        callback(100, 200);
    }
    
    // Callback with return value
    int compute(std::function<int(int, int)> fn) {
        return fn(10, 20);
    }
    
    // Callback that transforms data
    std::vector<float> transform(const std::vector<float>& data,
                                  std::function<float(float)> transformer) {
        std::vector<float> result;
        result.reserve(data.size());
        for (float val : data) {
            result.push_back(transformer(val));
        }
        return result;
    }
};

// Event emitter pattern
class EventEmitter {
public:
    std::function<void(std::string)> onMessage;
    std::function<void(int, std::string)> onError;
    
    void setOnMessage(std::function<void(std::string)> cb) {
        onMessage = cb;
    }
    
    void setOnError(std::function<void(int, std::string)> cb) {
        onError = cb;
    }
    
    void emit(const std::string& msg) {
        if (onMessage) onMessage(msg);
    }
    
    void emitError(int code, const std::string& msg) {
        if (onError) onError(code, msg);
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<Button>(env, exports, "Button")
        .constructor<>()
        .method("onClick", &Button::onClick)
        .method("onHover", &Button::onHover)
        .method("compute", &Button::compute)
        .method("transform", &Button::transform)
        .Init();
    
    nb::ClassBuilder<EventEmitter>(env, exports, "EventEmitter")
        .constructor<>()
        .method("setOnMessage", &EventEmitter::setOnMessage)
        .method("setOnError", &EventEmitter::setOnError)
        .method("emit", &EventEmitter::emit)
        .method("emitError", &EventEmitter::emitError)
        .Init();
    
    return exports;
}

NODE_API_MODULE(callbacks_addon, Init)
