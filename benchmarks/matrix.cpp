#include <nodebind11.hpp>
#include <vector>

class Matrix {
public:
    int rows, cols;
    std::vector<double> data;

    Matrix(int r, int c) : rows(r), cols(c) {
        data.resize(r * c, 0.0);
    }

    void fill(double val) { // Populate for test
        for(auto& v : data) v = val;
    }
    
    // Naive O(N^3) Matrix Multiplication
    // This is intentionally simple to show C++ loop performance dominance over JS
    std::shared_ptr<Matrix> multiply(std::shared_ptr<Matrix> other) {
        if (cols != other->rows) throw std::runtime_error("Dimension mismatch");
        
        auto result = std::make_shared<Matrix>(rows, other->cols);
        
        for(int i = 0; i < rows; ++i) {
            for(int k = 0; k < cols; ++k) {
                double r = data[i * cols + k];
                for(int j = 0; j < other->cols; ++j) {
                     result->data[i * result->cols + j] += r * other->data[k * other->cols + j];
                }
            }
        }
        return result;
    }
    
    // Get single value for verification
    double get(int r, int c) {
        return data[r * cols + c];
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<Matrix>(env, exports, "Matrix")
        .constructor<int, int>()
        .method("fill", &Matrix::fill)
        .method("multiply", &Matrix::multiply)
        .method("get", &Matrix::get)
        .Init();
    return exports;
}

NODE_API_MODULE(matrix_addon, Init)
