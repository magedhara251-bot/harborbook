#include "harborbook/model.hpp"

#include <algorithm>
#include <map>
#include <tuple>

namespace harborbook {
namespace {

struct Key {
    std::string berth;
    std::string owner;
    bool operator<(const Key& other) const { return std::tie(berth, owner) < std::tie(other.berth, other.owner); }
};

std::string berth_for(const Document& document, uint32_t number) {
    for (const auto& event : document.timetable) if (event.entry_number == number) return event.berth;
    return "unassigned";
}

std::size_t pending_for(const Document& document, uint32_t number) {
    std::size_t pending = 0;
    const auto routes = document.routes.outgoing.find(number);
    if (routes == document.routes.outgoing.end()) return pending;
    for (const uint32_t target : routes->second) if (document.entry_positions.find(target) == document.entry_positions.end()) ++pending;
    return pending;
}

} // namespace

InventorySummary build_inventory(const Document& document) {
    InventorySummary inventory;
    std::map<Key, InventoryLine> lines;
    std::map<std::string, bool> berths;
    std::map<std::string, bool> owners;
    for (const auto& entry : document.entries) {
        const std::string berth = berth_for(document, entry.number);
        const Key key{berth, entry.owner};
        auto found = lines.find(key);
        if (found == lines.end()) {
            InventoryLine line;
            line.berth = berth;
            line.owner = entry.owner;
            found = lines.emplace(key, std::move(line)).first;
        }
        ++found->second.entries;
        found->second.parcel_bytes += entry.parcel.size();
        found->second.pending_routes += pending_for(document, entry.number);
        berths[berth] = true;
        owners[entry.owner] = true;
    }
    inventory.berths = berths.size();
    inventory.owners = owners.size();
    inventory.lines.reserve(lines.size());
    for (auto& item : lines) inventory.lines.push_back(std::move(item.second));
    std::stable_sort(inventory.lines.begin(), inventory.lines.end(), [](const InventoryLine& left, const InventoryLine& right) {
        if (left.berth != right.berth) return left.berth < right.berth;
        if (left.pending_routes != right.pending_routes) return left.pending_routes > right.pending_routes;
        return left.owner < right.owner;
    });
    return inventory;
}

std::vector<InventoryLine> inventory_for_berth(const InventorySummary& inventory, const std::string& berth) {
    std::vector<InventoryLine> rows;
    for (const auto& line : inventory.lines) if (line.berth == berth) rows.push_back(line);
    std::stable_sort(rows.begin(), rows.end(), [](const InventoryLine& left, const InventoryLine& right) {
        if (left.parcel_bytes != right.parcel_bytes) return left.parcel_bytes > right.parcel_bytes;
        return left.owner < right.owner;
    });
    return rows;
}

} // namespace harborbook
