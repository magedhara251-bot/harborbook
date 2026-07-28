#include "harborbook/model.hpp"

#include <sstream>

namespace harborbook {

std::string write_report(const Document& document) {
    std::ostringstream out;
    out << "Harbor book v" << static_cast<unsigned>(document.header.version) << "\n";
    out << "entries: " << document.entries.size() << "\n";
    out << "labels: " << document.labels.size() << "\n";
    out << "links: " << document.routes.links.size() << "\n";
    out << "audit findings: " << document.audit.findings.size() << "\n";
    out << "ledger lines: " << document.ledger.lines.size() << "\n";
    out << "timetable events: " << document.timetable.size() << "\n";
    out << "work orders: " << document.operations.orders.size() << "\n";
    return out.str();
}

std::string write_json(const Document& document) {
    std::ostringstream out;
    out << "{\"version\":" << static_cast<unsigned>(document.header.version);
    out << ",\"entries\":" << document.entries.size();
    out << ",\"routes\":" << document.routes.links.size() << "}";
    return out.str();
}

} // namespace harborbook
