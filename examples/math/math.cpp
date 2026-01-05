#include <napi.h>
#include "nodebind11.hpp"

class Math {
public:
    double multiplier;

    Math() : multiplier(1.0) {}

    double add(double a, double b) {
        return (a + b) * multiplier;
    }

    double subtract(double a, double b) {
        return (a - b) * multiplier;
    }

    void set_multiplier(double m) {
        multiplier = m;
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<Math>(env, exports, "Math")
        .method("add", &Math::add)
        .method("subtract", &Math::subtract)
        // Testing properties
        .prop("multiplier", &Math::multiplier)
        .Init();

    return exports;
}

NODE_API_MODULE(math_addon, Init)
