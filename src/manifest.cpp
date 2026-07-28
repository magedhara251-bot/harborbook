#include "harborbook/model.hpp"

#include <algorithm>
#include <sstream>

namespace harborbook {
namespace {

std::string berth_for(const Document& document, uint32_t number) {
    for (const auto& event : document.timetable) if (event.entry_number == number) return event.berth;
    return "unassigned";
}

uint16_t priority_for(const Document& document, uint32_t number) {
    uint16_t priority = 0;
    for (const auto& order : document.operations.orders) if (order.entry_number == number) priority = std::max(priority, order.priority);
    return priority;
}

} // namespace

std::vector<ManifestRow> make_manifest(const Document& document) {
    std::vector<ManifestRow> rows;
    rows.reserve(document.entries.size());
    for (const auto& entry : document.entries) {
        ManifestRow row;
        row.number = entry.number;
        row.berth = berth_for(document, entry.number);
        row.owner = entry.owner;
        row.category = entry.category;
        row.parcel_bytes = entry.parcel.size();
        row.priority = priority_for(document, entry.number);
        rows.push_back(std::move(row));
    }
    std::stable_sort(rows.begin(), rows.end(), [](const ManifestRow& left, const ManifestRow& right) {
        if (left.berth != right.berth) return left.berth < right.berth;
        if (left.priority != right.priority) return left.priority > right.priority;
        return left.number < right.number;
    });
    return rows;
}

std::string render_manifest(const std::vector<ManifestRow>& rows) {
    std::ostringstream out;
    out << "number,berth,owner,category,parcel_bytes,priority\n";
    for (const auto& row : rows) {
        out << row.number << ',' << row.berth << ',' << row.owner << ',' << row.category << ',';
        out << row.parcel_bytes << ',' << row.priority << '\n';
    }
    return out.str();
}

} // namespace harborbook
