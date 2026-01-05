#pragma once
#include <napi.h>
#include <vector>
#include <string>
#include <tuple>
#include <iostream>
#include <memory>
#include <functional>
#include <cstring> // For memcpy
#include <map>
#include <cstring> // For memcpy
#include <map>
#include <sstream>
#include <thread>
#include <tuple>

// =============================================================================
// 🧙‍♂️ NodeBind11: A Tiny PyBind11 Clone for Node.js
// =============================================================================

namespace nb {

// 1. Type Converters (Struct-based for Partial Specialization)
// -----------------------------------------------------------------------------

template <typename T>
struct TypeCaster {
    static T from(const Napi::Value& val) {
        throw Napi::Error::New(val.Env(), "Type not supported");
    }
    static Napi::Value to(Napi::Env env, const T& val) {
        return env.Null();
    }
};

template <typename T>
T from_js(const Napi::Value& val) {
    return TypeCaster<T>::from(val);
}

template <typename T>
Napi::Value to_js(Napi::Env env, const T& val) {
    return TypeCaster<T>::to(env, val);
}

// Specializations
template <>
struct TypeCaster<int> {
    static int from(const Napi::Value& val) {
        if (!val.IsNumber()) throw Napi::TypeError::New(val.Env(), "Expected number");
        return val.As<Napi::Number>().Int32Value();
    }
    static Napi::Value to(Napi::Env env, const int& val) {
        return Napi::Number::New(env, val);
    }
};

template <>
struct TypeCaster<double> {
    static double from(const Napi::Value& val) {
        if (!val.IsNumber()) throw Napi::TypeError::New(val.Env(), "Expected number");
        return val.As<Napi::Number>().DoubleValue();
    }
    static Napi::Value to(Napi::Env env, const double& val) {
        return Napi::Number::New(env, val);
    }
};

template <>
struct TypeCaster<float> {
    static float from(const Napi::Value& val) {
        if (!val.IsNumber()) throw Napi::TypeError::New(val.Env(), "Expected number");
        return val.As<Napi::Number>().FloatValue();
    }
    static Napi::Value to(Napi::Env env, const float& val) {
        return Napi::Number::New(env, val);
    }
};

template <>
struct TypeCaster<std::string> {
    static std::string from(const Napi::Value& val) {
        if (!val.IsString()) throw Napi::TypeError::New(val.Env(), "Expected string");
        return val.As<Napi::String>().Utf8Value();
    }
    static Napi::Value to(Napi::Env env, const std::string& val) {
        return Napi::String::New(env, val);
    }
};

template <>
struct TypeCaster<std::vector<float>> {
    static std::vector<float> from(const Napi::Value& val) {
        if (val.IsTypedArray()) {
            Napi::TypedArray typedData = val.As<Napi::TypedArray>();
            if (typedData.TypedArrayType() == napi_float32_array) {
                Napi::Float32Array floatData = typedData.As<Napi::Float32Array>();
                size_t length = floatData.ElementLength();
                std::vector<float> vec(length);
                std::memcpy(vec.data(), floatData.Data(), length * sizeof(float));
                return vec;
            }
        }
        if (!val.IsArray()) throw Napi::TypeError::New(val.Env(), "Expected array");
        Napi::Array arr = val.As<Napi::Array>();
        std::vector<float> vec;
        vec.reserve(arr.Length());
        for (uint32_t i = 0; i < arr.Length(); i++) {
            vec.push_back(Napi::Value(arr[i]).As<Napi::Number>().FloatValue());
        }
        return vec;
    }
    static Napi::Value to(Napi::Env env, const std::vector<float>& val) {
        if (val.empty()) return Napi::Float32Array::New(env, 0);
        Napi::ArrayBuffer buffer = Napi::ArrayBuffer::New(env, val.size() * sizeof(float));
        std::memcpy(buffer.Data(), val.data(), val.size() * sizeof(float));
        return Napi::Float32Array::New(env, val.size(), buffer, 0);
    }
};

template <>
struct TypeCaster<std::vector<uint8_t>> {
    static std::vector<uint8_t> from(const Napi::Value& val) {
        if (val.IsTypedArray()) {
            Napi::TypedArray typedData = val.As<Napi::TypedArray>();
            if (typedData.TypedArrayType() == napi_uint8_array || typedData.TypedArrayType() == napi_uint8_clamped_array) {
                Napi::Uint8Array uint8Data = typedData.As<Napi::Uint8Array>();
                size_t length = uint8Data.ElementLength();
                std::vector<uint8_t> vec(length);
                std::memcpy(vec.data(), uint8Data.Data(), length * sizeof(uint8_t));
                return vec;
            }
        }
        if (!val.IsArray()) throw Napi::TypeError::New(val.Env(), "Expected Uint8Array or array");
        Napi::Array arr = val.As<Napi::Array>();
        std::vector<uint8_t> vec;
        vec.reserve(arr.Length());
        for (uint32_t i = 0; i < arr.Length(); i++) {
            vec.push_back(static_cast<uint8_t>(Napi::Value(arr[i]).As<Napi::Number>().Uint32Value()));
        }
        return vec;
    }
    static Napi::Value to(Napi::Env env, const std::vector<uint8_t>& val) {
        if (val.empty()) return Napi::Uint8Array::New(env, 0);
        Napi::ArrayBuffer buffer = Napi::ArrayBuffer::New(env, val.size() * sizeof(uint8_t));
        std::memcpy(buffer.Data(), val.data(), val.size() * sizeof(uint8_t));
        return Napi::Uint8Array::New(env, val.size(), buffer, 0);
    }
};

template <typename V>
struct TypeCaster<std::map<std::string, V>> {
    static std::map<std::string, V> from(const Napi::Value& val) {
        if (!val.IsObject()) throw Napi::TypeError::New(val.Env(), "Expected object");
        Napi::Object obj = val.As<Napi::Object>();
        Napi::Array props = obj.GetPropertyNames();
        std::map<std::string, V> map;
        for (uint32_t i = 0; i < props.Length(); i++) {
            Napi::Value key = props[i]; // Implicit conversion
            std::string keyStr = key.As<Napi::String>().Utf8Value();
            map[keyStr] = from_js<V>(obj.Get(keyStr));
        }
        return map;
    }
    static Napi::Value to(Napi::Env env, const std::map<std::string, V>& map) {
        Napi::Object obj = Napi::Object::New(env);
        for (const auto& pair : map) {
            obj.Set(pair.first, to_js(env, pair.second));
        }
        return obj;
    }
};

// Moved shared_ptr TypeCaster specialization to after GenericWrapper definition
// to resolve forward declaration issues.

// =============================================================================
// 2.1.5 std::function TypeCaster (JS Callbacks to C++)
// =============================================================================
/**
 * @brief Enables passing JavaScript functions to C++ as std::function callbacks.
 * 
 * This TypeCaster converts a JavaScript function into a C++ std::function that
 * can be stored and called later. The JS function is protected from garbage
 * collection using Napi::FunctionReference.
 * 
 * @example C++ Usage:
 * ```cpp
 * class Button {
 * public:
 *     void onClick(std::function<void()> callback) {
 *         callback();  // Calls the JS function
 *     }
 *     
 *     int compute(std::function<int(int, int)> fn) {
 *         return fn(10, 20);  // Returns result from JS
 *     }
 * };
 * ```
 * 
 * @example JavaScript Usage:
 * ```javascript
 * const btn = new Button();
 * btn.onClick(() => console.log("Clicked!"));
 * console.log(btn.compute((a, b) => a + b));  // 30
 * ```
 * 
 * @warning The callback can only be called from the main thread (event loop).
 *          Do NOT call from background threads as it will cause undefined behavior.
 * 
 * @note Memory Management: The JS function is prevented from GC via FunctionReference.
 *       The reference is held as long as the std::function exists.
 */

template <typename R, typename... Args>
struct TypeCaster<std::function<R(Args...)>> {
    static std::function<R(Args...)> from(const Napi::Value& val) {
        if (!val.IsFunction()) {
            throw Napi::TypeError::New(val.Env(), "Expected function");
        }
        
        Napi::Function fn = val.As<Napi::Function>();
        Napi::Env env = val.Env();
        
        // Store function reference to prevent garbage collection
        // Use shared_ptr so the lambda can be copied
        auto fnRef = std::make_shared<Napi::FunctionReference>(Napi::Persistent(fn));
        
        return [fnRef, env](Args... args) -> R {
            Napi::HandleScope scope(env);
            
            // Convert C++ args to JS values
            std::vector<napi_value> jsArgs;
            if constexpr (sizeof...(Args) > 0) {
                jsArgs = { to_js(env, args)... };
            }
            
            // Call the JS function
            Napi::Value result = fnRef->Call(jsArgs);
            
            // Convert result back to C++
            if constexpr (std::is_void_v<R>) {
                return;
            } else {
                return from_js<R>(result);
            }
        };
    }
    
