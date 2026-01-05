# 🧙‍♂️ NodeBind11

**A tiny, header-only library for creating Node.js addons with C++17.**

> **If your workload is simple arithmetic in a tight loop, JavaScript is often fast enough. NodeBind11 exists for workloads that require hardware features, specialized algorithms, or native libraries.**

NodeBind11 aims to provide a syntax similar to [PyBind11](https://github.com/pybind/pybind11) but for the Node.js N-API. It abstracts away the verbosity of `node-addon-api`, allowing you to write clean, expressive binding code.

## ⚡ Features

*   **Header-only**: Just include `nodebind11.hpp` and you're good to go.
*   **PyBind11-style Syntax**: Fluent API for defining classes, methods, and properties.
*   **Auto-Wrapping**: No need to manually write `Napi::ObjectWrap` boilerplate.
*   **Type Conversion**: Automatic conversion for primitives and STL containers.
*   **Zero-Copy Views**: `FloatView` and `ImageView` for direct buffer access.
*   **JS Callbacks**: Pass JavaScript functions to C++ as `std::function<>`.
*   **ThreadSafeCallback**: Call JS from any C++ thread safely.
*   **Enums**: Expose C++ enums with `EnumBuilder<E>` and TypeScript support.
*   **Static Methods**: Bind C++ static functions with `.static_method()`.
*   **Module Functions**: Bind standalone C++ functions with `nb::def()`.
*   **Multi-Threading**: C++ threads run parallel to Node.js main thread.
*   **TypeScript Support**: Auto-generated `.d.ts` type definitions.
*   **Async Methods**: Promise-based async operations with `async_method`.
*   **Constructors**: Support for custom C++ constructors (`.constructor<...>()`).

## 📦 Installation

Since it's a header-only library, just copy `nodebind11.hpp` to your project or include it as a submodule.

Dependencies:
*   [node-addon-api](https://github.com/nodejs/node-addon-api)

## 🚀 Quick Start

### 1. Define your C++ Class

```cpp
// math.hpp
class Math {
public:
    double multiplier;
    Math(double m) : multiplier(m) {} // Custom constructor

    double add(double a, double b) {
        return (a + b) * multiplier;
    }
};
```

### 2. Bind it with NodeBind11

```cpp
#include <napi.h>
#include "nodebind11.hpp"
#include "math.hpp"

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<Math>(env, exports, "Math")
        .constructor<double>()          // Bind constructor (accepts 1 double)
        .method("add", &Math::add)      // Bind method
        .prop("multiplier", &Math::multiplier) // Bind property
        .Init();

    return exports;
}

NODE_API_MODULE(math_addon, Init)
```

### 3. Use it in Node.js

```javascript
const { Math } = require('./build/Release/math_addon');

const m = new Math(2.0); // Calls C++ constructor
console.log(m.add(10, 5)); // Outputs 30 ( (10+5) * 2 )
m.multiplier = 1.0;
console.log(m.add(10, 5)); // Outputs 15
```

## 📚 Examples

Check out the `examples/` directory for ready-to-run projects:
*   **[Math](examples/math/)**: Basic class with properties and methods.
*   **[Shapes](examples/shapes/)**: Multiple classes with custom constructors.
*   **[Geometry](examples/geometry/)**: Zero-copy TypedArray and async methods.
*   **[Enums](examples/enums/)**: C++ enums exposed as JS constants.
*   **[Callbacks](examples/callbacks/)**: JS functions passed to C++ as std::function.
*   **[Async](examples/async/)**: ThreadSafeCallback - call JS from any C++ thread.

## 🛠️ Development

See [DEVELOPER_GUIDE.md](DEVELOPER_GUIDE.md) for internals and architecture deep-dive.

## 📄 License

MIT
