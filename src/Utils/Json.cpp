#include "Utils/Json.h"

#include <cctype>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace netmon::utils {

namespace {

// Thrown internally during parsing; never escapes JsonValue::Parse.
class JsonParseError : public std::runtime_error {
public:
    explicit JsonParseError(const std::string& message) : std::runtime_error(message) {}
};

class JsonParser {
public:
    explicit JsonParser(const std::string& text) : text_(text) {}

    JsonValue Parse() {
        SkipWhitespace();
        JsonValue value = ParseValue();
        SkipWhitespace();
        if (pos_ != text_.size()) {
            throw JsonParseError("Unexpected trailing characters in JSON input");
        }
        return value;
    }

private:
    const std::string& text_;
    size_t pos_ = 0;

    char Peek() const {
        if (pos_ >= text_.size()) {
            throw JsonParseError("Unexpected end of JSON input");
        }
        return text_[pos_];
    }

    char Advance() { return text_[pos_++]; }

    void Expect(char expected) {
        if (pos_ >= text_.size() || text_[pos_] != expected) {
            throw JsonParseError(std::string("Expected '") + expected + "' in JSON input");
        }
        ++pos_;
    }

    void SkipWhitespace() {
        while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_]))) {
            ++pos_;
        }
    }

    JsonValue ParseValue() {
        SkipWhitespace();
        switch (Peek()) {
            case '{': return ParseObject();
            case '[': return ParseArray();
            case '"': return JsonValue(ParseString());
            case 't':
            case 'f': return ParseBool();
            case 'n': return ParseNull();
            default: return ParseNumber();
        }
    }

    JsonValue ParseObject() {
        Expect('{');
        JsonValue::Object object;
        SkipWhitespace();
        if (pos_ < text_.size() && Peek() == '}') {
            Advance();
            return JsonValue(std::move(object));
        }

        while (true) {
            SkipWhitespace();
            std::string key = ParseString();
            SkipWhitespace();
            Expect(':');
            object.emplace(std::move(key), ParseValue());
            SkipWhitespace();
            if (Peek() == ',') {
                Advance();
                continue;
            }
            Expect('}');
            break;
        }
        return JsonValue(std::move(object));
    }

    JsonValue ParseArray() {
        Expect('[');
        JsonValue::Array array;
        SkipWhitespace();
        if (pos_ < text_.size() && Peek() == ']') {
            Advance();
            return JsonValue(std::move(array));
        }

        while (true) {
            array.push_back(ParseValue());
            SkipWhitespace();
            if (Peek() == ',') {
                Advance();
                continue;
            }
            Expect(']');
            break;
        }
        return JsonValue(std::move(array));
    }

    std::string ParseString() {
        Expect('"');
        std::string result;
        while (true) {
            if (pos_ >= text_.size()) {
                throw JsonParseError("Unterminated string in JSON input");
            }
            char c = Advance();
            if (c == '"') {
                break;
            }
            if (c == '\\') {
                if (pos_ >= text_.size()) {
                    throw JsonParseError("Unterminated escape sequence in JSON input");
                }
                char escaped = Advance();
                switch (escaped) {
                    case '"': result += '"'; break;
                    case '\\': result += '\\'; break;
                    case '/': result += '/'; break;
                    case 'b': result += '\b'; break;
                    case 'f': result += '\f'; break;
                    case 'n': result += '\n'; break;
                    case 'r': result += '\r'; break;
                    case 't': result += '\t'; break;
                    case 'u': {
                        // Minimal \uXXXX support: encode as UTF-8, no surrogate pairs.
                        if (pos_ + 4 > text_.size()) {
                            throw JsonParseError("Invalid unicode escape in JSON input");
                        }
                        unsigned codepoint = 0;
                        for (int i = 0; i < 4; ++i) {
                            char hex = Advance();
                            codepoint <<= 4;
                            if (hex >= '0' && hex <= '9') codepoint |= static_cast<unsigned>(hex - '0');
                            else if (hex >= 'a' && hex <= 'f') codepoint |= static_cast<unsigned>(hex - 'a' + 10);
                            else if (hex >= 'A' && hex <= 'F') codepoint |= static_cast<unsigned>(hex - 'A' + 10);
                            else throw JsonParseError("Invalid unicode escape digit in JSON input");
                        }
                        if (codepoint < 0x80) {
                            result += static_cast<char>(codepoint);
                        } else if (codepoint < 0x800) {
                            result += static_cast<char>(0xC0 | (codepoint >> 6));
                            result += static_cast<char>(0x80 | (codepoint & 0x3F));
                        } else {
                            result += static_cast<char>(0xE0 | (codepoint >> 12));
                            result += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
                            result += static_cast<char>(0x80 | (codepoint & 0x3F));
                        }
                        break;
                    }
                    default:
                        throw JsonParseError("Invalid escape sequence in JSON input");
                }
            } else {
                result += c;
            }
        }
        return result;
    }

    JsonValue ParseBool() {
        if (text_.compare(pos_, 4, "true") == 0) {
            pos_ += 4;
            return JsonValue(true);
        }
        if (text_.compare(pos_, 5, "false") == 0) {
            pos_ += 5;
            return JsonValue(false);
        }
        throw JsonParseError("Invalid literal in JSON input");
    }

    JsonValue ParseNull() {
        if (text_.compare(pos_, 4, "null") == 0) {
            pos_ += 4;
            return JsonValue(nullptr);
        }
        throw JsonParseError("Invalid literal in JSON input");
    }

    JsonValue ParseNumber() {
        size_t start = pos_;
        if (pos_ < text_.size() && (text_[pos_] == '-' || text_[pos_] == '+')) {
            ++pos_;
        }
        while (pos_ < text_.size() &&
               (std::isdigit(static_cast<unsigned char>(text_[pos_])) || text_[pos_] == '.' ||
                text_[pos_] == 'e' || text_[pos_] == 'E' || text_[pos_] == '-' || text_[pos_] == '+')) {
            ++pos_;
        }
        if (pos_ == start) {
            throw JsonParseError("Invalid number in JSON input");
        }
        try {
            return JsonValue(std::stod(text_.substr(start, pos_ - start)));
        } catch (const std::exception&) {
            throw JsonParseError("Malformed number in JSON input");
        }
    }
};

