#pragma once

#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>

namespace netmon {

enum class LogLevel {
    Debug,
    Info,
    Warning,
    Error,
};

// Lightweight, thread-safe leveled logger. Writes to stdout and to a log
// file. Owned by whichever object needs it (typically the Application) and
// passed to other modules by reference -- there is no global logger
// instance.
class Logger {
public:
    Logger() = default;
    ~Logger();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    // Opens the log file (creating parent directories as needed). Safe to
    // call again to point the logger at a new file.
    bool Initialize(const std::filesystem::path& logFilePath, LogLevel minLevel = LogLevel::Info);
    void Shutdown();

    void SetMinLevel(LogLevel level) noexcept;
    LogLevel MinLevel() const noexcept;

    void Log(LogLevel level, const std::string& message);
    void Debug(const std::string& message);
    void Info(const std::string& message);
    void Warning(const std::string& message);
    void Error(const std::string& message);

private:
    static std::string LevelToString(LogLevel level) noexcept;
    static std::string TimestampNow();

    mutable std::mutex mutex_;
    std::ofstream file_;
    LogLevel minLevel_ = LogLevel::Info;
    bool initialized_ = false;
};

} // namespace netmon