    static Napi::Value to(Napi::Env env, const std::function<R(Args...)>& fn) {
        // Converting C++ std::function to JS is complex; return null for now
        return env.Null();
    }
};

// =============================================================================
// 2.1.6 ThreadSafeCallback (Call JS from any C++ thread)
// =============================================================================
/**
 * @brief A thread-safe wrapper for calling JavaScript functions from any C++ thread.
 * 
 * Unlike regular std::function callbacks which can only be called from the main
 * Node.js thread, ThreadSafeCallback uses Napi::ThreadSafeFunction internally
 * to safely marshal calls back to the main thread.
 * 
 * @tparam Args The argument types the callback accepts
 * 
 * @example C++ Usage:
 * ```cpp
 * class TaskEngine {
 * public:
 *     void runAsync(nb::ThreadSafeCallback<int> onComplete) {
 *         std::thread([onComplete]() {
 *             int result = doHeavyWork();  // Runs on worker thread
 *             onComplete(result);          // Safe! Marshals to main thread
 *         }).detach();
 *     }
 * };
 * ```
 * 
 * @example JavaScript Usage:
 * ```javascript
 * const engine = new TaskEngine();
 * engine.runAsync((result) => {
 *     console.log("Completed with:", result);
 * });
 * console.log("This prints first - main thread not blocked!");
 * ```
 * 
 * @note The callback is guaranteed to be invoked on the main Node.js thread.
 * @note The ThreadSafeCallback can be copied and called from multiple threads.
 * @warning Do not call after the Napi::Env has been destroyed (addon unloaded).
 */
template <typename... Args>
class ThreadSafeCallback {
private:
    std::shared_ptr<Napi::ThreadSafeFunction> tsfn_;
    
public:
    // Default constructor (creates an empty/invalid callback)
    ThreadSafeCallback() = default;
    
