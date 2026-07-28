#include "harborbook/model.hpp"

#include <algorithm>
#include <cctype>
#include <set>
#include <sstream>

namespace harborbook {
namespace {

bool blank(const std::string& value) {
    return std::all_of(value.begin(), value.end(), [](unsigned char c) { return std::isspace(c) != 0; });
}

bool printable(const std::string& value) {
    return std::all_of(value.begin(), value.end(), [](unsigned char c) { return c >= 0x20 && c <= 0x7e; });
}

bool known_category(const std::string& category) {
    static const std::set<std::string> categories = {"BARGE", "CRANE", "LOAD", "NOTE", "SEAL", "SHIFT", "SIGN", "TALLY"};
    return categories.find(category) != categories.end();
}

void add(AuditReport& report, AuditLevel level, const std::string& code, const std::string& message, uint32_t number = 0) {
    report.findings.push_back(AuditFinding{level, code, message, number});
    switch (level) {
        case AuditLevel::Note: ++report.notes; break;
        case AuditLevel::Advisory: ++report.advisories; break;
        case AuditLevel::Attention: ++report.attentions; break;
        case AuditLevel::Blocker: ++report.blockers; report.acceptable = false; break;
    }
}

std::string number_text(uint32_t number) {
    return std::to_string(number);
}

void audit_header(const Document& document, AuditReport& report) {
    if (document.header.version == 1) add(report, AuditLevel::Note, "legacy-version", "book uses the first exchange revision");
    if ((document.header.flags & 0x0001u) != 0) add(report, AuditLevel::Advisory, "manual-review", "book requests manual berth review");
    if ((document.header.flags & 0x0002u) != 0 && document.links.empty()) add(report, AuditLevel::Attention, "empty-route-plan", "route-plan marker is present without links");
    if (document.entries.size() > 1024) add(report, AuditLevel::Attention, "large-book", "book has a large number of entries");
    if (document.labels.empty()) add(report, AuditLevel::Advisory, "unlabeled-book", "book contains no berth labels");
}

void audit_entries(const Document& document, AuditReport& report) {
    std::set<uint32_t> numbers;
    std::map<std::string, std::size_t> owner_count;
    for (const auto& entry : document.entries) {
        if (!numbers.insert(entry.number).second) add(report, AuditLevel::Blocker, "duplicate-entry", "entry number appears more than once", entry.number);
        if (!known_category(entry.category)) add(report, AuditLevel::Advisory, "unlisted-category", "entry category is not part of the usual harbor vocabulary", entry.number);
        if (entry.owner.empty() || blank(entry.owner)) add(report, AuditLevel::Attention, "missing-owner", "entry has no usable owner", entry.number);
        if (!printable(entry.owner)) add(report, AuditLevel::Attention, "owner-encoding", "entry owner contains non-printable text", entry.number);
        if (entry.parcel.empty()) add(report, AuditLevel::Advisory, "empty-parcel", "entry has no parcel data", entry.number);
        if (entry.parcel.size() > 4096) add(report, AuditLevel::Attention, "large-parcel", "entry parcel exceeds the desk-review size", entry.number);
        if ((entry.flags & 0x0003u) == 0x0003u) add(report, AuditLevel::Note, "combined-review", "entry carries two independent review markers", entry.number);
        if (entry.category == "SIGN" && entry.owner.size() < 3) add(report, AuditLevel::Advisory, "short-signatory", "signature entry has a short owner name", entry.number);
        if (entry.category == "TALLY" && entry.parcel.size() < 3) add(report, AuditLevel::Attention, "short-tally", "tally entry lacks its compact planning fields", entry.number);
        if (entry.category == "LOAD" && entry.parcel.size() < 4) add(report, AuditLevel::Attention, "short-load", "load entry lacks its working parcel window", entry.number);
        ++owner_count[entry.owner];
    }
    for (const auto& item : owner_count) {
        if (item.second > 64) add(report, AuditLevel::Advisory, "owner-concentration", "one owner contributes many entries: " + item.first);
    }
}

void audit_labels(const Document& document, AuditReport& report) {
    std::set<uint32_t> numbers;
    std::set<std::string> names;
    for (const auto& label : document.labels) {
        if (!numbers.insert(label.number).second) add(report, AuditLevel::Advisory, "duplicate-label-number", "berth label number appears more than once", label.number);
        if (!names.insert(label.name).second) add(report, AuditLevel::Note, "duplicate-label-name", "berth label name is shared by multiple records", label.number);
        if (label.name.empty() || blank(label.name)) add(report, AuditLevel::Attention, "empty-label", "berth label has no readable name", label.number);
        if (!printable(label.name)) add(report, AuditLevel::Attention, "label-encoding", "berth label has non-printable text", label.number);
        if (label.name.size() > 96) add(report, AuditLevel::Advisory, "long-label", "berth label is longer than desk displays expect", label.number);
    }
}

void audit_links(const Document& document, AuditReport& report) {
    std::set<uint32_t> known;
    for (const auto& entry : document.entries) known.insert(entry.number);
    std::set<std::pair<uint32_t, uint32_t>> pairs;
    for (const auto& link : document.routes.links) {
        const auto pair = std::make_pair(link.from, link.to);
        if (!pairs.insert(pair).second) add(report, AuditLevel::Note, "repeated-route", "route appears more than once", link.from);
        if (known.find(link.from) == known.end()) add(report, AuditLevel::Attention, "unknown-route-source", "route source has no entry: " + number_text(link.from));
        if (known.find(link.to) == known.end()) add(report, AuditLevel::Advisory, "unknown-route-target", "route target has no entry: " + number_text(link.to));
        if (link.from == link.to) add(report, AuditLevel::Note, "self-route", "route points back to its source", link.from);
        if (link.priority > 4096) add(report, AuditLevel::Advisory, "high-priority", "route priority is above normal desk range", link.from);
    }
}

void audit_decoded(const Document& document, AuditReport& report) {
    if (document.decoded.size() != document.entries.size()) add(report, AuditLevel::Blocker, "decode-count", "decoded entry count differs from parsed entry count");
    for (const auto& decoded : document.decoded) {
        std::set<uint8_t> tags;
        for (const auto& field : decoded.fields) {
            if (!tags.insert(field.tag).second) add(report, AuditLevel::Note, "repeated-field", "entry repeats a parcel field tag", decoded.number);
            if (field.value.empty()) add(report, AuditLevel::Advisory, "empty-field", "entry has an empty parcel field", decoded.number);
            if (field.value.size() > 255) add(report, AuditLevel::Attention, "wide-field", "entry field is wider than the compact form", decoded.number);
        }
        if (decoded.fields.empty()) add(report, AuditLevel::Note, "opaque-parcel", "entry parcel has no complete fields", decoded.number);
        if (decoded.references.size() > 32) add(report, AuditLevel::Advisory, "many-references", "entry contains many embedded route references", decoded.number);
    }
}

} // namespace

std::string audit_level_name(AuditLevel level) {
    switch (level) {
        case AuditLevel::Note: return "note";
        case AuditLevel::Advisory: return "advisory";
        case AuditLevel::Attention: return "attention";
        case AuditLevel::Blocker: return "blocker";
    }
    return "unknown";
}

AuditReport audit_document(const Document& document) {
    AuditReport report;
    audit_header(document, report);
    audit_entries(document, report);
    audit_labels(document, report);
    audit_links(document, report);
    audit_decoded(document, report);
    if (!document.notices.empty()) add(report, AuditLevel::Note, "recovery-notices", "recovery retained one or more damaged lines");
    if (document.archive.entry_bytes == 0) add(report, AuditLevel::Note, "empty-archive", "archive summary has no parcel bytes");
    return report;
}

} // namespace harborbook
