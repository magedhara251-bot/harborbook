#include "harborbook/model.hpp"

#include <iomanip>
#include <sstream>

namespace harborbook {
namespace {

std::string escaped(const std::string& value) {
    std::ostringstream out;
    for (const unsigned char c : value) {
        switch (c) {
            case '\\': out << "\\\\"; break;
            case '"': out << "\\\""; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20) out << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<unsigned>(c) << std::dec;
                else out << static_cast<char>(c);
                break;
        }
    }
    return out.str();
}

void write_entries(std::ostringstream& out, const Document& document, bool parcels) {
    out << "\"entries\":[";
    for (std::size_t index = 0; index < document.entries.size(); ++index) {
        const Entry& entry = document.entries[index];
        if (index != 0) out << ',';
        out << "{\"number\":" << entry.number;
        out << ",\"category\":\"" << escaped(entry.category) << "\"";
        out << ",\"owner\":\"" << escaped(entry.owner) << "\"";
        out << ",\"flags\":" << entry.flags;
        out << ",\"parcel_bytes\":" << entry.parcel.size();
        if (parcels) {
            out << ",\"parcel\":\"";
            for (const uint8_t byte : entry.parcel) out << std::hex << std::setw(2) << std::setfill('0') << static_cast<unsigned>(byte);
            out << std::dec << "\"";
        }
        out << '}';
    }
    out << ']';
}

void write_audit(std::ostringstream& out, const AuditReport& audit) {
    out << "\"audit\":{\"acceptable\":" << (audit.acceptable ? "true" : "false") << ",\"findings\":[";
    for (std::size_t index = 0; index < audit.findings.size(); ++index) {
        const AuditFinding& finding = audit.findings[index];
        if (index != 0) out << ',';
        out << "{\"level\":\"" << audit_level_name(finding.level) << "\"";
        out << ",\"code\":\"" << escaped(finding.code) << "\"";
        out << ",\"message\":\"" << escaped(finding.message) << "\"";
        out << ",\"entry\":" << finding.entry_number << '}';
    }
    out << "]}";
}

void write_history(std::ostringstream& out, const History& history) {
    out << "\"history\":[";
    for (std::size_t index = 0; index < history.items.size(); ++index) {
        const HistoryItem& item = history.items[index];
        if (index != 0) out << ',';
        out << "{\"minute\":" << item.minute;
        out << ",\"entry\":" << item.entry_number;
        out << ",\"action\":\"" << escaped(item.action) << "\"";
        out << ",\"detail\":\"" << escaped(item.detail) << "\"}";
    }
    out << ']';
}

} // namespace

std::string serialize_document(const Document& document, const ExportOptions& options) {
    std::ostringstream out;
    out << '{';
    out << "\"version\":" << static_cast<unsigned>(document.header.version);
    out << ",\"flags\":" << document.header.flags;
    out << ",\"fingerprint\":" << document.archive.fingerprint;
    out << ',';
    write_entries(out, document, options.include_parcels);
    out << ",\"links\":[";
    for (std::size_t index = 0; index < document.routes.links.size(); ++index) {
        const Link& link = document.routes.links[index];
        if (index != 0) out << ',';
        out << "{\"from\":" << link.from << ",\"to\":" << link.to << ",\"priority\":" << link.priority << '}';
    }
    out << ']';
    if (options.include_audit) { out << ','; write_audit(out, document.audit); }
    if (options.include_history) { out << ','; write_history(out, document.history); }
    out << '}';
    return out.str();
}

} // namespace harborbook
