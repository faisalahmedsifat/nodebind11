#include <napi.h>
#include "nodebind11.hpp"
#include <cmath>

class Shape {
public:
    virtual double area() const = 0;
    virtual ~Shape() = default;
};

class Circle : public Shape {
public:
    double radius;
    Circle(double r) : radius(r) {}
    double area() const override { return 3.14159 * radius * radius; }
};

class Rectangle : public Shape {
public:
    double width, height;
    Rectangle(double w, double h) : width(w), height(h) {}
    double area() const override { return width * height; }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<Circle>(env, exports, "Circle")
        .constructor<double>() // Constructor with 1 argument
        .prop("radius", &Circle::radius)
        .method("area", &Circle::area)
        .Init();

    nb::ClassBuilder<Rectangle>(env, exports, "Rectangle")
        .constructor<double, double>() // Constructor with 2 arguments
        .prop("width", &Rectangle::width)
        .prop("height", &Rectangle::height)
        .method("area", &Rectangle::area)
        .Init();

    return exports;
}

NODE_API_MODULE(shapes_addon, Init)
