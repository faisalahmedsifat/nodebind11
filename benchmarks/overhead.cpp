#include <nodebind11.hpp>

class Overhead {
public:
    Overhead() {}
    void noop() {}
    int add(int a, int b) { return a + b; }
    
    float sum_vector(const std::vector<float>& vec) {
        float sum = 0;
        for(float v : vec) sum += v;
        return sum;
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<Overhead>(env, exports, "Overhead")
        .constructor<>()
        .method("noop", &Overhead::noop)
        .method("add", &Overhead::add)
        .method("sum_vector", &Overhead::sum_vector)
        .Init();
    return exports;
}

NODE_API_MODULE(overhead_addon, Init)