    // Construct from Napi::Function
    explicit ThreadSafeCallback(Napi::Function fn) {
        auto tsfn = Napi::ThreadSafeFunction::New(
            fn.Env(),
            fn,
            "ThreadSafeCallback",  // Resource name for debugging
            0,                      // Max queue size (0 = unlimited)
            1                       // Initial thread count
        );
        tsfn_ = std::make_shared<Napi::ThreadSafeFunction>(std::move(tsfn));
    }
    
    // Copy constructor
    ThreadSafeCallback(const ThreadSafeCallback& other) = default;
    
    // Move constructor
    ThreadSafeCallback(ThreadSafeCallback&& other) = default;
    
    // Copy assignment
    ThreadSafeCallback& operator=(const ThreadSafeCallback& other) = default;
    
    // Move assignment
    ThreadSafeCallback& operator=(ThreadSafeCallback&& other) = default;
    
    // Destructor - release TSFN reference
    ~ThreadSafeCallback() {
        if (tsfn_ && tsfn_.use_count() == 1) {
            tsfn_->Release();
        }
    }
    
    // Check if callback is valid
    bool isValid() const {
        return tsfn_ != nullptr;
    }
    
    // Call the JS function from any thread (blocking until JS callback completes)
    void operator()(Args... args) const {
        if (!tsfn_) return;
        
        // Capture args by value for thread safety
        auto argsTuple = std::make_tuple(args...);
        
        tsfn_->BlockingCall([argsTuple](Napi::Env env, Napi::Function fn) {
            std::apply([&](auto&&... args) {
                std::vector<napi_value> jsArgs;
                if constexpr (sizeof...(Args) > 0) {
                    jsArgs = { to_js(env, args)... };
                }
                fn.Call(jsArgs);
            }, argsTuple);
        });
    }
    
    // Non-blocking call (returns immediately, callback queued)
    void callNonBlocking(Args... args) const {
        if (!tsfn_) return;
        
        auto argsTuple = std::make_tuple(args...);
        
        tsfn_->NonBlockingCall([argsTuple](Napi::Env env, Napi::Function fn) {
            std::apply([&](auto&&... args) {
                std::vector<napi_value> jsArgs;
                if constexpr (sizeof...(Args) > 0) {
                    jsArgs = { to_js(env, args)... };
                }
                fn.Call(jsArgs);
            }, argsTuple);
        });
    }
};

// TypeCaster for ThreadSafeCallback - converts JS Function to ThreadSafeCallback
template <typename... Args>
struct TypeCaster<ThreadSafeCallback<Args...>> {
    static ThreadSafeCallback<Args...> from(const Napi::Value& val) {
        if (!val.IsFunction()) {
            throw Napi::TypeError::New(val.Env(), "Expected function");
        }
        return ThreadSafeCallback<Args...>(val.As<Napi::Function>());
    }
    
