#include <nodebind11.hpp>
#include "simdjson.h"

class JsonParser {
public:
    simdjson::ondemand::parser parser;
    std::string current_tweet_user;

    // Parse a large JSON string and extract a specific field to simulate work
    // We assume the input is a list of tweets and we want the user of the first tweet
    // Just parsing without doing anything is too fast/lazy for simdjson (it's lazy by default)
    std::string parseUsers(const std::string& json_str) {
        // Pad the string for SIMD safety as required by simdjson
        simdjson::padded_string padded = simdjson::padded_string(json_str);
        
        simdjson::ondemand::document doc = parser.iterate(padded);
        
        int count = 0;
        // Iterate over array
        for (simdjson::ondemand::object tweet : doc) {
            std::string_view user;
            // Access deeply nested field: tweet["user"]["screen_name"]
            // This forces the parser to actually walk the JSON structure
            if (!tweet["user"]["screen_name"].get(user)) {
                 count++;
            }
        }
        return std::to_string(count);
    }
};

Napi::Object Init(Napi::Env env, Napi::Object exports) {
    nb::ClassBuilder<JsonParser>(env, exports, "JsonParser")
        .constructor<>()
        .method("parseUsers", &JsonParser::parseUsers)
        .Init();
    return exports;
}

NODE_API_MODULE(json_addon, Init)
