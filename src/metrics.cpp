#include "harborbook/model.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <numeric>

namespace harborbook {
namespace {

double mean(const std::vector<std::size_t>& values) {
    if (values.empty()) return 0.0;
    const std::size_t sum = std::accumulate(values.begin(), values.end(), std::size_t{0});
    return static_cast<double>(sum) / static_cast<double>(values.size());
}

std::size_t link_count(const Document& document, uint32_t number) {
    const auto found = document.routes.outgoing.find(number);
    return found == document.routes.outgoing.end() ? 0 : found->second.size();
}

} // namespace

BookMetrics collect_metrics(const Document& document) {
    BookMetrics metrics;
    std::vector<std::size_t> parcels;
    std::vector<std::size_t> links;
    parcels.reserve(document.entries.size());
    links.reserve(document.entries.size());
    for (const auto& entry : document.entries) {
        parcels.push_back(entry.parcel.size());
        links.push_back(link_count(document, entry.number));
        metrics.owner_characters += entry.owner.size();
        ++metrics.categories[entry.category];
    }
    for (const auto& label : document.labels) metrics.label_characters += label.name.size();
    for (const auto& decoded : document.decoded) {
        metrics.decoded_fields += decoded.fields.size();
        metrics.referenced_entries += decoded.references.size();
    }
    metrics.mean_parcel_size = mean(parcels);
    metrics.mean_link_count = mean(links);
    return metrics;
}

} // namespace harborbook