    static Napi::Value to(Napi::Env env, const ThreadSafeCallback<Args...>& cb) {
        return env.Null();  // Cannot convert back to JS
    }
};
// -----------------------------------------------------------------------------

struct ImageView {
    uint8_t* data;
    size_t size;
    size_t width;
    size_t height; 
    Napi::Env env; // Store Env for allocation
};

struct FloatView {
    float* data;
    size_t size;
    Napi::Env env;
};

template <>
struct TypeCaster<FloatView> {
    static FloatView from(const Napi::Value& val) {
        if (!val.IsTypedArray()) throw Napi::TypeError::New(val.Env(), "Expected Float32Array");
        Napi::TypedArray typed = val.As<Napi::TypedArray>();
        if (typed.TypedArrayType() != napi_float32_array) throw Napi::TypeError::New(val.Env(), "Expected Float32Array");
        Napi::Float32Array arr = typed.As<Napi::Float32Array>();
        
        return FloatView{
            arr.Data(),
            arr.ElementLength(),
            val.Env()
        };
    }
    static Napi::Value to(Napi::Env env, const FloatView& val) {
        return env.Null();
    }
};

template <>
struct TypeCaster<ImageView> {
    static ImageView from(const Napi::Value& val) {
        if (!val.IsTypedArray()) throw Napi::TypeError::New(val.Env(), "Expected Uint8Array");
        Napi::TypedArray typed = val.As<Napi::TypedArray>();
        Napi::Uint8Array arr = typed.As<Napi::Uint8Array>();
        
        return ImageView{
            arr.Data(),
            arr.ByteLength(),
            0, 0,
            val.Env()
        };
    }
    static Napi::Value to(Napi::Env env, const ImageView& val) {
        return env.Null(); 
    }
};


// 2.5 TypeScript Type mapping
// -----------------------------------------------------------------------------

template <typename T>
struct type_name_trait { static constexpr const char* value = "any"; };

template <> struct type_name_trait<void> { static constexpr const char* value = "void"; };
template <> struct type_name_trait<int> { static constexpr const char* value = "number"; };
template <> struct type_name_trait<double> { static constexpr const char* value = "number"; };
template <> struct type_name_trait<float> { static constexpr const char* value = "number"; };
template <> struct type_name_trait<bool> { static constexpr const char* value = "boolean"; };
template <> struct type_name_trait<std::string> { static constexpr const char* value = "string"; };
template <> struct type_name_trait<const char*> { static constexpr const char* value = "string"; };
// Special case for Float32Array optimization
template <> struct type_name_trait<std::vector<float>> { static constexpr const char* value = "Float32Array"; };
template <> struct type_name_trait<std::vector<uint8_t>> { static constexpr const char* value = "Uint8Array"; };
template <> struct type_name_trait<ImageView> { static constexpr const char* value = "Uint8Array"; };
template <> struct type_name_trait<FloatView> { static constexpr const char* value = "Float32Array"; };

// Helper to get type name as string
template <typename T>
std::string get_type_name() { return type_name_trait<typename std::decay<T>::type>::value; }


// 3. Metaprogramming Magic
// -----------------------------------------------------------------------------

template <typename... Args, std::size_t... Is>
std::tuple<Args...> get_args_impl(const Napi::CallbackInfo& info, std::index_sequence<Is...>) {
    return std::make_tuple(from_js<typename std::decay<Args>::type>(info[Is])...);
}

template <typename... Args>
std::tuple<Args...> get_args(const Napi::CallbackInfo& info) {
    if (info.Length() < sizeof...(Args)) {
        throw Napi::TypeError::New(info.Env(), "Not enough arguments");
    }
    return get_args_impl<Args...>(info, std::make_index_sequence<sizeof...(Args)>{});
}

// 4. Generic Wrapper (Auto-Magic)
// -----------------------------------------------------------------------------

template <typename NativeT>
class GenericWrapper : public Napi::ObjectWrap<GenericWrapper<NativeT>> {
public:
    using WrappedType = NativeT; 
    using CreatorFunc = std::function<NativeT*(const Napi::CallbackInfo&)>;

    static CreatorFunc creator;
    static bool is_wrapping; // Flag to bypass constructor

    std::shared_ptr<NativeT> native; 

    GenericWrapper(const Napi::CallbackInfo& info) : Napi::ObjectWrap<GenericWrapper<NativeT>>(info) {
        if (is_wrapping) {
            // Do nothing, native will be set manually locally after construction
            return;
        }

        if (creator) {
            native.reset(creator(info));
        } else {
            // Fallback to default constructor ONLY if creating it is possible
            if constexpr (std::is_default_constructible_v<NativeT>) {
                native = std::make_shared<NativeT>();
            } else {
                throw Napi::Error::New(info.Env(), "No constructor defined for this class and no default constructor available.");
            }
        }
    }

    NativeT& get_native() { return *native; }
    
    // Support for shared_ptr
    std::shared_ptr<NativeT> get_shared() {
        return std::move(native); 
    }
};

// Registry for Type -> JS Constructor
class ClassRegistry {
public:
    static std::map<std::string, Napi::FunctionReference>& get_constructors() {
        static std::map<std::string, Napi::FunctionReference> constructors;
        return constructors;
    }

    static void register_class(const std::string& name, Napi::Function func) {
        get_constructors()[name].Reset(func, 1);
    }
    
    template <typename T>
    static void register_type(Napi::Function func) {
         // Using typeid name as key (mangle issue? potentially, but simplest for now)
         get_constructors()[typeid(T).name()].Reset(func, 1);
    }

    template <typename T>
    static Napi::FunctionReference* get_constructor() {
        auto& ctors = get_constructors();
        auto it = ctors.find(typeid(T).name());
        if (it != ctors.end()) {
            return &it->second;
        }
        return nullptr;
    }
};

// Converter for shared_ptr
// Converter for shared_ptr (Now utilizing TypeCaster specialization correctly)
template <typename T>
struct TypeCaster<std::shared_ptr<T>> {
    static std::shared_ptr<T> from(const Napi::Value& val) {
        if (!val.IsObject()) throw Napi::TypeError::New(val.Env(), "Expected object");
        Napi::Object obj = val.As<Napi::Object>();
        
        // Unwrap the object to get the GenericWrapper
        // We assume the object is an instance of the class we bound.
        // For safety, we should probably check instanceof, but ClassRegistry doesn't expose constructor ref easily here.
        // Napi::ObjectWrap checks type internally on Unwrap and throws if invalid? 
        // Actually Unwrap just casts. If we unwrap wrong type it's UB/crash.
        // For now, we trust the JS user passes the right type (similar to V8's nature).
        
        GenericWrapper<T>* wrapper = Napi::ObjectWrap<GenericWrapper<T>>::Unwrap(obj);
        if (!wrapper->native) throw Napi::Error::New(val.Env(), "Native object is invalid/null");
        
        return wrapper->get_shared();
    }
    static Napi::Value to(Napi::Env env, std::shared_ptr<T> val) {
        if (!val) return env.Null();
        
        // Find JS constructor
        auto* consRef = ClassRegistry::get_constructor<T>();
        if (!consRef || consRef->IsEmpty()) {
            throw Napi::Error::New(env, "Cannot return shared_ptr: Class not registered or constructor missing.");
        }
        
        // Create new JS instance
        GenericWrapper<T>::is_wrapping = true;
        Napi::Object obj = consRef->Value().New({});
        GenericWrapper<T>::is_wrapping = false;
        
        // Unwrap and share the pointer
        auto* wrapper = Napi::ObjectWrap<GenericWrapper<T>>::Unwrap(obj);
        wrapper->native = val; // Share the pointer!
        
        return obj; 
    }
};

// Define the static members
template <typename NativeT>
typename GenericWrapper<NativeT>::CreatorFunc GenericWrapper<NativeT>::creator;

template <typename NativeT>
bool GenericWrapper<NativeT>::is_wrapping = false;

// Method Wrapper
template <typename WrapperT, typename Ret, typename... Args>
class MethodWrapper {
public:
    using NativeT = typename WrapperT::WrappedType; 
    using MethodType = Ret(NativeT::*)(Args...);
// ... (rest of wrapper) ...

