#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

namespace netmon {

// Application settings. Kept as a plain struct (rather than a generic
// JSON blob passed around everywhere) so callers get compile-time checked
// field access; ConfigManager handles the JSON <-> struct conversion.
struct AppConfig {
    std::string logLevel = "Info";       // Debug | Info | Warning | Error
    bool startMinimized = false;
    uint32_t pollIntervalMs = 2000;
};

// Loads/saves AppConfig as JSON. Falls back to defaults if the file is
// missing or malformed, and can persist defaults back out on first run.
class ConfigManager {
public:
    explicit ConfigManager(std::filesystem::path configFilePath);

    // Loads from disk into the in-memory config. Returns false (and leaves
    // defaults in place) if the file doesn't exist or fails to parse.
    bool Load();

    // Writes the in-memory config to disk. Returns false on I/O failure.
    bool Save() const;

    const AppConfig& GetConfig() const noexcept;
    void SetConfig(AppConfig config);
    void ResetToDefaults();

    const std::filesystem::path& ConfigFilePath() const noexcept;

private:
    std::filesystem::path configFilePath_;
    AppConfig config_;
};

} // namespace netmon
