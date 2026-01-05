#include <nodebind11.hpp>

// Standalone functions (module-level)
int add(int a, int b) { return a + b; }
std::string version() { return "1.0.0"; }
double multiply(double a, double b) { return a * b; }

// Class with static methods
class MathUtils {
public:
    int value = 0;
    
    MathUtils() = default;
    MathUtils(int v) : value(v) {}
    
    int getValue() { return value; }
    void setValue(int v) { value = v; }
    
    // Static methods
    static int staticAdd(int a, int b) { return a + b; }
    static double staticPi() { return 3.14159; }
    static std::string staticVersion() { return "2.0.0"; }
    static std::vector<int> staticRange(int n) {
        std::vector<int> result;
        for (int i = 0; i < n; i++) result.push_back(i);
        return result;
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    // Module-level functions
    nb::def(exports, "add", add);
    nb::def(exports, "version", version);
    nb::def(exports, "multiply", multiply);
    
    // Class with static methods
    nb::ClassBuilder<MathUtils>(env, exports, "MathUtils")
        .constructor<>()
        .constructor<int>()
        .method("getValue", &MathUtils::getValue)
        .method("setValue", &MathUtils::setValue)
        .prop("value", &MathUtils::value)
        .static_method("add", MathUtils::staticAdd)
        .static_method("pi", MathUtils::staticPi)
        .static_method("version", MathUtils::staticVersion)
        .static_method("range", MathUtils::staticRange)
        .Init();
    
    return exports;
}

NODE_API_MODULE(static_addon, Init)
