add_library(netmon_logger STATIC
    Logger.h
    Logger.cpp
)

target_compile_features(netmon_logger PUBLIC cxx_std_20)

target_link_libraries(netmon_logger PUBLIC netmon_utils)