void AppendEscapedString(std::string& out, const std::string& value) {
    out += '"';
    for (char c : value) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20) {
                    std::ostringstream oss;
                    oss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c);
                    out += oss.str();
                } else {
                    out += c;
                }
        }
    }
    out += '"';
}

} // namespace

bool JsonValue::AsBool(bool defaultValue) const noexcept {
    return type_ == JsonType::Boolean ? bool_ : defaultValue;
}

double JsonValue::AsNumber(double defaultValue) const noexcept {
    return type_ == JsonType::Number ? number_ : defaultValue;
}

int JsonValue::AsInt(int defaultValue) const noexcept {
    return type_ == JsonType::Number ? static_cast<int>(number_) : defaultValue;
}

std::string JsonValue::AsString(const std::string& defaultValue) const {
    return type_ == JsonType::String ? string_ : defaultValue;
}

const JsonValue::Array& JsonValue::AsArray() const {
    static const Array empty;
    return type_ == JsonType::Array ? array_ : empty;
}

const JsonValue::Object& JsonValue::AsObject() const {
    static const Object empty;
    return type_ == JsonType::Object ? object_ : empty;
}

bool JsonValue::Has(const std::string& key) const noexcept {
    return type_ == JsonType::Object && object_.find(key) != object_.end();
}

const JsonValue& JsonValue::Get(const std::string& key) const noexcept {
    static const JsonValue null;
    if (type_ != JsonType::Object) {
        return null;
    }
    auto it = object_.find(key);
    return it != object_.end() ? it->second : null;
}

JsonValue& JsonValue::operator[](const std::string& key) {
    if (type_ != JsonType::Object) {
        type_ = JsonType::Object;
        object_.clear();
    }
    return object_[key];
}

void JsonValue::DumpImpl(std::string& out, int indentWidth, int currentIndent) const {
    const std::string indent(static_cast<size_t>(currentIndent + indentWidth), ' ');
    const std::string closingIndent(static_cast<size_t>(currentIndent), ' ');

    switch (type_) {
        case JsonType::Null:
            out += "null";
            break;
        case JsonType::Boolean:
            out += bool_ ? "true" : "false";
            break;
        case JsonType::Number: {
            if (number_ == static_cast<long long>(number_)) {
                out += std::to_string(static_cast<long long>(number_));
            } else {
                std::ostringstream oss;
                oss << number_;
                out += oss.str();
            }
            break;
        }
        case JsonType::String:
            AppendEscapedString(out, string_);
            break;
        case JsonType::Array: {
            if (array_.empty()) {
                out += "[]";
                break;
            }
            out += "[\n";
            for (size_t i = 0; i < array_.size(); ++i) {
                out += indent;
                array_[i].DumpImpl(out, indentWidth, currentIndent + indentWidth);
                if (i + 1 < array_.size()) out += ',';
                out += '\n';
            }
            out += closingIndent + "]";
            break;
        }
        case JsonType::Object: {
            if (object_.empty()) {
                out += "{}";
                break;
            }
            out += "{\n";
            size_t i = 0;
            for (const auto& [key, value] : object_) {
                out += indent;
                AppendEscapedString(out, key);
                out += ": ";
                value.DumpImpl(out, indentWidth, currentIndent + indentWidth);
                if (++i < object_.size()) out += ',';
                out += '\n';
            }
            out += closingIndent + "}";
            break;
        }
    }
}

std::string JsonValue::Dump(int indentWidth) const {
    std::string out;
    DumpImpl(out, indentWidth, 0);
    return out;
}

std::optional<JsonValue> JsonValue::Parse(const std::string& text) {
    try {
        JsonParser parser(text);
        return parser.Parse();
    } catch (const JsonParseError&) {
        return std::nullopt;
    }
}

} // namespace netmon::utils