    static Napi::Value Call(NativeT* instance, MethodType method, const Napi::CallbackInfo& info) {
        Napi::Env env = info.Env();
        try {
            auto args_tuple = get_args<typename std::decay<Args>::type...>(info);
            
            if constexpr (std::is_same<Ret, void>::value) {
                std::apply([&](auto&&... args) { (instance->*method)(args...); }, args_tuple);
                return env.Null();
            } else {
                Ret result = std::apply([&](auto&&... args) { return (instance->*method)(args...); }, args_tuple);
                return to_js(env, result);
            }
        } catch (const std::exception& e) {
            throw Napi::Error::New(env, e.what());
        }
    }
};

// 4.5 DTS Accumulator (Simple Singleton-ish)
// -----------------------------------------------------------------------------

class DTSAccumulator {
public:
    static std::map<std::string, std::string>& get_definitions() {
        static std::map<std::string, std::string> definitions;
        return definitions;
    }

    static void add_class(const std::string& name, const std::string& def) {
        get_definitions()[name] = def;
    }

    static std::string generate() {
        std::stringstream ss;
        ss << "// Type definitions generated by NodeBind11\n\n";
        for (const auto& pair : get_definitions()) {
            ss << pair.second << "\n";
        }
        return ss.str();
    }
};

// =============================================================================
// 4.6 Enum Builder
// =============================================================================
/**
 * @brief Fluent API for exposing C++ enums to JavaScript as named constants.
 * 
 * EnumBuilder creates a JavaScript object containing enum values as properties.
 * It also generates TypeScript type definitions automatically. Supports both
 * forward mapping (name -> value) and reverse mapping (value -> name).
 * 
 * @tparam E The C++ enum type (must be an enum or enum class)
 * 
 * @example C++ Usage:
 * ```cpp
 * enum class Status { Pending = 0, Active = 1, Completed = 2 };
 * 
 * nb::EnumBuilder<Status>(env, exports, "Status")
 *     .value("Pending", Status::Pending)
 *     .value("Active", Status::Active)
 *     .value("Completed", Status::Completed)
 *     .Init();
 * ```
 * 
 * @example JavaScript Usage:
 * ```javascript
 * console.log(Status.Active);  // 1
 * console.log(Status[1]);      // "Active" (reverse mapping)
 * 
 * task.setStatus(Status.Completed);
 * ```
 * 
 * @example Generated TypeScript:
 * ```typescript
 * export const Status: {
 *     Pending: 0;
 *     Active: 1;
 *     Completed: 2;
 * };
 * ```
 */
template <typename E>
class EnumBuilder {
    static_assert(std::is_enum<E>::value, "EnumBuilder requires an enum type");
    
    Napi::Env env;
    Napi::Object exports;
    std::string name;
    Napi::Object enumObj;
    
    // For TypeScript generation
    std::vector<std::pair<std::string, int>> values;
    
public:
    EnumBuilder(Napi::Env env, Napi::Object exports, const std::string& name)
        : env(env), exports(exports), name(name) {
        enumObj = Napi::Object::New(env);
    }
    
    // Add a named value
    EnumBuilder& value(const char* valueName, E val) {
        int intVal = static_cast<int>(val);
        enumObj.Set(valueName, Napi::Number::New(env, intVal));
        // Also add reverse mapping (number -> string) for convenience
        enumObj.Set(intVal, Napi::String::New(env, valueName));
        values.push_back({valueName, intVal});
        return *this;
    }
    
    // Finalize and export
    void Init() {
        // Make object frozen (immutable)
        exports.Set(name, enumObj);
        
        // Generate TypeScript definition
        std::stringstream ss;
        ss << "export const " << name << ": {\n";
        for (const auto& v : values) {
            ss << "    " << v.first << ": " << v.second << ";\n";
        }
        ss << "};";
        DTSAccumulator::add_class(name, ss.str());
    }
};

// 5. Class Builder
// -----------------------------------------------------------------------------

template <typename NativeT>
class ClassBuilder {
    using WrapperT = GenericWrapper<NativeT>; // The wrapper class we use internally

