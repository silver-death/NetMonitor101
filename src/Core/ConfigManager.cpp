#include "Core/ConfigManager.h"

#include "Utils/FileUtils.h"
#include "Utils/Json.h"

namespace netmon {

using netmon::utils::JsonValue;

ConfigManager::ConfigManager(std::filesystem::path configFilePath)
    : configFilePath_(std::move(configFilePath)) {}

bool ConfigManager::Load() {
    auto contents = utils::ReadTextFile(configFilePath_);
    if (!contents) {
        return false;
    }

    auto parsed = JsonValue::Parse(*contents);
    if (!parsed) {
        return false;
    }

    const JsonValue& root = *parsed;
    AppConfig loaded;
    loaded.logLevel = root.Get("logLevel").AsString(loaded.logLevel);
    loaded.startMinimized = root.Get("startMinimized").AsBool(loaded.startMinimized);
    loaded.pollIntervalMs = static_cast<uint32_t>(
        root.Get("pollIntervalMs").AsInt(static_cast<int>(loaded.pollIntervalMs)));

    config_ = loaded;
    return true;
}

bool ConfigManager::Save() const {
    JsonValue root = JsonValue::MakeObject();
    root["logLevel"] = JsonValue(config_.logLevel);
    root["startMinimized"] = JsonValue(config_.startMinimized);
    root["pollIntervalMs"] = JsonValue(static_cast<int>(config_.pollIntervalMs));

    return utils::WriteTextFile(configFilePath_, root.Dump());
}

const AppConfig& ConfigManager::GetConfig() const noexcept {
    return config_;
}

void ConfigManager::SetConfig(AppConfig config) {
    config_ = std::move(config);
}

void ConfigManager::ResetToDefaults() {
    config_ = AppConfig{};
}

const std::filesystem::path& ConfigManager::ConfigFilePath() const noexcept {
    return configFilePath_;
}

} // namespace netmon
