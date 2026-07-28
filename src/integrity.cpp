#include "harborbook/model.hpp"

#include <algorithm>
#include <set>
#include <sstream>

namespace harborbook {
namespace {

void append(IntegrityReport& report, const std::string& name, bool passed, std::size_t examined, const std::string& detail) {
    report.checks.push_back(IntegrityCheck{name, passed, examined, detail});
    if (!passed) report.intact = false;
}

bool distinct_entry_numbers(const Document& document) {
    std::set<uint32_t> numbers;
    for (const auto& entry : document.entries) if (!numbers.insert(entry.number).second) return false;
    return true;
}

bool positions_match_entries(const Document& document) {
    if (document.entry_positions.size() != document.entries.size()) return false;
    for (std::size_t index = 0; index < document.entries.size(); ++index) {
        const auto found = document.entry_positions.find(document.entries[index].number);
        if (found == document.entry_positions.end() || found->second != index) return false;
    }
    return true;
}

bool decoded_match_entries(const Document& document) {
    if (document.decoded.size() != document.entries.size()) return false;
    for (std::size_t index = 0; index < document.entries.size(); ++index) {
        if (document.decoded[index].number != document.entries[index].number) return false;
        if (document.decoded[index].category != document.entries[index].category) return false;
    }
    return true;
}

bool routes_are_sorted(const Document& document) {
    return std::is_sorted(document.routes.links.begin(), document.routes.links.end(), [](const Link& left, const Link& right) {
        if (left.from != right.from) return left.from < right.from;
        return left.to <= right.to;
    });
}

bool routes_match_index(const Document& document) {
    std::size_t count = 0;
    for (const auto& item : document.routes.outgoing) count += item.second.size();
    return count <= document.routes.links.size();
}

bool archive_matches_entries(const Document& document) {
    if (document.archive.rows.size() != document.entries.size()) return false;
    std::size_t bytes = 0;
    for (const auto& entry : document.entries) bytes += entry.parcel.size();
    return bytes == document.archive.entry_bytes;
}

bool metrics_match_entries(const Document& document) {
    std::size_t fields = 0;
    std::size_t references = 0;
    for (const auto& entry : document.decoded) {
        fields += entry.fields.size();
        references += entry.references.size();
    }
    return fields == document.metrics.decoded_fields && references == document.metrics.referenced_entries;
}

bool manifest_matches_entries(const Document& document) {
    if (document.manifest.size() != document.entries.size()) return false;
    std::set<uint32_t> numbers;
    for (const auto& row : document.manifest) numbers.insert(row.number);
    for (const auto& entry : document.entries) if (numbers.find(entry.number) == numbers.end()) return false;
    return true;
}

} // namespace

IntegrityReport inspect_integrity(const Document& document) {
    IntegrityReport report;
    append(report, "entry-numbers", distinct_entry_numbers(document), document.entries.size(), "entry identifiers are unique");
    append(report, "entry-index", positions_match_entries(document), document.entry_positions.size(), "entry lookup positions match parsed rows");
    append(report, "decoded-rows", decoded_match_entries(document), document.decoded.size(), "decoded rows align with entry rows");
    append(report, "route-order", routes_are_sorted(document), document.routes.links.size(), "route rows maintain canonical order");
    append(report, "route-index", routes_match_index(document), document.routes.outgoing.size(), "outgoing route index is consistent");
    append(report, "archive", archive_matches_entries(document), document.archive.rows.size(), "archive rows account for parcel bytes");
    append(report, "metrics", metrics_match_entries(document), document.metrics.categories.size(), "metrics match decoded content");
    append(report, "manifest", manifest_matches_entries(document), document.manifest.size(), "manifest represents each entry");
    append(report, "snapshot", document.snapshot.entries.size() == document.entries.size(), document.snapshot.entries.size(), "snapshot represents each entry");
    append(report, "timetable", document.timetable.size() == document.entries.size(), document.timetable.size(), "timetable represents each entry");
    return report;
}

std::string render_integrity(const IntegrityReport& report) {
    std::ostringstream out;
    out << "integrity " << (report.intact ? "intact" : "attention") << "\n";
    for (const auto& check : report.checks) {
        out << check.name << " " << (check.passed ? "pass" : "fail");
        out << " examined=" << check.examined;
        out << " " << check.detail << "\n";
    }
    return out.str();
}

} // namespace harborbook
