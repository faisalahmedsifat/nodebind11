# 🧙‍♂️ NodeBind11 Developer Guide

NodeBind11 is a header-only library designed to make writing Node.js addons in C++ as easy as PyBind11. This guide explains the internal architecture and how to extend the library.

## 🏗️ Architecture Overview

NodeBind11 relies heavily on C++ template metaprogramming to generate Node-API (N-API) glue code at compile time.

### Core Components

| Component | Purpose |
|:---|:---|
| `GenericWrapper<T>` | Napi::ObjectWrap that holds `std::unique_ptr<T>` |
| `ClassBuilder<T>` | Fluent API for binding classes |
| `TypeCaster<T>` | Handles JS ↔ C++ type conversion |
| `ThreadSafeCallback<Args...>` | Call JS from any C++ thread |
| `EnumBuilder<E>` | Expose C++ enums as JS constants |
| `DTSAccumulator` | Collects TypeScript definitions |

---

## 🔄 Type Conversion System

All conversions go through `TypeCaster<T>`:

```cpp
template <typename T>
struct TypeCaster {
    static T from(const Napi::Value& val);  // JS → C++
    static Napi::Value to(Napi::Env env, const T& val);  // C++ → JS
};
```

### Built-in Types

| C++ Type | JS Type |
|:---|:---|
| `int`, `double`, `float` | `number` |
| `std::string` | `string` |
| `std::vector<T>` | `Array` or `TypedArray` |
| `std::map<K, V>` | `Object` |
| `std::shared_ptr<T>` | Wrapped object |
| `std::function<R(Args...)>` | JavaScript function |
| `nb::FloatView` | `Float32Array` (zero-copy) |
| `nb::ImageView` | `Uint8Array` (zero-copy) |

### Adding Custom Types

```cpp
namespace nb {
template <>
struct TypeCaster<glm::vec3> {
    static glm::vec3 from(const Napi::Value& val) {
        auto arr = val.As<Napi::Array>();
        return glm::vec3(
            arr.Get(0u).As<Napi::Number>().FloatValue(),
            arr.Get(1u).As<Napi::Number>().FloatValue(),
            arr.Get(2u).As<Napi::Number>().FloatValue()
        );
    }
    
    static Napi::Value to(Napi::Env env, const glm::vec3& v) {
        auto arr = Napi::Array::New(env, 3);
        arr.Set(0u, v.x); arr.Set(1u, v.y); arr.Set(2u, v.z);
        return arr;
    }
};
}
```

---

## 📦 ClassBuilder API

### Basic Usage

```cpp
nb::ClassBuilder<MyClass>(env, exports, "MyClass")
    .constructor<>()           // Default constructor
    .constructor<int, std::string>()  // Parameterized constructor
    .method("foo", &MyClass::foo)
    .prop("value", &MyClass::value)
    .static_method("create", MyClass::create)
    .tostring(&MyClass::toString)
    .Init();
```

### Method Types

| Method | Description |
|:---|:---|
| `.method(name, ptr)` | Bind instance method |
| `.static_method(name, ptr)` | Bind static function |
| `.async_method(name, ptr)` | Bind as Promise-returning async |
| `.prop(name, ptr)` | Bind member variable with getter/setter |
| `.tostring(ptr)` | Custom toString() / inspect() |

---

## 🧵 ThreadSafeCallback

Call JavaScript from any C++ thread:

```cpp
void runAsync(nb::ThreadSafeCallback<int> onComplete) {
    std::thread([onComplete]() {
        int result = heavyWork();
        onComplete(result);  // Safe from worker thread!
    }).detach();
}
```

### Two Call Modes

| Mode | API | Behavior |
|:---|:---|:---|
| Blocking | `callback(args...)` | Waits for JS to process |
| Non-blocking | `callback.callNonBlocking(args...)` | Returns immediately |

---

## 🔢 EnumBuilder

```cpp
enum class Status { Pending, Active, Completed };

nb::EnumBuilder<Status>(env, exports, "Status")
    .value("Pending", Status::Pending)
    .value("Active", Status::Active)
    .value("Completed", Status::Completed)
    .Init();
```

**JavaScript:**
```javascript
console.log(Status.Active);  // 1
console.log(Status[1]);      // "Active" (reverse mapping)
```

---

## 📤 Module-Level Functions

```cpp
int add(int a, int b) { return a + b; }

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::def(exports, "add", add);  // No class needed!
    return exports;
}
```

---

## 📝 TypeScript Generation

NodeBind11 auto-generates `.d.ts` definitions:

```cpp
nb::bind_dts_generator(env, exports);
```

```javascript
const dts = addon.generate_dts();
require('fs').writeFileSync('addon.d.ts', dts);
```

---

## ⚠️ Common Pitfalls

1. **unique_ptr Access**: Always use `instance->native.get()` or `*instance->native`
2. **Thread Safety**: Regular `std::function` callbacks are NOT thread-safe. Use `ThreadSafeCallback` for worker threads.
3. **GC & Callbacks**: `std::function` callbacks prevent GC via `FunctionReference`. Be mindful of circular references.
4. **Zero-Copy Lifetime**: `FloatView`/`ImageView` pointers are only valid during the function call.

---

## 🚀 Examples

| Example | Features |
|:---|:---|
| `examples/math/` | Basic class, properties |
| `examples/shapes/` | Multiple classes, constructors |
| `examples/geometry/` | Zero-copy TypedArray, async |
| `examples/enums/` | EnumBuilder |
| `examples/callbacks/` | std::function callbacks |
| `examples/async/` | ThreadSafeCallback |
| `examples/static/` | Static methods, nb::def |

---

## 📊 Performance

| Operation | Latency |
|:---|:---|
| Binding overhead | ~200ns |
| Callback (sync) | ~1µs |
| ThreadSafeCallback | ~3µs |
| Zero-copy buffer | 0ns (no copy) |
