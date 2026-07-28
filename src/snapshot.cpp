#include "harborbook/model.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>

namespace harborbook {
namespace {

uint64_t entry_digest(const Entry& entry) {
    uint64_t value = 0xcbf29ce484222325ull;
    const auto add = [&value](uint8_t byte) { value = (value ^ byte) * 0x100000001b3ull; };
    for (unsigned shift = 0; shift < 32; shift += 8) add(static_cast<uint8_t>(entry.number >> shift));
    for (const unsigned char c : entry.owner) add(c);
    add(0xff);
    for (const unsigned char c : entry.category) add(c);
    add(0xfe);
    for (const uint8_t byte : entry.parcel) add(byte);
    return value;
}

std::size_t routes_for(const Document& document, uint32_t number) {
    const auto found = document.routes.outgoing.find(number);
    return found == document.routes.outgoing.end() ? 0 : found->second.size();
}

std::string digest_text(uint64_t value) {
    std::ostringstream out;
    out << std::hex << std::setfill('0') << std::setw(16) << value;
    return out.str();
}

} // namespace

BookSnapshot make_snapshot(const Document& document) {
    BookSnapshot snapshot;
    snapshot.version = document.header.version;
    snapshot.fingerprint = archive_fingerprint(document);
    snapshot.entries.reserve(document.entries.size());
    for (const auto& entry : document.entries) {
        SnapshotEntry row;
        row.number = entry.number;
        row.owner = entry.owner;
        row.category = entry.category;
        row.digest = entry_digest(entry);
        row.route_count = routes_for(document, entry.number);
        ++snapshot.owners[row.owner];
        snapshot.entries.push_back(std::move(row));
    }
    std::stable_sort(snapshot.entries.begin(), snapshot.entries.end(), [](const SnapshotEntry& left, const SnapshotEntry& right) {
        if (left.number != right.number) return left.number < right.number;
        if (left.category != right.category) return left.category < right.category;
        return left.owner < right.owner;
    });
    return snapshot;
}

std::string render_snapshot(const BookSnapshot& snapshot) {
    std::ostringstream out;
    out << "snapshot version=" << static_cast<unsigned>(snapshot.version) << "\n";
    out << "fingerprint=" << digest_text(snapshot.fingerprint) << "\n";
    out << "owners=" << snapshot.owners.size() << "\n";
    for (const auto& owner : snapshot.owners) out << "owner " << owner.first << " entries=" << owner.second << "\n";
    for (const auto& entry : snapshot.entries) {
        out << "entry " << entry.number << " owner=" << entry.owner;
        out << " category=" << entry.category;
        out << " routes=" << entry.route_count;
        out << " digest=" << digest_text(entry.digest) << "\n";
    }
    return out.str();
}

} // namespace harborbook
