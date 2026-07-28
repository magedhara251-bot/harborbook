#include "harborbook/model.hpp"

#include <algorithm>

namespace harborbook {

RouteTable build_routes(const std::vector<Link>& links, const std::vector<DecodedEntry>& decoded) {
    RouteTable table;
    table.links = links;
    for (const auto& entry : decoded) {
        for (const uint32_t reference : entry.references) table.links.push_back(Link{entry.number, reference, static_cast<uint16_t>(entry.fields.size())});
    }
    std::stable_sort(table.links.begin(), table.links.end(), [](const Link& left, const Link& right) {
        return left.from == right.from ? left.to < right.to : left.from < right.from;
    });
    for (const auto& link : table.links) table.outgoing[link.from].push_back(link.to);
    return table;
}

} // namespace harborbook

