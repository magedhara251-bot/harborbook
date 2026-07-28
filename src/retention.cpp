#include "harborbook/model.hpp"

#include <algorithm>

namespace harborbook {
namespace {

uint32_t minute_for(const Document& document, uint32_t number) {
    for (const auto& event : document.timetable) if (event.entry_number == number) return event.minute;
    return 0;
}

std::string action_for(const Entry& entry, uint32_t age) {
    if (entry.category == "SIGN" || entry.category == "SEAL") return "keep";
    if (age < 240u) return "keep";
    if (age < 720u) return "archive";
    return "remove";
}

} // namespace

RetentionPlan plan_retention(const Document& document, uint32_t current_minute) {
    RetentionPlan plan;
    plan.entries.reserve(document.entries.size());
    for (const auto& entry : document.entries) {
        const uint32_t recorded = minute_for(document, entry.number);
        const uint32_t age = current_minute >= recorded ? current_minute - recorded : 0;
        const std::string action = action_for(entry, age);
        if (action == "keep") ++plan.keep;
        else if (action == "archive") ++plan.archive;
        else ++plan.remove;
        plan.entries.push_back(RetentionEntry{entry.number, entry.owner, action, current_minute + (action == "keep" ? 1440u : 60u)});
    }
    std::stable_sort(plan.entries.begin(), plan.entries.end(), [](const RetentionEntry& left, const RetentionEntry& right) {
        if (left.action != right.action) return left.action < right.action;
        if (left.due_minute != right.due_minute) return left.due_minute < right.due_minute;
        return left.number < right.number;
    });
    return plan;
}

} // namespace harborbook
