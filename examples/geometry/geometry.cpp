#include <napi.h>
#include "nodebind11.hpp"
#include <sstream>
#include <map>

class Mesh {
public:
    std::string name;
    std::vector<float> vertices; // x, y, z flattened
    std::vector<int> faces;
    std::map<std::string, std::string> metadata; // Test Map

    Mesh(std::string n) : name(n) {}

    void setMetadata(std::map<std::string, std::string> m) {
        metadata = m;
    }

    std::map<std::string, std::string> getMetadata() const {
        return metadata;
    }

    void setVertices(const std::vector<float>& v) {
        vertices = v;
    }

    std::vector<float> getVertices() const {
        return vertices;
    }

    // Translate all vertices by (dx, dy, dz)
    void translate(float dx, float dy, float dz) {
        for (size_t i = 0; i < vertices.size(); i += 3) {
            vertices[i] += dx;
            vertices[i+1] += dy;
            vertices[i+2] += dz;
        }
    }

    int vertexCount() const {
        return vertices.size() / 3;
    }
    
    std::string toString() const {
        std::stringstream ss;
        ss << "Mesh(name='" << name << "', vertices=" << vertexCount() << ", meta=" << metadata.size() << ")";
        return ss.str();
    }
    
    // Test shared_ptr return
    std::shared_ptr<Mesh> clone() {
        auto m = std::make_shared<Mesh>(name + "_clone");
        m->vertices = vertices;
        m->metadata = metadata;
        return m;
    }

    // Heavy Computation (Async Test)
    std::string heavyComputation(int loops) {
        // Simulate work
        std::this_thread::sleep_for(std::chrono::milliseconds(100 * loops));
        return "Processed " + std::to_string(loops) + " items";
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<Mesh>(env, exports, "Mesh")
        .constructor<std::string>()
        .prop("name", &Mesh::name)
        .method("setVertices", &Mesh::setVertices)
        .method("getVertices", &Mesh::getVertices)
        .method("translate", &Mesh::translate)
        .method("vertexCount", &Mesh::vertexCount)
        .method("setMetadata", &Mesh::setMetadata)
        .method("getMetadata", &Mesh::getMetadata)
        .method("clone", &Mesh::clone)
        .method_async("heavyComputation", &Mesh::heavyComputation) // ASYNC!
        .tostring(&Mesh::toString) 
        .Init();

    // Enable Type Definition Generation
    nb::bind_dts_generator(env, exports);

    return exports;
}

NODE_API_MODULE(geometry_addon, Init)
