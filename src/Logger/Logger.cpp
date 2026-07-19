#include "Logger/Logger.h"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <system_error>

namespace netmon {

Logger::~Logger() {
    Shutdown();
}

bool Logger::Initialize(const std::filesystem::path& logFilePath, LogLevel minLevel) {
    std::scoped_lock lock(mutex_);

    std::error_code ec;
    const auto parent = logFilePath.parent_path();
    if (!parent.empty()) {
        std::filesystem::create_directories(parent, ec);
    }

    file_.open(logFilePath, std::ios::app);
    minLevel_ = minLevel;
    initialized_ = file_.is_open();
    return initialized_;
}

void Logger::Shutdown() {
    std::scoped_lock lock(mutex_);
    if (file_.is_open()) {
        file_.flush();
        file_.close();
    }
    initialized_ = false;
}

void Logger::SetMinLevel(LogLevel level) noexcept {
    minLevel_ = level;
}

LogLevel Logger::MinLevel() const noexcept {
    return minLevel_;
}

std::string Logger::LevelToString(LogLevel level) noexcept {
    switch (level) {
        case LogLevel::Debug:   return "DEBUG";
        case LogLevel::Info:    return "INFO";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error:   return "ERROR";
    }
    return "UNKNOWN";
}

std::string Logger::TimestampNow() {
    using namespace std::chrono;

    const auto now = system_clock::now();
    const auto nowTimeT = system_clock::to_time_t(now);
    const auto ms = duration_cast<milliseconds>(now.time_since_epoch()) % 1000;

    std::tm localTime{};
    localtime_s(&localTime, &nowTimeT);

    std::ostringstream oss;
    oss << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S")
        << '.' << std::setfill('0') << std::setw(3) << ms.count();
    return oss.str();
}

void Logger::Log(LogLevel level, const std::string& message) {
    if (level < minLevel_) {
        return;
    }

    std::ostringstream line;
    line << '[' << TimestampNow() << "] [" << LevelToString(level) << "] " << message;

    std::scoped_lock lock(mutex_);

    if (level == LogLevel::Error) {
        std::cerr << line.str() << '\n';
    } else {
        std::cout << line.str() << '\n';
    }

    if (file_.is_open()) {
        file_ << line.str() << '\n';
        file_.flush();
    }
}

void Logger::Debug(const std::string& message) { Log(LogLevel::Debug, message); }
void Logger::Info(const std::string& message) { Log(LogLevel::Info, message); }
void Logger::Warning(const std::string& message) { Log(LogLevel::Warning, message); }
void Logger::Error(const std::string& message) { Log(LogLevel::Error, message); }

} // namespace netmon
