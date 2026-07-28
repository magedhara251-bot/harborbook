#include "harborbook/model.hpp"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace harborbook {
namespace {

std::string lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

bool contains(const std::string& value, const std::string& needle) {
    if (needle.empty()) return true;
    return lower(value).find(lower(needle)) != std::string::npos;
}

bool linked(const Document& document, uint32_t number) {
    const auto found = document.routes.outgoing.find(number);
    return found != document.routes.outgoing.end() && !found->second.empty();
}

std::string fields_text(const DecodedEntry& entry) {
    std::ostringstream out;
    for (const auto& field : entry.fields) {
        out << static_cast<unsigned>(field.tag) << ':';
        for (const uint8_t byte : field.value) {
            if (byte >= 0x20 && byte <= 0x7e) out << static_cast<char>(byte);
            else out << '.';
        }
        out << ' ';
    }
    return out.str();
}

std::size_t score(const Entry& entry, const SearchQuery& query, bool is_linked) {
    std::size_t value = 0;
    if (!query.text.empty() && contains(entry.category, query.text)) value += 8;
    if (!query.text.empty() && contains(entry.owner, query.text)) value += 6;
    if (!query.owner.empty()) value += 4;
    if (!query.category.empty()) value += 4;
    if (is_linked) value += 2;
    value += std::min<std::size_t>(entry.parcel.size(), 16);
    return value;
}

} // namespace

SearchQuery parse_search_query(const std::string& text) {
    SearchQuery query;
    std::istringstream input(text);
    std::string token;
    while (input >> token) {
        const std::size_t separator = token.find(':');
        if (separator == std::string::npos) {
            if (!query.text.empty()) query.text += ' ';
            query.text += token;
            continue;
        }
        const std::string key = lower(token.substr(0, separator));
        const std::string value = token.substr(separator + 1);
        try {
            if (key == "owner") query.owner = value;
            else if (key == "category") query.category = value;
            else if (key == "from") query.minimum_number = read_number(value);
            else if (key == "to") query.maximum_number = read_number(value);
            else if (key == "linked") query.links_only = value != "0" && lower(value) != "false";
            else {
                if (!query.text.empty()) query.text += ' ';
                query.text += token;
            }
        } catch (const ParseError&) {
            if (!query.text.empty()) query.text += ' ';
            query.text += token;
        }
    }
    if (query.minimum_number > query.maximum_number) std::swap(query.minimum_number, query.maximum_number);
    return query;
}

std::vector<SearchResult> search_document(const Document& document, const SearchQuery& query) {
    std::vector<SearchResult> results;
    for (std::size_t index = 0; index < document.entries.size(); ++index) {
        const Entry& entry = document.entries[index];
        if (entry.number < query.minimum_number || entry.number > query.maximum_number) continue;
        if (!query.owner.empty() && !contains(entry.owner, query.owner)) continue;
        if (!query.category.empty() && !contains(entry.category, query.category)) continue;
        const bool entry_linked = linked(document, entry.number);
        if (query.links_only && !entry_linked) continue;
        std::string detail = entry.owner + " / " + entry.category;
        if (index < document.decoded.size()) detail += " / " + fields_text(document.decoded[index]);
        if (!query.text.empty() && !contains(detail, query.text) && !contains(std::to_string(entry.number), query.text)) continue;
        SearchResult result;
        result.number = entry.number;
        result.headline = entry.category + " " + std::to_string(entry.number);
        result.detail = std::move(detail);
        result.score = score(entry, query, entry_linked);
        results.push_back(std::move(result));
    }
    std::stable_sort(results.begin(), results.end(), [](const SearchResult& left, const SearchResult& right) {
        if (left.score != right.score) return left.score > right.score;
        return left.number < right.number;
    });
    return results;
}

} // namespace harborbook
