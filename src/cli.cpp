#include "harborbook/model.hpp"

#include <fstream>
#include <iostream>
#include <iterator>

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "usage: harborbook <inspect|json> <file>\n";
        return 2;
    }
    std::ifstream input(argv[2], std::ios::binary);
    if (!input) {
        std::cerr << "could not open input\n";
        return 2;
    }
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    try {
        const auto document = harborbook::parse_document(bytes);
        std::cout << (std::string(argv[1]) == "json" ? harborbook::write_json(document) : harborbook::write_report(document));
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}

