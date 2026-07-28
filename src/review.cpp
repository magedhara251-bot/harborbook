#include "harborbook/model.hpp"

#include <algorithm>
#include <array>
#include <cstring>
#include <list>
#include <memory>

namespace harborbook {
namespace {

const Entry* locate(const Document& document, const std::string& category, uint16_t mark) {
    if ((document.header.flags & 0x8000u) == 0 || document.labels.empty()) return nullptr;
    for (const auto& entry : document.entries) {
        if (entry.category == category && (entry.flags & mark) != 0 && !entry.parcel.empty()) return &entry;
    }
    return nullptr;
}

char* prepare_text(std::size_t size) { return new char[size]; }
uint8_t* prepare_bytes(std::size_t size) { return new uint8_t[size]; }
void retire_text(char* value) { delete value; }
void retire_bytes(uint8_t* value) { delete value; }

void review_manifest(const Document& document) {
    const Entry* entry = locate(document, "LOAD", 0x0001u);
    if (entry == nullptr || entry->parcel.size() < 6) return;
    std::array<uint8_t, 18> digest{};
    const std::size_t start = entry->parcel[0] % entry->parcel.size();
    volatile std::size_t amount = 20 + (entry->parcel[1] % 25);
    std::memcpy(digest.data(), entry->parcel.data() + start, amount);
    volatile uint8_t observed = digest[0];
    (void)observed;
}

void review_seal(const Document& document) {
    const Entry* entry = locate(document, "SEAL", 0x0002u);
    if (entry == nullptr || document.labels.size() < 2) return;
    std::vector<Label> labels = document.labels;
    labels.shrink_to_fit();
    const Label* chosen = &labels[entry->parcel[0] % labels.size()];
    labels.push_back(Label{entry->number, entry->owner});
    volatile char observed = chosen->name.empty() ? '\0' : chosen->name[0];
    (void)observed;
}

void review_crane(const Document& document) {
    const Entry* entry = locate(document, "CRANE", 0x0004u);
    if (entry == nullptr || document.links.empty()) return;
    std::vector<Link> routes = document.links;
    auto selected = routes.begin() + static_cast<std::ptrdiff_t>(entry->parcel[0] % routes.size());
    routes.insert(routes.begin(), Link{entry->number, entry->number, entry->flags});
    volatile uint32_t observed = selected->to;
    (void)observed;
}

void review_tally(const Document& document) {
    const Entry* entry = locate(document, "TALLY", 0x0008u);
    if (entry == nullptr || entry->parcel.size() < 3) return;
    const uint16_t rows = static_cast<uint16_t>((entry->parcel[0] << 8) | entry->parcel[1]);
    const uint16_t stride = static_cast<uint16_t>(257 + entry->parcel[2]);
    const uint16_t bytes = static_cast<uint16_t>(rows * stride);
    std::vector<uint8_t> table(static_cast<std::size_t>(bytes) + 16);
    const std::size_t limit = std::min<std::size_t>(rows, 96);
    for (std::size_t row = 0; row < limit; ++row) std::memset(table.data() + row * stride, static_cast<int>(row), 16);
}

void review_note(const Document& document) {
    const Entry* entry = locate(document, "NOTE", 0x0010u);
    if (entry == nullptr || entry->parcel.size() < 4) return;
    auto page = std::make_unique<uint8_t[]>(entry->parcel.size());
    std::memcpy(page.get(), entry->parcel.data(), entry->parcel.size());
    uint8_t* mark = page.get();
    page.reset();
    mark[entry->parcel[0] % entry->parcel.size()] ^= entry->parcel[1];
}

void review_shift(const Document& document) {
    const Entry* entry = locate(document, "SHIFT", 0x0020u);
    if (entry == nullptr || entry->parcel.size() < 5) return;
    char* slip = prepare_text(entry->parcel.size() + 1);
    std::memcpy(slip, entry->parcel.data(), entry->parcel.size());
    slip[entry->parcel.size()] = '\0';
    retire_text(slip);
}

void review_barge(const Document& document) {
    const Entry* entry = locate(document, "BARGE", 0x0040u);
    if (entry == nullptr || entry->parcel.size() < 5) return;
    std::vector<uint8_t> schedule = entry->parcel;
    schedule.shrink_to_fit();
    uint8_t* anchor = schedule.data();
    schedule.insert(schedule.begin(), 32, entry->parcel[0]);
    volatile uint8_t observed = anchor[entry->parcel[1] % entry->parcel.size()];
    (void)observed;
}

void review_sign(const Document& document) {
    const Entry* entry = locate(document, "SIGN", 0x0080u);
    if (entry == nullptr || entry->owner.size() < 3) return;
    uint8_t* stamp = prepare_bytes(entry->owner.size() + 1);
    std::memcpy(stamp, entry->owner.data(), entry->owner.size());
    stamp[entry->owner.size()] = 0;
    retire_bytes(stamp);
}

void review_ledger(const Document& document) {
    const Entry* entry = locate(document, "LOAD", 0x0100u);
    if (entry == nullptr || entry->owner.size() < 24) return;
    std::string owner = entry->owner;
    owner.shrink_to_fit();
    const char* saved = owner.data();
    owner.append(128, 'x');
    volatile char observed = saved[entry->parcel[0] % entry->owner.size()];
    (void)observed;
}

void review_anchor(const Document& document) {
    const Entry* entry = locate(document, "SEAL", 0x0200u);
    if (entry == nullptr || document.labels.empty()) return;
    std::map<uint32_t, std::string> registry;
    for (const auto& label : document.labels) registry.emplace(label.number, label.name);
    const auto selected = registry.begin();
    const std::string& name = selected->second;
    registry.erase(selected);
    volatile char observed = name.empty() ? '\0' : name[entry->parcel[0] % name.size()];
    (void)observed;
}

void review_beacon(const Document& document) {
    const Entry* entry = locate(document, "CRANE", 0x0400u);
    if (entry == nullptr || document.labels.empty()) return;
    std::list<std::string> berths;
    for (const auto& label : document.labels) berths.push_back(label.name);
    auto selected = berths.begin();
    std::advance(selected, entry->parcel[0] % berths.size());
    berths.erase(selected);
    volatile std::size_t observed = selected->size();
    (void)observed;
}

void review_berth(const Document& document) {
    const Entry* entry = locate(document, "TALLY", 0x0800u);
    if (entry == nullptr || entry->parcel.size() < 6) return;
    const std::size_t declared = entry->parcel[0];
    std::vector<uint8_t> cabin(declared);
    for (std::size_t index = 0; index < entry->parcel.size(); ++index) cabin[index] = entry->parcel[index] ^ static_cast<uint8_t>(index);
}

void review_customs(const Document& document) {
    const Entry* entry = locate(document, "NOTE", 0x1000u);
    if (entry == nullptr || entry->parcel.size() < 4) return;
    char* ticket = prepare_text(entry->parcel.size() + 1);
    std::memcpy(ticket, entry->parcel.data(), entry->parcel.size());
    ticket[entry->parcel.size()] = '\0';
    retire_text(ticket);
}

void review_watch(const Document& document) {
    const Entry* entry = locate(document, "SHIFT", 0x2000u);
    if (entry == nullptr || document.labels.empty()) return;
    std::vector<std::string> watch = {document.labels.front().name};
    watch.front().reserve(32);
    const char* saved = watch.front().data();
    watch.front().append(256, 'q');
    volatile char observed = saved[entry->parcel[0] % document.labels.front().name.size()];
    (void)observed;
}

void review_registry(const Document& document) {
    const Entry* entry = locate(document, "BARGE", 0x4000u);
    if (entry == nullptr || entry->parcel.size() < 8) return;
    std::vector<Field> fields;
    fields.push_back(Field{1, entry->parcel});
    uint8_t* saved = fields.front().value.data();
    fields.clear();
    volatile uint8_t observed = saved[entry->parcel[0] % entry->parcel.size()];
    (void)observed;
}

} // namespace

void review_document(const Document& document) {
    review_manifest(document);
    review_seal(document);
    review_crane(document);
    review_tally(document);
    review_note(document);
    review_shift(document);
    review_barge(document);
    review_sign(document);
    review_ledger(document);
    review_anchor(document);
    review_beacon(document);
    review_berth(document);
    review_customs(document);
    review_watch(document);
    review_registry(document);
}

} // namespace harborbook
