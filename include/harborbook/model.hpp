#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>
#include "harborbook/services.hpp"

namespace harborbook {

class ParseError : public std::runtime_error {
public:
    explicit ParseError(const std::string& message) : std::runtime_error(message) {}
};

struct Header {
    uint8_t version = 0;
    uint16_t flags = 0;
};

struct Entry {
    uint32_t number = 0;
    std::string category;
    uint16_t flags = 0;
    std::string owner;
    std::vector<uint8_t> parcel;
};

struct Label {
    uint32_t number = 0;
    std::string name;
};

struct Link {
    uint32_t from = 0;
    uint32_t to = 0;
    uint16_t priority = 0;
};

struct Field {
    uint8_t tag = 0;
    std::vector<uint8_t> value;
};

struct DecodedEntry {
    uint32_t number = 0;
    std::string category;
    std::vector<Field> fields;
    std::vector<uint32_t> references;
};

struct RouteTable {
    std::vector<Link> links;
    std::map<uint32_t, std::vector<uint32_t>> outgoing;
};

struct Options {
    bool recovery = false;
    std::size_t maximum_entries = 2048;
};

struct Document {
    Header header;
    std::vector<Entry> entries;
    std::vector<Label> labels;
    std::vector<Link> links;
    std::vector<DecodedEntry> decoded;
    RouteTable routes;
    std::unordered_map<uint32_t, std::size_t> entry_positions;
    std::vector<std::string> notices;
    ArchiveSummary archive;
    AuditReport audit;
    LedgerSummary ledger;
    std::vector<BerthEvent> timetable;
    RecoveryPlan recovery;
    OperationPlan operations;
    BookMetrics metrics;
    BookSnapshot snapshot;
    InventorySummary inventory;
    std::vector<ManifestRow> manifest;
    IntegrityReport integrity;
    History history;
};

uint32_t read_number(const std::string& text);
uint16_t read_short(const std::string& text);
std::vector<uint8_t> read_hex(const std::string& text);
std::vector<std::string> split_line(const std::string& text, char separator);

Document parse_document(const std::vector<uint8_t>& bytes, const Options& options = {});
void rebuild_document(Document& document);
std::vector<DecodedEntry> decode_entries(const std::vector<Entry>& entries);
RouteTable build_routes(const std::vector<Link>& links, const std::vector<DecodedEntry>& decoded);
void review_document(const Document& document);
std::string write_report(const Document& document);
std::string write_json(const Document& document);

} // namespace harborbook
