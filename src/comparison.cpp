#include "harborbook/model.hpp"

#include <algorithm>
#include <map>

namespace harborbook {
namespace {

std::map<uint32_t, SnapshotEntry> by_number(const BookSnapshot& snapshot) {
    std::map<uint32_t, SnapshotEntry> rows;
    for (const auto& entry : snapshot.entries) rows.emplace(entry.number, entry);
    return rows;
}

std::string description(const SnapshotEntry& entry) {
    return entry.owner + " / " + entry.category + " / routes=" + std::to_string(entry.route_count);
}

void add(ChangeSet& set, ChangeKind kind, uint32_t number, const std::string& detail) {
    if (kind != ChangeKind::Unchanged) set.same = false;
    set.changes.push_back(Change{kind, number, detail});
}

} // namespace

std::string change_kind_name(ChangeKind kind) {
    switch (kind) {
        case ChangeKind::Added: return "added";
        case ChangeKind::Removed: return "removed";
        case ChangeKind::Changed: return "changed";
        case ChangeKind::Unchanged: return "unchanged";
    }
    return "unknown";
}

ChangeSet compare_snapshots(const BookSnapshot& left, const BookSnapshot& right) {
    ChangeSet changes;
    const auto before = by_number(left);
    const auto after = by_number(right);
    auto first = before.begin();
    auto second = after.begin();
    while (first != before.end() || second != after.end()) {
        if (second == after.end() || (first != before.end() && first->first < second->first)) {
            add(changes, ChangeKind::Removed, first->first, description(first->second));
            ++first;
            continue;
        }
        if (first == before.end() || second->first < first->first) {
            add(changes, ChangeKind::Added, second->first, description(second->second));
            ++second;
            continue;
        }
        const SnapshotEntry& old_entry = first->second;
        const SnapshotEntry& new_entry = second->second;
        if (old_entry.digest != new_entry.digest || old_entry.route_count != new_entry.route_count) {
            add(changes, ChangeKind::Changed, old_entry.number, description(old_entry) + " -> " + description(new_entry));
        } else {
            add(changes, ChangeKind::Unchanged, old_entry.number, description(old_entry));
        }
        ++first;
        ++second;
    }
    std::stable_sort(changes.changes.begin(), changes.changes.end(), [](const Change& left_change, const Change& right_change) {
        if (left_change.number != right_change.number) return left_change.number < right_change.number;
        return static_cast<unsigned>(left_change.kind) < static_cast<unsigned>(right_change.kind);
    });
    return changes;
}

} // namespace harborbook
