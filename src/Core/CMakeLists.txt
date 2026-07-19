add_library(netmon_core STATIC
    NetMonException.h
    Event.h
    EventTypes.h
    EventDispatcher.h
    EventDispatcher.cpp
    ConfigManager.h
    ConfigManager.cpp
    ThreadManager.h
    ThreadManager.cpp
)

target_compile_features(netmon_core PUBLIC cxx_std_20)

target_link_libraries(netmon_core PUBLIC netmon_utils netmon_logger)
