#include <cstddef>
#include <cstdint>
#include <vector>
#include "harborbook/model.hpp"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, std::size_t size) {
    if (size > (1u << 20)) return 0;
    try { auto document = harborbook::parse_document(std::vector<uint8_t>(data, data + size), harborbook::Options{true}); harborbook::rebuild_document(document); (void)harborbook::write_report(document); } catch (const std::exception&) {}
    return 0;
}

