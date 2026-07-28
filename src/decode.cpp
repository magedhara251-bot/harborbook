#include "harborbook/model.hpp"

namespace harborbook {

std::vector<DecodedEntry> decode_entries(const std::vector<Entry>& entries) {
    std::vector<DecodedEntry> decoded;
    decoded.reserve(entries.size());
    for (const auto& entry : entries) {
        DecodedEntry value;
        value.number = entry.number;
        value.category = entry.category;
        std::size_t cursor = 0;
        while (cursor + 2 <= entry.parcel.size()) {
            const uint8_t tag = entry.parcel[cursor++];
            const std::size_t length = entry.parcel[cursor++];
            if (length > entry.parcel.size() - cursor) break;
            Field field;
            field.tag = tag;
            field.value.assign(entry.parcel.begin() + static_cast<std::ptrdiff_t>(cursor), entry.parcel.begin() + static_cast<std::ptrdiff_t>(cursor + length));
            if (tag == 0x31 && length >= 4) {
                value.references.push_back(static_cast<uint32_t>(field.value[0]) | (static_cast<uint32_t>(field.value[1]) << 8) | (static_cast<uint32_t>(field.value[2]) << 16) | (static_cast<uint32_t>(field.value[3]) << 24));
            }
            value.fields.push_back(std::move(field));
            cursor += length;
        }
        decoded.push_back(std::move(value));
    }
    return decoded;
}

} // namespace harborbook

