add_library(netmon_process STATIC
    ProcessTypes.h
    ProcessCache.h
    ProcessCache.cpp
    ProcessManager.h
    ProcessManager.cpp
)

target_compile_features(netmon_process PUBLIC cxx_std_20)

target_link_libraries(netmon_process PUBLIC netmon_core netmon_logger netmon_utils)
