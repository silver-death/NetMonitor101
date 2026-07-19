add_library(netmon_ui STATIC
    ViewModel.h
    MainWindow.h
    MainWindow.cpp
)

target_compile_features(netmon_ui PUBLIC cxx_std_20)

target_link_libraries(netmon_ui PUBLIC netmon_core netmon_logger)
# Common controls: ListView + status bar.
target_link_libraries(netmon_ui PRIVATE comctl32)
