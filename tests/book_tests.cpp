#include "harborbook/model.hpp"

#include <cassert>
#include <string>
#include <vector>

int main() {
    const std::string text = "HBRK|1|0\nENTRY|1|LOAD|0|marina|010203\nLABEL|1|north\nLINK|1|1|2\nEND\n";
    const auto document = harborbook::parse_document(std::vector<uint8_t>(text.begin(), text.end()));
    assert(document.entries.size() == 1);
    assert(document.labels.size() == 1);
    assert(document.routes.links.size() == 1);
    assert(document.archive.rows.size() == 1);
    assert(document.ledger.lines.size() == 1);
    assert(document.timetable.size() == 1);
    assert(document.integrity.intact);
    assert(document.history.items.size() >= 2);
}
