#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace harborbook {

struct Document;

enum class AuditLevel : uint8_t { Note, Advisory, Attention, Blocker };

struct ArchiveRow { uint32_t number = 0; std::string category; std::string owner; std::size_t parcel_size = 0; uint64_t digest = 0; };
struct ArchiveSummary { uint64_t fingerprint = 0; std::size_t entry_bytes = 0; std::size_t link_count = 0; std::vector<ArchiveRow> rows; };

struct AuditFinding { AuditLevel level = AuditLevel::Note; std::string code; std::string message; uint32_t entry_number = 0; };
struct AuditReport { bool acceptable = true; std::size_t notes = 0; std::size_t advisories = 0; std::size_t attentions = 0; std::size_t blockers = 0; std::vector<AuditFinding> findings; };

struct LedgerLine { std::string owner; std::string category; std::size_t entries = 0; std::size_t parcel_bytes = 0; std::size_t outbound_links = 0; uint64_t balance = 0; };
struct LedgerSummary { std::size_t represented_owners = 0; std::size_t represented_categories = 0; std::size_t unresolved_targets = 0; uint64_t parcel_total = 0; std::vector<LedgerLine> lines; };

struct BerthEvent { uint32_t entry_number = 0; std::string berth; std::string category; uint32_t minute = 0; uint16_t sequence = 0; bool arrival = false; };

struct SearchQuery { std::string text; std::string owner; std::string category; uint32_t minimum_number = 0; uint32_t maximum_number = 0xffffffffu; bool links_only = false; };
struct SearchResult { uint32_t number = 0; std::string headline; std::string detail; std::size_t score = 0; };

struct RecoveryItem { std::size_t line = 0; std::string category; std::string action; std::string detail; };
struct RecoveryPlan { bool needed = false; std::size_t retained_lines = 0; std::size_t discarded_lines = 0; std::vector<RecoveryItem> items; };

struct WorkOrder { uint32_t entry_number = 0; std::string berth; std::string owner; uint32_t start_minute = 0; uint32_t finish_minute = 0; uint16_t priority = 0; };
struct OperationPlan { std::size_t active_berths = 0; uint32_t first_minute = 0; uint32_t last_minute = 0; std::vector<WorkOrder> orders; };

struct BookMetrics { std::size_t decoded_fields = 0; std::size_t referenced_entries = 0; std::size_t owner_characters = 0; std::size_t label_characters = 0; double mean_parcel_size = 0.0; double mean_link_count = 0.0; std::map<std::string, std::size_t> categories; };

struct SnapshotEntry { uint32_t number = 0; std::string owner; std::string category; uint64_t digest = 0; std::size_t route_count = 0; };
struct BookSnapshot { uint64_t fingerprint = 0; uint8_t version = 0; std::vector<SnapshotEntry> entries; std::map<std::string, std::size_t> owners; };
struct InventoryLine { std::string berth; std::string owner; std::size_t entries = 0; std::size_t parcel_bytes = 0; std::size_t pending_routes = 0; };
struct InventorySummary { std::size_t berths = 0; std::size_t owners = 0; std::vector<InventoryLine> lines; };
enum class ChangeKind : uint8_t { Added, Removed, Changed, Unchanged };
struct Change { ChangeKind kind = ChangeKind::Unchanged; uint32_t number = 0; std::string detail; };
struct ChangeSet { bool same = true; std::vector<Change> changes; };
struct ManifestRow { uint32_t number = 0; std::string berth; std::string owner; std::string category; std::size_t parcel_bytes = 0; uint16_t priority = 0; };
struct IntegrityCheck { std::string name; bool passed = false; std::size_t examined = 0; std::string detail; };
struct IntegrityReport { bool intact = true; std::vector<IntegrityCheck> checks; };
struct HistoryItem { uint32_t minute = 0; uint32_t entry_number = 0; std::string action; std::string detail; };
struct History { std::vector<HistoryItem> items; std::map<std::string, std::size_t> actions; };
struct ExportOptions { bool include_parcels = false; bool include_audit = true; bool include_history = false; };
struct ForecastPoint { std::string berth; uint32_t minute = 0; std::size_t expected_entries = 0; std::size_t expected_bytes = 0; };
struct Forecast { std::vector<ForecastPoint> points; std::size_t total_entries = 0; std::size_t total_bytes = 0; };
struct RetentionEntry { uint32_t number = 0; std::string owner; std::string action; uint32_t due_minute = 0; };
struct RetentionPlan { std::vector<RetentionEntry> entries; std::size_t keep = 0; std::size_t archive = 0; std::size_t remove = 0; };

uint64_t archive_fingerprint(const Document& document);
ArchiveSummary build_archive_summary(const Document& document);
std::string render_archive(const ArchiveSummary& archive);
AuditReport audit_document(const Document& document);
std::string audit_level_name(AuditLevel level);
LedgerSummary build_ledger(const Document& document);
std::vector<LedgerLine> ledger_for_owner(const LedgerSummary& summary, const std::string& owner);
std::vector<BerthEvent> build_timetable(const Document& document);
std::map<std::string, std::size_t> berth_occupancy(const std::vector<BerthEvent>& events);
SearchQuery parse_search_query(const std::string& text);
std::vector<SearchResult> search_document(const Document& document, const SearchQuery& query);
RecoveryPlan plan_recovery(const Document& document);
OperationPlan plan_operations(const Document& document, const std::vector<BerthEvent>& events);
BookMetrics collect_metrics(const Document& document);
std::string render_operating_report(const Document& document);
BookSnapshot make_snapshot(const Document& document);
std::string render_snapshot(const BookSnapshot& snapshot);
InventorySummary build_inventory(const Document& document);
std::vector<InventoryLine> inventory_for_berth(const InventorySummary& inventory, const std::string& berth);
ChangeSet compare_snapshots(const BookSnapshot& left, const BookSnapshot& right);
std::string change_kind_name(ChangeKind kind);
std::vector<ManifestRow> make_manifest(const Document& document);
std::string render_manifest(const std::vector<ManifestRow>& rows);
IntegrityReport inspect_integrity(const Document& document);
std::string render_integrity(const IntegrityReport& report);
History build_history(const Document& document);
std::vector<HistoryItem> history_for_entry(const History& history, uint32_t number);
std::string serialize_document(const Document& document, const ExportOptions& options = {});
Forecast forecast_load(const Document& document);
RetentionPlan plan_retention(const Document& document, uint32_t current_minute);

} // namespace harborbook
