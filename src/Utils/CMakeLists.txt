add_library(netmon_utils STATIC
    Json.h
    Json.cpp
    StringUtils.h
    StringUtils.cpp
    FileUtils.h
    FileUtils.cpp
)

target_compile_features(netmon_utils PUBLIC cxx_std_20)
