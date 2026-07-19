#include "App/Application.h"
#include "Core/NetMonException.h"

#include <Windows.h>

#include <iostream>

// Built as a console-subsystem app (see CMakeLists.txt) so log output is
// visible during development; it still creates and owns a native Win32
// window via Application/MainWindow.
int main() {
    try {
        netmon::Application app(GetModuleHandleW(nullptr));
        return app.Run();
    } catch (const netmon::NetMonException& ex) {
        std::cerr << "Fatal application error: " << ex.what() << '\n';
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << "Unhandled exception: " << ex.what() << '\n';
        return 2;
    }
}
