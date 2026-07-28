#include "harborbook/model.hpp"

#include <algorithm>
#include <map>
#include <tuple>

namespace harborbook {
namespace {

struct Key {
    std::string berth;
    uint32_t minute = 0;
    bool operator<(const Key& other) const { return std::tie(berth, minute) < std::tie(other.berth, other.minute); }
};

const Entry* entry_for(const Document& document, uint32_t number) {
    const auto found = document.entry_positions.find(number);
    return found == document.entry_positions.end() ? nullptr : &document.entries[found->second];
}

} // namespace

Forecast forecast_load(const Document& document) {
    Forecast forecast;
    std::map<Key, ForecastPoint> grouped;
    for (const auto& order : document.operations.orders) {
        const uint32_t bucket = (order.start_minute / 60u) * 60u;
        const Key key{order.berth, bucket};
        auto found = grouped.find(key);
        if (found == grouped.end()) {
            ForecastPoint point;
            point.berth = order.berth;
            point.minute = bucket;
            found = grouped.emplace(key, std::move(point)).first;
        }
        ++found->second.expected_entries;
        const Entry* entry = entry_for(document, order.entry_number);
        found->second.expected_bytes += entry == nullptr ? 0 : entry->parcel.size();
        ++forecast.total_entries;
        forecast.total_bytes += entry == nullptr ? 0 : entry->parcel.size();
    }
    forecast.points.reserve(grouped.size());
    for (auto& item : grouped) forecast.points.push_back(std::move(item.second));
    std::stable_sort(forecast.points.begin(), forecast.points.end(), [](const ForecastPoint& left, const ForecastPoint& right) {
        if (left.minute != right.minute) return left.minute < right.minute;
        return left.berth < right.berth;
    });
    return forecast;
}

} // namespace harborbook
