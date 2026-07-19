#pragma once

// Minimal hand-rolled JSON value type + parser/serializer.
//
// NetMonitor avoids third-party dependencies, and the configuration format
// only needs a small subset of JSON (objects/arrays of strings, numbers,
// bools). This is not intended to be a general-purpose, spec-complete JSON
// library.

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace netmon::utils {

enum class JsonType {
    Null,
    Boolean,
    Number,
    String,
    Array,
    Object,
};

class JsonValue {
public:
    using Array = std::vector<JsonValue>;
    // std::map keeps keys ordered, which makes serialized config files
    // stable/diffable across saves.
    using Object = std::map<std::string, JsonValue>;

    JsonValue() noexcept : type_(JsonType::Null) {}
    JsonValue(std::nullptr_t) noexcept : type_(JsonType::Null) {}
    JsonValue(bool value) noexcept : type_(JsonType::Boolean), bool_(value) {}
    JsonValue(int value) noexcept : type_(JsonType::Number), number_(static_cast<double>(value)) {}
    JsonValue(unsigned value) noexcept : type_(JsonType::Number), number_(static_cast<double>(value)) {}
    JsonValue(double value) noexcept : type_(JsonType::Number), number_(value) {}
    JsonValue(std::string value) : type_(JsonType::String), string_(std::move(value)) {}
    JsonValue(const char* value) : type_(JsonType::String), string_(value) {}
    JsonValue(Array value) : type_(JsonType::Array), array_(std::move(value)) {}
    JsonValue(Object value) : type_(JsonType::Object), object_(std::move(value)) {}

    JsonType Type() const noexcept { return type_; }
    bool IsNull() const noexcept { return type_ == JsonType::Null; }

    bool AsBool(bool defaultValue = false) const noexcept;
    double AsNumber(double defaultValue = 0.0) const noexcept;
    int AsInt(int defaultValue = 0) const noexcept;
    std::string AsString(const std::string& defaultValue = "") const;

    const Array& AsArray() const;
    const Object& AsObject() const;

    bool Has(const std::string& key) const noexcept;
    // Read-only lookup; returns a Null JsonValue reference if the key is absent.
    const JsonValue& Get(const std::string& key) const noexcept;
    // Inserts the key with a Null value if absent, then returns a mutable reference.
    JsonValue& operator[](const std::string& key);

    static JsonValue MakeObject() { return JsonValue(Object{}); }
    static JsonValue MakeArray() { return JsonValue(Array{}); }

    std::string Dump(int indentWidth = 2) const;

    static std::optional<JsonValue> Parse(const std::string& text);

private:
    void DumpImpl(std::string& out, int indentWidth, int currentIndent) const;

    JsonType type_;
    bool bool_ = false;
    double number_ = 0.0;
    std::string string_;
    Array array_;
    Object object_;
};

} // namespace netmon::utils
