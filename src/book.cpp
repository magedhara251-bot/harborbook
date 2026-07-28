#include "harborbook/model.hpp"

#include <sstream>

namespace harborbook {
namespace {

void read_header(Document& document, const std::string& line) {
    const auto fields = split_line(line, '|');
    if (fields.size() != 3 || fields[0] != "HBRK") throw ParseError("missing HBRK header");
    const uint32_t version = read_number(fields[1]);
    if (version == 0 || version > 3) throw ParseError("unsupported book version");
    document.header.version = static_cast<uint8_t>(version);
    document.header.flags = read_short(fields[2]);
}

void read_entry(Document& document, const std::vector<std::string>& fields, const Options& options) {
    if (fields.size() != 6) throw ParseError("entry has the wrong field count");
    if (document.entries.size() >= options.maximum_entries) throw ParseError("too many entries");
    Entry entry;
    entry.number = read_number(fields[1]);
    entry.category = fields[2];
    entry.flags = read_short(fields[3]);
    entry.owner = fields[4];
    entry.parcel = read_hex(fields[5]);
    if (entry.category.size() < 3 || entry.category.size() > 12) throw ParseError("entry category is not usable");
    document.entries.push_back(std::move(entry));
}

void read_label(Document& document, const std::vector<std::string>& fields) {
    if (fields.size() != 3) throw ParseError("label has the wrong field count");
    document.labels.push_back(Label{read_number(fields[1]), fields[2]});
}

void read_link(Document& document, const std::vector<std::string>& fields) {
    if (fields.size() != 4) throw ParseError("link has the wrong field count");
    document.links.push_back(Link{read_number(fields[1]), read_number(fields[2]), read_short(fields[3])});
}

} // namespace

Document parse_document(const std::vector<uint8_t>& bytes, const Options& options) {
    if (bytes.size() > (1u << 20)) throw ParseError("book is too large");
    const std::string text(bytes.begin(), bytes.end());
    std::istringstream input(text);
    std::string line;
    Document document;
    if (!std::getline(input, line)) throw ParseError("empty book");
    read_header(document, line);
    while (std::getline(input, line)) {
        if (line.empty()) continue;
        try {
            const auto fields = split_line(line, '|');
            if (fields.empty()) continue;
            if (fields[0] == "ENTRY") read_entry(document, fields, options);
            else if (fields[0] == "LABEL") read_label(document, fields);
            else if (fields[0] == "LINK") read_link(document, fields);
            else if (fields[0] == "END") break;
            else throw ParseError("unknown book line");
        } catch (const ParseError&) {
            if (!options.recovery) throw;
            document.notices.push_back("ignored damaged line");
        }
    }
    if (document.entries.empty()) throw ParseError("book has no entries");
    rebuild_document(document);
    return document;
}

void rebuild_document(Document& document) {
    document.entry_positions.clear();
    for (std::size_t index = 0; index < document.entries.size(); ++index) document.entry_positions[document.entries[index].number] = index;
    document.decoded = decode_entries(document.entries);
    document.routes = build_routes(document.links, document.decoded);
    document.archive = build_archive_summary(document);
    document.audit = audit_document(document);
    document.ledger = build_ledger(document);
    document.timetable = build_timetable(document);
    document.recovery = plan_recovery(document);
    document.operations = plan_operations(document, document.timetable);
    document.metrics = collect_metrics(document);
    document.snapshot = make_snapshot(document);
    document.inventory = build_inventory(document);
    document.manifest = make_manifest(document);
    document.integrity = inspect_integrity(document);
    document.history = build_history(document);
    review_document(document);
}

} // namespace harborbook
