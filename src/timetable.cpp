#include "harborbook/model.hpp"

#include <algorithm>
#include <set>

namespace harborbook {
namespace {

uint32_t field_time(const DecodedEntry& entry) {
    for (const auto& field : entry.fields) {
        if (field.tag == 0x21 && field.value.size() >= 2) {
            const uint32_t raw = static_cast<uint32_t>(field.value[0]) | (static_cast<uint32_t>(field.value[1]) << 8);
            return raw % 1440u;
        }
    }
    return (entry.number * 17u + static_cast<uint32_t>(entry.fields.size()) * 23u) % 1440u;
}

std::string berth_for(const Document& document, const DecodedEntry& entry) {
    if (document.labels.empty()) return "unassigned";
    const std::size_t index = (entry.number + entry.fields.size()) % document.labels.size();
    return document.labels[index].name.empty() ? "unassigned" : document.labels[index].name;
}

bool has_arrival(const DecodedEntry& entry) {
    for (const auto& field : entry.fields) if (field.tag == 0x11) return true;
    return (entry.number & 1u) == 0;
}

} // namespace

std::vector<BerthEvent> build_timetable(const Document& document) {
    std::vector<BerthEvent> events;
    events.reserve(document.decoded.size());
    uint16_t sequence = 0;
    for (const auto& decoded : document.decoded) {
        BerthEvent event;
        event.entry_number = decoded.number;
        event.category = decoded.category;
        event.berth = berth_for(document, decoded);
        event.minute = field_time(decoded);
        event.sequence = sequence++;
        event.arrival = has_arrival(decoded);
        events.push_back(std::move(event));
    }
    std::stable_sort(events.begin(), events.end(), [](const BerthEvent& left, const BerthEvent& right) {
        if (left.minute != right.minute) return left.minute < right.minute;
        if (left.berth != right.berth) return left.berth < right.berth;
        return left.sequence < right.sequence;
    });
    return events;
}

std::map<std::string, std::size_t> berth_occupancy(const std::vector<BerthEvent>& events) {
    std::map<std::string, std::size_t> occupancy;
    std::set<std::pair<std::string, uint32_t>> seen;
    for (const auto& event : events) {
        const auto key = std::make_pair(event.berth, event.entry_number);
        if (seen.insert(key).second) ++occupancy[event.berth];
    }
    return occupancy;
}

} // namespace harborbook
