{
  "targets": [
    {
      "target_name": "geometry_addon",
      "cflags!": [ "-fno-exceptions", "-fno-rtti" ],
      "cflags_cc!": [ "-fno-exceptions", "-fno-rtti" ],
      "sources": [ "geometry.cpp" ],
      "include_dirs": [
        "<!@(node -p \"require('node-addon-api').include\")",
        "../../include"
      ],
      "defines": [ "NAPI_CPP_EXCEPTIONS" ] 
    }
  ]
}
