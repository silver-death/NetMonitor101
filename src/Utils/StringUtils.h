#pragma once

#include <string>
#include <string_view>

namespace netmon::utils {

// Windows API boundaries mostly speak UTF-16 (std::wstring); everything else
// in the app (logs, JSON, config) uses UTF-8 (std::string). These converters
// are the single place that boundary crossing happens.
std::wstring Utf8ToWide(std::string_view utf8);
std::string WideToUtf8(std::wstring_view wide);

std::string Trim(std::string_view text);
bool IEquals(std::string_view a, std::string_view b) noexcept;

} // namespace netmon::utils
