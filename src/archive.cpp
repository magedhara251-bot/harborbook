#include "harborbook/model.hpp"

#include <algorithm>
#include <array>
#include <iomanip>
#include <sstream>

namespace harborbook {
namespace {

constexpr uint64_t kOffset = 1469598103934665603ull;
constexpr uint64_t kPrime = 1099511628211ull;

void mix_byte(uint64_t& value, uint8_t byte) {
    value ^= byte;
    value *= kPrime;
}

void mix_text(uint64_t& value, const std::string& text) {
    for (const unsigned char byte : text) mix_byte(value, byte);
    mix_byte(value, 0xff);
}

void mix_number(uint64_t& value, uint64_t number) {
    for (unsigned shift = 0; shift < 64; shift += 8) mix_byte(value, static_cast<uint8_t>(number >> shift));
}

uint64_t parcel_digest(const Entry& entry) {
    uint64_t value = kOffset;
    mix_number(value, entry.number);
    mix_text(value, entry.category);
    mix_text(value, entry.owner);
    mix_number(value, entry.flags);
    for (const uint8_t byte : entry.parcel) mix_byte(value, byte);
    return value;
}

std::string digest_text(uint64_t value) {
    std::ostringstream out;
    out << std::hex << std::setfill('0') << std::setw(16) << value;
    return out.str();
}

std::string parcel_preview(const ArchiveRow& row) {
    std::ostringstream out;
    out << row.category << " / " << row.owner;
    out << " / " << row.parcel_size << " bytes";
    return out.str();
}

} // namespace

uint64_t archive_fingerprint(const Document& document) {
    uint64_t value = kOffset;
    mix_number(value, document.header.version);
    mix_number(value, document.header.flags);
    std::vector<const Entry*> ordered;
    ordered.reserve(document.entries.size());
    for (const auto& entry : document.entries) ordered.push_back(&entry);
    std::stable_sort(ordered.begin(), ordered.end(), [](const Entry* left, const Entry* right) {
        if (left->number != right->number) return left->number < right->number;
        if (left->category != right->category) return left->category < right->category;
        return left->owner < right->owner;
    });
    for (const Entry* entry : ordered) mix_number(value, parcel_digest(*entry));
    std::vector<Link> links = document.links;
    std::stable_sort(links.begin(), links.end(), [](const Link& left, const Link& right) {
        if (left.from != right.from) return left.from < right.from;
        if (left.to != right.to) return left.to < right.to;
        return left.priority < right.priority;
    });
    for (const auto& link : links) {
        mix_number(value, link.from);
        mix_number(value, link.to);
        mix_number(value, link.priority);
    }
    return value;
}

ArchiveSummary build_archive_summary(const Document& document) {
    ArchiveSummary summary;
    summary.fingerprint = archive_fingerprint(document);
    summary.link_count = document.routes.links.size();
    summary.rows.reserve(document.entries.size());
    for (const auto& entry : document.entries) {
        ArchiveRow row;
        row.number = entry.number;
        row.category = entry.category;
        row.owner = entry.owner;
        row.parcel_size = entry.parcel.size();
        row.digest = parcel_digest(entry);
        summary.entry_bytes += row.parcel_size;
        summary.rows.push_back(std::move(row));
    }
    std::stable_sort(summary.rows.begin(), summary.rows.end(), [](const ArchiveRow& left, const ArchiveRow& right) {
        if (left.owner != right.owner) return left.owner < right.owner;
        if (left.category != right.category) return left.category < right.category;
        return left.number < right.number;
    });
    return summary;
}

std::string render_archive(const ArchiveSummary& archive) {
    std::ostringstream out;
    out << "fingerprint " << digest_text(archive.fingerprint) << "\n";
    out << "payload bytes " << archive.entry_bytes << "\n";
    out << "route links " << archive.link_count << "\n";
    for (const auto& row : archive.rows) {
        out << row.number << " | " << parcel_preview(row) << " | " << digest_text(row.digest) << "\n";
    }
    return out.str();
}

} // namespace harborbook
