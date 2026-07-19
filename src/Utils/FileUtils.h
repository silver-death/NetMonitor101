#pragma once

#include <filesystem>
#include <optional>
#include <string>

namespace netmon::utils {

// Returns the directory the running executable lives in.
std::filesystem::path GetExecutableDirectory();

// Creates the directory (and parents) if it doesn't exist. Returns false on failure.
bool EnsureDirectoryExists(const std::filesystem::path& directory) noexcept;

std::optional<std::string> ReadTextFile(const std::filesystem::path& path);
bool WriteTextFile(const std::filesystem::path& path, const std::string& content);

} // namespace netmon::utils
