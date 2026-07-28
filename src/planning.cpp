#include "harborbook/model.hpp"

#include <algorithm>
#include <map>

namespace harborbook {
namespace {

uint16_t priority_for(const Document& document, uint32_t number) {
    uint16_t priority = 1;
    for (const auto& link : document.routes.links) if (link.from == number) priority = std::max(priority, link.priority);
    const auto found = document.entry_positions.find(number);
    if (found != document.entry_positions.end()) priority = static_cast<uint16_t>(priority + (document.entries[found->second].flags & 0x000fu));
    return priority;
}

uint32_t duration_for(const Document& document, const BerthEvent& event) {
    const auto found = document.entry_positions.find(event.entry_number);
    if (found == document.entry_positions.end()) return 15;
    const Entry& entry = document.entries[found->second];
    const uint32_t base = event.arrival ? 20u : 12u;
    return base + static_cast<uint32_t>(entry.parcel.size() % 91u) + static_cast<uint32_t>(entry.category.size() * 3u);
}

std::string owner_for(const Document& document, uint32_t number) {
    const auto found = document.entry_positions.find(number);
    return found == document.entry_positions.end() ? "unassigned" : document.entries[found->second].owner;
}

} // namespace

OperationPlan plan_operations(const Document& document, const std::vector<BerthEvent>& events) {
    OperationPlan plan;
    std::map<std::string, uint32_t> berth_available;
    for (const auto& event : events) {
        WorkOrder order;
        order.entry_number = event.entry_number;
        order.berth = event.berth;
        order.owner = owner_for(document, event.entry_number);
        order.priority = priority_for(document, event.entry_number);
        const uint32_t available = berth_available[event.berth];
        order.start_minute = std::max(event.minute, available);
        order.finish_minute = order.start_minute + duration_for(document, event);
        berth_available[event.berth] = order.finish_minute + 5u;
        plan.orders.push_back(std::move(order));
    }
    std::stable_sort(plan.orders.begin(), plan.orders.end(), [](const WorkOrder& left, const WorkOrder& right) {
        if (left.start_minute != right.start_minute) return left.start_minute < right.start_minute;
        if (left.priority != right.priority) return left.priority > right.priority;
        return left.entry_number < right.entry_number;
    });
    plan.active_berths = berth_available.size();
    if (!plan.orders.empty()) {
        plan.first_minute = plan.orders.front().start_minute;
        plan.last_minute = std::max_element(plan.orders.begin(), plan.orders.end(), [](const WorkOrder& left, const WorkOrder& right) { return left.finish_minute < right.finish_minute; })->finish_minute;
    }
    return plan;
}

} // namespace harborbook
