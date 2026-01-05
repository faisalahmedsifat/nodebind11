#include <nodebind11.hpp>
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include "stb_image_resize2.h"

class ImageProcessor {
public:
    // Resize using STB Image Resize (SIMD optimized)
    // Zero-Copy Resize
    // Input is ImageView (pointer), Output is Napi::Uint8Array (created here)
    Napi::Value resize(nb::ImageView input, int width, int height, int channels, int new_w, int new_h) {
        // Allocate output directly as Napi Buffer (JS Heap)
        size_t outputSize = new_w * new_h * channels;
        Napi::Uint8Array output = Napi::Uint8Array::New(input.env, outputSize);

        // Resize directly from input ptr -> output ptr
        stbir_resize_uint8_linear(
            input.data, width, height, 0,
            output.Data(), new_w, new_h, 0,
            (stbir_pixel_layout)channels 
        );

        return output;
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<ImageProcessor>(env, exports, "ImageProcessor")
        .constructor<>()
        .method("resize", &ImageProcessor::resize)
        .Init();
    return exports;
}

NODE_API_MODULE(image_addon, Init)
