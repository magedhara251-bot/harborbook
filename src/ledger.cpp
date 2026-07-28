#include "harborbook/model.hpp"

#include <algorithm>
#include <set>
#include <tuple>

namespace harborbook {
namespace {

struct Key {
    std::string owner;
    std::string category;
    bool operator<(const Key& other) const {
        return std::tie(owner, category) < std::tie(other.owner, other.category);
    }
};

uint64_t contribution(const Entry& entry) {
    uint64_t value = entry.number;
    value = value * 33u + entry.flags;
    value = value * 33u + entry.parcel.size();
    for (const uint8_t byte : entry.parcel) value = (value * 131u) ^ byte;
    return value;
}

std::size_t link_count(const Document& document, uint32_t number) {
    const auto found = document.routes.outgoing.find(number);
    return found == document.routes.outgoing.end() ? 0 : found->second.size();
}

LedgerLine& line_for(std::map<Key, LedgerLine>& lines, const Entry& entry) {
    const Key key{entry.owner, entry.category};
    auto found = lines.find(key);
    if (found == lines.end()) {
        LedgerLine line;
        line.owner = entry.owner;
        line.category = entry.category;
        found = lines.emplace(key, std::move(line)).first;
    }
    return found->second;
}

void sort_lines(std::vector<LedgerLine>& lines) {
    std::stable_sort(lines.begin(), lines.end(), [](const LedgerLine& left, const LedgerLine& right) {
        if (left.owner != right.owner) return left.owner < right.owner;
        if (left.parcel_bytes != right.parcel_bytes) return left.parcel_bytes > right.parcel_bytes;
        return left.category < right.category;
    });
}

} // namespace

LedgerSummary build_ledger(const Document& document) {
    LedgerSummary summary;
    std::map<Key, LedgerLine> grouped;
    std::set<std::string> owners;
    std::set<std::string> categories;
    std::set<uint32_t> known_numbers;
    for (const auto& entry : document.entries) known_numbers.insert(entry.number);
    for (const auto& entry : document.entries) {
        LedgerLine& line = line_for(grouped, entry);
        ++line.entries;
        line.parcel_bytes += entry.parcel.size();
        line.outbound_links += link_count(document, entry.number);
        line.balance ^= contribution(entry);
        summary.parcel_total += entry.parcel.size();
        owners.insert(entry.owner);
        categories.insert(entry.category);
    }
    for (const auto& link : document.routes.links) {
        if (known_numbers.find(link.to) == known_numbers.end()) ++summary.unresolved_targets;
    }
    summary.represented_owners = owners.size();
    summary.represented_categories = categories.size();
    summary.lines.reserve(grouped.size());
    for (auto& item : grouped) summary.lines.push_back(std::move(item.second));
    sort_lines(summary.lines);
    return summary;
}

std::vector<LedgerLine> ledger_for_owner(const LedgerSummary& summary, const std::string& owner) {
    std::vector<LedgerLine> rows;
    for (const auto& line : summary.lines) if (line.owner == owner) rows.push_back(line);
    std::stable_sort(rows.begin(), rows.end(), [](const LedgerLine& left, const LedgerLine& right) {
        if (left.parcel_bytes != right.parcel_bytes) return left.parcel_bytes > right.parcel_bytes;
        return left.category < right.category;
    });
    return rows;
}

} // namespace harborbook
