{
  "targets": [
    {
      "target_name": "overhead_addon",
      "cflags!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc!": [ "-fno-exceptions", "-fno-rtti" ],
      "sources": [ "overhead.cpp" ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")",
        "../include"
      ],
      "defines": [ "NAPI_CPP_EXCEPTIONS" ]
    },
    {
      "target_name": "matrix_addon",
      "cflags!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc!": [ "-fno-exceptions", "-fno-rtti" ],
      "sources": [ "matrix.cpp" ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")",
        "../include"
      ],
      "defines": [ "NAPI_CPP_EXCEPTIONS" ]
    },
    {
      "target_name": "image_addon",
      "cflags!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc!": [ "-fno-exceptions", "-fno-rtti" ],
      "sources": [ "image.cpp" ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")",
        "../include",
        "deps"
      ],
      "defines": [ "NAPI_CPP_EXCEPTIONS" ]
    },
    {
      "target_name": "json_addon",
      "cflags!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc!": [ "-fno-exceptions", "-fno-rtti" ],
      "sources": [ "json.cpp", "deps/simdjson.cpp" ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")",
        "../include",
        "deps"
      ],
      "defines": [ "NAPI_CPP_EXCEPTIONS" ]
    },
    {
      "target_name": "audio_addon",
      "cflags!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc": [
        "-O3",
        "-march=native",
        "-ffast-math",
        "-funroll-loops",
        "-ftree-vectorize"
      ],
      "sources": [ "audio.cpp" ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")",
        "../include"
      ],
      "defines": [ "NAPI_CPP_EXCEPTIONS" ]
    },
    {
      "target_name": "parallel_addon",
      "cflags!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc": [
        "-O3",
        "-march=native",
        "-pthread"
      ],
      "ldflags": [
        "-pthread"
      ],
      "sources": [ "parallel.cpp" ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")",
        "../include"
      ],
      "defines": [ "NAPI_CPP_EXCEPTIONS" ]
    },
    {
      "target_name": "callback_addon",
      "cflags!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc!": [ "-fno-exceptions", "-fno-rtti" ],
      "sources": [ "callback.cpp" ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")",
        "../include"
      ],
      "defines": [ "NAPI_CPP_EXCEPTIONS" ]
    },
    {
      "target_name": "asyncbench_addon",
      "cflags!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc": [ "-pthread" ],
      "ldflags": [ "-pthread" ],
      "sources": [ "asyncbench.cpp" ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")",
        "../include"
      ],
      "defines": [ "NAPI_CPP_EXCEPTIONS" ]
    }
  ]
}