    Napi::Env env;
    Napi::Object exports;
    std::string name;
    
    std::vector<std::pair<std::string, Napi::Function>> methods;
    std::vector<std::pair<std::string, Napi::Function>> static_methods_;  // Static methods
    struct AccessorProp { std::string name; Napi::Function getter; Napi::Function setter; };
    std::vector<AccessorProp> properties;
    Napi::Function toStringMethod; // Store the custom tostring method if defined

    // Type collection
    std::vector<std::string> ts_methods;
    std::vector<std::string> ts_static_methods;  // Static method signatures
    std::vector<std::string> ts_props;
    std::string ts_constructor = "constructor();"; 

public:
    ClassBuilder(Napi::Env env, Napi::Object exports, const std::string& name) 
        : env(env), exports(exports), name(name) {}

    // Methods
    template <typename Ret, typename... Args>
    ClassBuilder& method(const char* name, Ret(NativeT::*method)(Args...)) {
        // TS Generation
        std::stringstream ss;
        ss << name << "(";
        // Argument types
        std::vector<std::string> arg_types = {get_type_name<Args>()...};
        for(size_t i=0; i<arg_types.size(); ++i) {
            ss << "arg" << i << ": " << arg_types[i];
            if(i < arg_types.size()-1) ss << ", ";
        }
        ss << "): " << get_type_name<Ret>() << ";";
        ts_methods.push_back(ss.str());

        // Binding logic
        auto wrapper = Napi::Function::New(env, 
            [method](const Napi::CallbackInfo& info) -> Napi::Value {
                auto* instance = Napi::ObjectWrap<WrapperT>::Unwrap(info.This().As<Napi::Object>());
                return MethodWrapper<WrapperT, Ret, Args...>::Call(
                    instance->native.get(), method, info);
            },
            name
        );
        methods.push_back({name, wrapper});
        return *this;
    }

    // Const Methods
    template <typename Ret, typename... Args>
    ClassBuilder& method(const char* name, Ret(NativeT::*method)(Args...) const) {
        // TS Generation (Copy-paste logic, could be refactored)
        std::stringstream ss;
        ss << name << "(";
        std::vector<std::string> arg_types = {get_type_name<Args>()...};
        for(size_t i=0; i<arg_types.size(); ++i) {
            ss << "arg" << i << ": " << arg_types[i];
            if(i < arg_types.size()-1) ss << ", ";
        }
        ss << "): " << get_type_name<Ret>() << ";";
        ts_methods.push_back(ss.str());

        auto wrapper = Napi::Function::New(env, 
            [method](const Napi::CallbackInfo& info) -> Napi::Value {
                auto* instance = Napi::ObjectWrap<WrapperT>::Unwrap(info.This().As<Napi::Object>());
                // Cast constness away for the call wrapper or use const overload there. Simpler to cast.
                return MethodWrapper<WrapperT, Ret, Args...>::Call(
                    instance->native.get(), (Ret(NativeT::*)(Args...))method, info);
            },
            name
        );
        methods.push_back({name, wrapper});
        return *this;
    }

    // ==========================================================================
    // Static Methods (no instance required, attached to constructor)
    // ==========================================================================
    /**
     * @brief Bind a static C++ function to the class constructor.
     * 
     * @example C++ Usage:
     * ```cpp
     * class Math {
     * public:
     *     static int add(int a, int b) { return a + b; }
     *     static std::string version() { return "1.0"; }
     * };
     * 
     * nb::ClassBuilder<Math>(env, exports, "Math")
     *     .static_method("add", Math::add)
     *     .static_method("version", Math::version)
     *     .Init();
     * ```
     * 
     * @example JavaScript Usage:
     * ```javascript
     * console.log(Math.add(10, 20));  // 30 - no instance needed!
     * console.log(Math.version());    // "1.0"
     * ```
     */
    template <typename Ret, typename... Args>
    ClassBuilder& static_method(const char* methodName, Ret(*func)(Args...)) {
        // TypeScript generation
        std::stringstream ss;
        ss << "static " << methodName << "(";
        std::vector<std::string> arg_types = {get_type_name<Args>()...};
        for (size_t i = 0; i < arg_types.size(); ++i) {
            ss << "arg" << i << ": " << arg_types[i];
            if (i < arg_types.size() - 1) ss << ", ";
        }
        ss << "): " << get_type_name<Ret>() << ";";
        ts_static_methods.push_back(ss.str());

        // Create wrapper function
        auto wrapper = Napi::Function::New(env,
            [func](const Napi::CallbackInfo& info) -> Napi::Value {
                Napi::Env env = info.Env();
                try {
                    auto args_tuple = get_args<typename std::decay<Args>::type...>(info);
                    
                    if constexpr (std::is_same<Ret, void>::value) {
                        std::apply([&](auto&&... args) { func(args...); }, args_tuple);
                        return env.Null();
                    } else {
                        Ret result = std::apply([&](auto&&... args) { return func(args...); }, args_tuple);
                        return to_js(env, result);
                    }
                } catch (const std::exception& e) {
                    throw Napi::Error::New(env, e.what());
                }
            },
            methodName
        );
        static_methods_.push_back({methodName, wrapper});
        return *this;
    }

