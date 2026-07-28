#include "harborbook/model.hpp"

#include <iomanip>
#include <sstream>

namespace harborbook {
namespace {

void write_audit(std::ostringstream& out, const AuditReport& audit) {
    out << "audit\n";
    out << "  acceptable: " << (audit.acceptable ? "yes" : "no") << "\n";
    out << "  notes: " << audit.notes << "\n";
    out << "  advisories: " << audit.advisories << "\n";
    out << "  attentions: " << audit.attentions << "\n";
    out << "  blockers: " << audit.blockers << "\n";
    for (const auto& finding : audit.findings) {
        out << "  " << audit_level_name(finding.level) << " " << finding.code;
        if (finding.entry_number != 0) out << " entry=" << finding.entry_number;
        out << " " << finding.message << "\n";
    }
}

void write_ledger(std::ostringstream& out, const LedgerSummary& ledger) {
    out << "ledger\n";
    out << "  owners: " << ledger.represented_owners << "\n";
    out << "  categories: " << ledger.represented_categories << "\n";
    out << "  unresolved targets: " << ledger.unresolved_targets << "\n";
    out << "  parcel total: " << ledger.parcel_total << "\n";
    for (const auto& line : ledger.lines) {
        out << "  " << line.owner << " / " << line.category;
        out << " entries=" << line.entries;
        out << " bytes=" << line.parcel_bytes;
        out << " routes=" << line.outbound_links;
        out << " balance=" << line.balance << "\n";
    }
}

void write_operations(std::ostringstream& out, const OperationPlan& plan) {
    out << "operations\n";
    out << "  active berths: " << plan.active_berths << "\n";
    out << "  range: " << plan.first_minute << "-" << plan.last_minute << "\n";
    for (const auto& order : plan.orders) {
        out << "  " << order.entry_number << " " << order.berth;
        out << " owner=" << order.owner;
        out << " " << order.start_minute << "-" << order.finish_minute;
        out << " priority=" << order.priority << "\n";
    }
}

void write_metrics(std::ostringstream& out, const BookMetrics& metrics) {
    out << "metrics\n";
    out << "  decoded fields: " << metrics.decoded_fields << "\n";
    out << "  embedded references: " << metrics.referenced_entries << "\n";
    out << "  owner characters: " << metrics.owner_characters << "\n";
    out << "  label characters: " << metrics.label_characters << "\n";
    out << "  mean parcel size: " << std::fixed << std::setprecision(2) << metrics.mean_parcel_size << "\n";
    out << "  mean route count: " << std::fixed << std::setprecision(2) << metrics.mean_link_count << "\n";
    for (const auto& category : metrics.categories) out << "  category " << category.first << "=" << category.second << "\n";
}

void write_recovery(std::ostringstream& out, const RecoveryPlan& recovery) {
    out << "recovery\n";
    out << "  needed: " << (recovery.needed ? "yes" : "no") << "\n";
    out << "  retained: " << recovery.retained_lines << "\n";
    out << "  discarded: " << recovery.discarded_lines << "\n";
    for (const auto& item : recovery.items) {
        out << "  " << item.category << " " << item.action << " " << item.detail << "\n";
    }
}

} // namespace

std::string render_operating_report(const Document& document) {
    std::ostringstream out;
    out << "harborbook operating report\n";
    out << "version " << static_cast<unsigned>(document.header.version) << "\n";
    out << "entries " << document.entries.size() << "\n";
    out << "labels " << document.labels.size() << "\n";
    out << "routes " << document.routes.links.size() << "\n";
    write_audit(out, document.audit);
    write_ledger(out, document.ledger);
    write_operations(out, document.operations);
    write_metrics(out, document.metrics);
    write_recovery(out, document.recovery);
    return out.str();
}

} // namespace harborbook
