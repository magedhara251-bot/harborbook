#include "harborbook/model.hpp"

#include <charconv>

namespace harborbook {

uint32_t read_number(const std::string& text) {
    uint32_t value = 0;
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (result.ec != std::errc() || result.ptr != text.data() + text.size()) throw ParseError("invalid numeric field");
    return value;
}

uint16_t read_short(const std::string& text) {
    const uint32_t value = read_number(text);
    if (value > 0xffffu) throw ParseError("short field is out of range");
    return static_cast<uint16_t>(value);
}

std::vector<uint8_t> read_hex(const std::string& text) {
    if (text.size() % 2 != 0) throw ParseError("hex parcel has an odd length");
    std::vector<uint8_t> out;
    out.reserve(text.size() / 2);
    for (std::size_t i = 0; i < text.size(); i += 2) {
        const auto nibble = [](char c) -> uint8_t {
            if (c >= '0' && c <= '9') return static_cast<uint8_t>(c - '0');
            if (c >= 'a' && c <= 'f') return static_cast<uint8_t>(10 + c - 'a');
            if (c >= 'A' && c <= 'F') return static_cast<uint8_t>(10 + c - 'A');
            throw ParseError("hex parcel contains an invalid character");
        };
        out.push_back(static_cast<uint8_t>((nibble(text[i]) << 4) | nibble(text[i + 1])));
    }
    return out;
}

std::vector<std::string> split_line(const std::string& text, char separator) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t end = text.find(separator, start);
        fields.push_back(text.substr(start, end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos) break;
        start = end + 1;
    }
    return fields;
}

} // namespace harborbook

