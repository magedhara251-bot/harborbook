#include "harborbook/model.hpp"

#include <algorithm>
#include <set>

namespace harborbook {
namespace {

std::string category_for_notice(const std::string& notice) {
    if (notice.find("line") != std::string::npos) return "line";
    if (notice.find("entry") != std::string::npos) return "entry";
    if (notice.find("link") != std::string::npos) return "link";
    return "book";
}

std::string action_for_notice(const std::string& notice) {
    if (notice.find("ignored") != std::string::npos) return "retain adjacent records";
    if (notice.find("clipped") != std::string::npos) return "clip record payload";
    if (notice.find("duplicate") != std::string::npos) return "reassign local number";
    return "review at the next desk pass";
}

bool has_label(const Document& document, uint32_t number) {
    return std::any_of(document.labels.begin(), document.labels.end(), [number](const Label& label) { return label.number == number; });
}

bool has_entry(const Document& document, uint32_t number) {
    return document.entry_positions.find(number) != document.entry_positions.end();
}

void add(RecoveryPlan& plan, std::size_t line, const std::string& category, const std::string& action, const std::string& detail) {
    plan.items.push_back(RecoveryItem{line, category, action, detail});
}

} // namespace

RecoveryPlan plan_recovery(const Document& document) {
    RecoveryPlan plan;
    plan.needed = !document.notices.empty();
    std::size_t line = 1;
    for (const auto& notice : document.notices) {
        add(plan, line++, category_for_notice(notice), action_for_notice(notice), notice);
        ++plan.discarded_lines;
    }
    std::set<uint32_t> labels;
    for (const auto& label : document.labels) {
        if (!labels.insert(label.number).second) {
            plan.needed = true;
            add(plan, 0, "label", "keep first label", "duplicate berth label number " + std::to_string(label.number));
        } else {
            ++plan.retained_lines;
        }
    }
    for (const auto& entry : document.entries) {
        if (entry.parcel.empty()) {
            plan.needed = true;
            add(plan, 0, "entry", "retain header only", "empty parcel for entry " + std::to_string(entry.number));
        } else {
            ++plan.retained_lines;
        }
        if (!has_label(document, entry.number) && !document.labels.empty()) {
            add(plan, 0, "entry", "assign nearest berth", "entry has no matching label " + std::to_string(entry.number));
        }
    }
    for (const auto& link : document.routes.links) {
        if (!has_entry(document, link.from)) {
            plan.needed = true;
            add(plan, 0, "link", "remove source route", "route source missing " + std::to_string(link.from));
        } else if (!has_entry(document, link.to)) {
            add(plan, 0, "link", "mark target pending", "route target missing " + std::to_string(link.to));
        } else {
            ++plan.retained_lines;
        }
    }
    std::stable_sort(plan.items.begin(), plan.items.end(), [](const RecoveryItem& left, const RecoveryItem& right) {
        if (left.category != right.category) return left.category < right.category;
        return left.detail < right.detail;
    });
    return plan;
}

} // namespace harborbook
