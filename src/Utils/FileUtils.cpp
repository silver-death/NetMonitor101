#include "Utils/FileUtils.h"

#include <Windows.h>

#include <fstream>
#include <sstream>
#include <system_error>
#include <vector>

namespace netmon::utils {

std::filesystem::path GetExecutableDirectory() {
    std::vector<wchar_t> buffer(MAX_PATH);
    for (;;) {
        const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0) {
            return std::filesystem::current_path();
        }
        if (length < buffer.size()) {
            return std::filesystem::path(buffer.data(), buffer.data() + length).parent_path();
        }
        buffer.resize(buffer.size() * 2);
    }
}

bool EnsureDirectoryExists(const std::filesystem::path& directory) noexcept {
    std::error_code ec;
    if (std::filesystem::exists(directory, ec)) {
        return std::filesystem::is_directory(directory, ec);
    }
    return std::filesystem::create_directories(directory, ec) || !ec;
}

std::optional<std::string> ReadTextFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return std::nullopt;
    }

    std::ostringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

bool WriteTextFile(const std::filesystem::path& path, const std::string& content) {
    if (!EnsureDirectoryExists(path.parent_path())) {
        return false;
    }

    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        return false;
    }

    file << content;
    return static_cast<bool>(file);
}

} // namespace netmon::utils
