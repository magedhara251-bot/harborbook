#include "harborbook/model.hpp"

#include <algorithm>

namespace harborbook {
namespace {

void add(History& history, uint32_t minute, uint32_t number, const std::string& action, const std::string& detail) {
    history.items.push_back(HistoryItem{minute, number, action, detail});
    ++history.actions[action];
}

std::string owner_for(const Document& document, uint32_t number) {
    const auto found = document.entry_positions.find(number);
    return found == document.entry_positions.end() ? "unassigned" : document.entries[found->second].owner;
}

} // namespace

History build_history(const Document& document) {
    History history;
    for (const auto& event : document.timetable) {
        const std::string action = event.arrival ? "arrival" : "review";
        add(history, event.minute, event.entry_number, action, event.berth + " / " + owner_for(document, event.entry_number));
    }
    for (const auto& order : document.operations.orders) {
        add(history, order.start_minute, order.entry_number, "work-start", order.berth + " / priority " + std::to_string(order.priority));
        add(history, order.finish_minute, order.entry_number, "work-finish", order.berth + " / " + order.owner);
    }
    for (const auto& finding : document.audit.findings) {
        if (finding.entry_number != 0) add(history, 1440u, finding.entry_number, "audit-" + audit_level_name(finding.level), finding.code);
    }
    std::stable_sort(history.items.begin(), history.items.end(), [](const HistoryItem& left, const HistoryItem& right) {
        if (left.minute != right.minute) return left.minute < right.minute;
        if (left.entry_number != right.entry_number) return left.entry_number < right.entry_number;
        return left.action < right.action;
    });
    return history;
}

std::vector<HistoryItem> history_for_entry(const History& history, uint32_t number) {
    std::vector<HistoryItem> items;
    for (const auto& item : history.items) if (item.entry_number == number) items.push_back(item);
    return items;
}

} // namespace harborbook
