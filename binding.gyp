{
  "targets": [
    {
      "target_name": "vision_observer",
      "sources": [
        "native/addon.cpp",
        "native/FlightSignalReader.cpp",
        "native/FrameSnapshotReader.cpp",
        "native/PointsSnapshotReader.cpp"
      ],
      "include_dirs": [
        "../vision",
        "native"
      ],
      "defines": [
        "NAPI_VERSION=8",
        "WIN32_LEAN_AND_MEAN",
        "NOMINMAX"
      ],
      "msvs_settings": {
        "VCCLCompilerTool": {
          "AdditionalOptions": ["/std:c++20"],
          "ExceptionHandling": 1,
          "LanguageStandard": "stdcpp20"
        }
      }
    }
  ]
}
