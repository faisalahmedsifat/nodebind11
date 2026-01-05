#include <nodebind11.hpp>

// Define enums
enum class Status {
    Pending = 0,
    Active = 1,
    Completed = 2,
    Failed = 3
};

enum class Color {
    Red = 0,
    Green = 1,
    Blue = 2
};

// A class that uses these enums
class Task {
public:
    Status status = Status::Pending;
    
    void setStatus(int s) {
        status = static_cast<Status>(s);
    }
    
    int getStatus() {
        return static_cast<int>(status);
    }
    
    std::string getStatusName() {
        switch (status) {
            case Status::Pending: return "Pending";
            case Status::Active: return "Active";
            case Status::Completed: return "Completed";
            case Status::Failed: return "Failed";
        }
        return "Unknown";
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    // Export Status enum
    nb::EnumBuilder<Status>(env, exports, "Status")
        .value("Pending", Status::Pending)
        .value("Active", Status::Active)
        .value("Completed", Status::Completed)
        .value("Failed", Status::Failed)
        .Init();
    
    // Export Color enum  
    nb::EnumBuilder<Color>(env, exports, "Color")
        .value("Red", Color::Red)
        .value("Green", Color::Green)
        .value("Blue", Color::Blue)
        .Init();
    
    // Export Task class
    nb::ClassBuilder<Task>(env, exports, "Task")
        .constructor<>()
        .method("setStatus", &Task::setStatus)
        .method("getStatus", &Task::getStatus)
        .method("getStatusName", &Task::getStatusName)
        .Init();
    
    return exports;
}

NODE_API_MODULE(enums_addon, Init)