    // Async Method Wrapper
    template <typename Ret, typename... Args>
    class AsyncWrapper : public Napi::AsyncWorker {
    public:
        using MethodType = Ret(NativeT::*)(Args...);

        NativeT* instance;
        MethodType method;
        std::tuple<Args...> args;
        Ret result;
        Napi::Promise::Deferred deferred;

        AsyncWrapper(Napi::Env env, NativeT* instance, MethodType method, std::tuple<Args...> args)
            : Napi::AsyncWorker(env), instance(instance), method(method), args(std::move(args)), deferred(Napi::Promise::Deferred::New(env)) {}

        void Execute() override {
            if constexpr (std::is_same<Ret, void>::value) {
                 std::apply([&](auto&&... args) { (instance->*method)(args...); }, args);
            } else {
                 result = std::apply([&](auto&&... args) { return (instance->*method)(args...); }, args);
            }
        }

        void OnOK() override {
             Napi::Env env = Env();
             if constexpr (std::is_same<Ret, void>::value) {
                 deferred.Resolve(env.Null());
             } else {
                 deferred.Resolve(to_js(env, result));
             }
        }

        void OnError(const Napi::Error& e) override {
            deferred.Reject(e.Value());
        }
        
        Napi::Promise GetPromise() { return deferred.Promise(); }
    };

    // Async Method
    template <typename Ret, typename... Args>
    ClassBuilder& method_async(const char* name, Ret(NativeT::*method)(Args...)) {
        // TS Gen
        std::stringstream ss;
        ss << name << "(";
        std::vector<std::string> arg_types = {get_type_name<Args>()...};
        for(size_t i=0; i<arg_types.size(); ++i) {
            ss << "arg" << i << ": " << arg_types[i];
            if(i < arg_types.size()-1) ss << ", ";
        }
        ss << "): Promise<" << get_type_name<Ret>() << ">;";
        ts_methods.push_back(ss.str());

        auto wrapper = Napi::Function::New(env, 
            [method](const Napi::CallbackInfo& info) -> Napi::Value {
                auto* instance = Napi::ObjectWrap<WrapperT>::Unwrap(info.This().As<Napi::Object>());
                
                // Capture args on MAIN THREAD
                auto args_tuple = get_args<typename std::decay<Args>::type...>(info);
                
                // Create Worker
                auto* worker = new AsyncWrapper<Ret, Args...>(
                    info.Env(), instance->native.get(), method, std::move(args_tuple)
                );
                
                worker->Queue();
                return worker->GetPromise();
            },
            name
        );
        methods.push_back({name, wrapper});
        return *this;
    }

    // Properties
    template <typename T>
    ClassBuilder&_prop(const char* name, T NativeT::*member) { // Internal helper, exposed as prop()
        // TS Gen
        ts_props.push_back(std::string(name) + ": " + get_type_name<T>() + ";");

        auto getter = Napi::Function::New(env, 
            [member](const Napi::CallbackInfo& info) -> Napi::Value {
                auto* instance = Napi::ObjectWrap<WrapperT>::Unwrap(info.This().As<Napi::Object>());
                return to_js(info.Env(), (*instance->native).*member);
            }, 
            std::string(name) + "_get"
        );

        auto setter = Napi::Function::New(env, 
            [member](const Napi::CallbackInfo& info) -> Napi::Value {
                if (info.Length() < 1) throw Napi::Error::New(info.Env(), "Missing value");
                auto* instance = Napi::ObjectWrap<WrapperT>::Unwrap(info.This().As<Napi::Object>());
                (*instance->native).*member = from_js<T>(info[0]);
                return info.Env().Undefined();
            },
            std::string(name) + "_set"
        );
        
        properties.push_back({name, getter, setter});
        return *this;
    }
    
    template <typename T>
    ClassBuilder& prop(const char* name, T NativeT::*member) {
        return _prop(name, member);
    }

    // Constructor Support
    template <typename... Args>
    ClassBuilder& constructor() {
        // TS Generation (replace default)
        std::stringstream ss;
        ss << "constructor(";
        std::vector<std::string> arg_types = {get_type_name<Args>()...};
        for(size_t i=0; i<arg_types.size(); ++i) {
            ss << "arg" << i << ": " << arg_types[i];
            if(i < arg_types.size()-1) ss << ", ";
        }
        ss << ");";
        ts_constructor = ss.str();

        WrapperT::creator = [](const Napi::CallbackInfo& info) -> NativeT* {
            // Unpack arguments
            auto args_tuple = get_args<typename std::decay<Args>::type...>(info);
            // Construct object
            return std::apply([](auto&&... args) { 
                return new NativeT(args...); 
            }, args_tuple);
        };
        return *this;
    }

    // toString Support
    ClassBuilder& tostring(std::string (NativeT::*method)()) {
        toStringMethod = Napi::Function::New(env, 
            [method](const Napi::CallbackInfo& info) -> Napi::Value {
                auto* instance = Napi::ObjectWrap<WrapperT>::Unwrap(info.This().As<Napi::Object>());
                return Napi::String::New(info.Env(), (instance->native.get()->*method)());
            },
            "toString"
        );
        return *this;
    }
    
