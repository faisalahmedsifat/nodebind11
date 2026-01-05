# 🔒 Zero-Copy Memory Semantics

This document defines the memory ownership contract for NodeBind11's zero-copy types.

## Buffer Ownership Rules

### 1. `FloatView` / `ImageView` (Input Buffers)

**Ownership**: JavaScript owns the buffer.

```cpp
void processBlock(nb::FloatView input, nb::FloatView output) {
    // input.data and output.data are raw pointers to JS TypedArray memory
    // The pointers are ONLY valid during this function call
}
```

| Aspect | Behavior |
|:---|:---|
| **Allocation** | JS (Napi::Float32Array, Napi::Uint8Array) |
| **Deallocation** | JS Garbage Collector |
| **Pointer validity** | Only during the synchronous function call |
| **Thread safety** | ❌ Do NOT pass to background threads |

### 2. Return Values (Output Buffers)

**Ownership**: Transfers to JavaScript.

```cpp
Napi::Value resize(nb::ImageView input, ...) {
    Napi::Uint8Array output = Napi::Uint8Array::New(input.env, size);
    // output is allocated on JS heap, ownership transfers to JS on return
    return output;
}
```

---

## When JS GC Runs

**During synchronous C++ execution**: GC is blocked. Your pointers are safe.

```cpp
void process(nb::FloatView input) {
    float* ptr = input.data;
    // GC CANNOT run here - we're on the main thread
    for (size_t i = 0; i < input.size; i++) {
        ptr[i] = transform(ptr[i]);  // Safe
    }
    // GC can run AFTER we return
}
```

**Danger: Background threads**

```cpp
void processDangerous(nb::FloatView input) {
    // ❌ NEVER DO THIS
    std::thread([=]() {
        // GC can run on main thread while we're here
        input.data[0] = 1.0f;  // CRASH: Buffer may have been moved/freed
    }).detach();
}
```

---

## When Native Throws

If C++ throws an exception, the buffer is NOT corrupted:

```cpp
void process(nb::FloatView output) {
    output.data[0] = 1.0f;
    
    if (error_condition) {
        throw std::runtime_error("Failed");  
        // Exception propagates to JS
        // Buffer is still valid (partially written)
    }
}
```

| Scenario | Buffer State |
|:---|:---|
| Exception thrown | Partially written, valid |
| SIGSEGV/crash | Undefined (process terminates) |
| Normal return | Fully written, valid |

---

## Safe Async Pattern

For async work, **copy the data** or use `Napi::AsyncWorker`:

```cpp
class HeavyWorker : public Napi::AsyncWorker {
    std::vector<float> dataCopy;  // Data copied to C++ heap
    std::vector<float> result;
    
public:
    HeavyWorker(Napi::Function& callback, nb::FloatView input)
        : Napi::AsyncWorker(callback) {
        // Copy data in constructor (on main thread)
        dataCopy.assign(input.data, input.data + input.size);
    }
    
    void Execute() override {
        // Safe: working on our own copy
        for (auto& x : dataCopy) x = transform(x);
        result = dataCopy;
    }
    
    void OnOK() override {
        // Return result to JS
        Callback().Call({/* convert result */});
    }
};
```

---

## Summary

| Rule | ✅ Safe | ❌ Unsafe |
|:---|:---|:---|
| Read/write in sync function | ✅ | |
| Store pointer for later | | ❌ |
| Pass to background thread | | ❌ |
| Return Napi::Uint8Array | ✅ | |
| Copy data to std::vector | ✅ | |
| Use with Napi::AsyncWorker | ✅ (copy first) | |