    // Const toString Support
    ClassBuilder& tostring(std::string (NativeT::*method)() const) {
        toStringMethod = Napi::Function::New(env, 
            [method](const Napi::CallbackInfo& info) -> Napi::Value {
                auto* instance = Napi::ObjectWrap<WrapperT>::Unwrap(info.This().As<Napi::Object>());
                return Napi::String::New(info.Env(), (instance->native.get()->*method)());
            },
            "toString"
        );
        return *this;
    }

    void Init() {
        // Define the Class (GenericWrapper<NativeT>)
        // We pass empty methods list to DefineClass because we attach them manually
        Napi::Function func = WrapperT::DefineClass(env, name.c_str(), {});
        
        Napi::Object proto = func.Get("prototype").As<Napi::Object>();
        
        // Attach methods
        for (auto& p : methods) {
            proto.Set(p.first, p.second);
        }
        
        // Attach toString if defined
        if (!toStringMethod.IsEmpty()) {
            proto.Set("toString", toStringMethod);
            // Also attach it to util.inspect.custom for Node.js console.log niceness
             Napi::Symbol inspectSymbol = Napi::Symbol::For(env, "nodejs.util.inspect.custom");
             proto.Set(inspectSymbol, toStringMethod);
        }
        
        // Attach properties
        if (!properties.empty()) {
            Napi::Object object = env.Global().Get("Object").As<Napi::Object>();
            Napi::Function defineProperty = object.Get("defineProperty").As<Napi::Function>();

            for (auto& prop : properties) {
                Napi::Object desc = Napi::Object::New(env);
                desc.Set("get", prop.getter);
                desc.Set("set", prop.setter);
                desc.Set("enumerable", true);
                desc.Set("configurable", true);
                
                defineProperty.Call({proto, Napi::String::New(env, prop.name), desc});
            }
        }

        Napi::FunctionReference* constructor = new Napi::FunctionReference();
        *constructor = Napi::Persistent(func);
        exports.Set(name, func);
        
        // Attach static methods to constructor (not prototype)
        for (auto& p : static_methods_) {
            func.Set(p.first, p.second);
        }
        
        // Register for shared_ptr handling
        ClassRegistry::register_type<NativeT>(func);

        // Finalize TS Definition
        std::stringstream ss;
        ss << "export class " << name << " {\n";
        ss << "  " << ts_constructor << "\n";
        for(const auto& prop : ts_props) ss << "  " << prop << "\n";
        for(const auto& meth : ts_methods) ss << "  " << meth << "\n";
        for(const auto& smeth : ts_static_methods) ss << "  " << smeth << "\n";
        ss << "}";
        DTSAccumulator::add_class(name, ss.str());
    }
}; // End ClassBuilder

} // namespace nb

namespace nb {
    // Helper to bind the generator
    inline void bind_dts_generator(Napi::Env env, Napi::Object exports) {
        exports.Set("generate_dts", Napi::Function::New(env, [](const Napi::CallbackInfo& info) -> Napi::Value {
            return Napi::String::New(info.Env(), DTSAccumulator::generate());
        }));
    }

    // ==========================================================================
    // Module-Level Functions
    // ==========================================================================
    /**
     * @brief Bind a standalone C++ function to the module exports.
     * 
     * @example C++ Usage:
     * ```cpp
     * int add(int a, int b) { return a + b; }
     * std::string version() { return "1.0.0"; }
     * 
     * Napi::Object Init(Napi::Env env, Napi::Object exports) {
     *     nb::def(exports, "add", add);
     *     nb::def(exports, "version", version);
     *     return exports;
     * }
     * ```
     * 
     * @example JavaScript Usage:
     * ```javascript
     * const { add, version } = require('./addon');
     * console.log(add(10, 20));  // 30
     * console.log(version());    // "1.0.0"
     * ```
     */
    template <typename Ret, typename... Args>
    inline void def(Napi::Object exports, const char* name, Ret(*func)(Args...)) {
        Napi::Env env = exports.Env();
        
        auto wrapper = Napi::Function::New(env,
            [func](const Napi::CallbackInfo& info) -> Napi::Value {
                Napi::Env env = info.Env();
                try {
                    auto args_tuple = get_args<typename std::decay<Args>::type...>(info);
                    
                    if constexpr (std::is_same<Ret, void>::value) {
                        std::apply([&](auto&&... args) { func(args...); }, args_tuple);
                        return env.Null();
                    } else {
                        Ret result = std::apply([&](auto&&... args) { return func(args...); }, args_tuple);
                        return to_js(env, result);
                    }
                } catch (const std::exception& e) {
                    throw Napi::Error::New(env, e.what());
                }
            },
            name
        );
        
        exports.Set(name, wrapper);
        
        // Add to TypeScript accumulator
        std::stringstream ss;
        ss << "export function " << name << "(";
        std::vector<std::string> arg_types = {get_type_name<Args>()...};
        for (size_t i = 0; i < arg_types.size(); ++i) {
            ss << "arg" << i << ": " << arg_types[i];
            if (i < arg_types.size() - 1) ss << ", ";
        }
        ss << "): " << get_type_name<Ret>() << ";";
        DTSAccumulator::add_class("__module_functions_" + std::string(name), ss.str());
    }
}
