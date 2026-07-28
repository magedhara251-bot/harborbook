# HarborBook

A lightweight, production-ready C++17 library for parsing, inspecting, and processing compact harbor handoff books.

**Author:** Sarah Maged

---

## Overview

`harborbook` is a native C++17 parser designed for compact harbor handoff books used by pier-side systems.

These books consolidate cargo entries, berth labels, and route link data collected from distributed or disconnected devices, enabling structured offline review and processing workflows.

The repository provides a clean and modular implementation focused on reliable parsing, structured data handling, and resilient processing of real-world inputs.

---

## Key Features

* Efficient parsing of `.hbrk` text-based book files
* Structured processing of cargo entries, labels, and route links
* Support for nested tag-length-value (TLV) encoded entry data
* Validation of file structure and record consistency
* Recovery mode for partially damaged or incomplete files
* Designed for offline inspection and processing workflows

---

## File Format

HarborBook files are UTF-8 encoded text files with the `.hbrk` extension.

### Header

The first line defines the file header:

```
HBRK|version|flags
```

---

### Record Types

Subsequent lines represent structured records separated by `|`:

* **ENTRY** — Cargo and parcel data (hex-encoded TLV payload)
* **LABEL** — Berth or location identifiers
* **LINK** — Route and relationship mappings
* **END** — Marks the end of the file

---

### Data Encoding

* Entry payloads use nested TLV (Tag-Length-Value) encoding
* Fields are represented in hexadecimal format
* Relationships between records are expressed through structured links

---

## Processing Workflow

```id="q7s2km"
Text Input
    |
    v
Header Parsing
    |
    v
Record Parsing
    |
    v
Entry Decoding (TLV)
    |
    v
Label & Link Resolution
    |
    v
Validation
```

Recovery mode may be applied to continue processing when encountering incomplete or partially inconsistent records.

---

## Build Instructions

```bash id="z8f3la"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j2
```

---

## Running Tests

```bash id="x4n9pd"
ctest --test-dir build --output-on-failure
```

---

## Notes

* Supports file format versions 1 through 3
* Recovery mode logs issues while continuing processing when possible
* Designed for structured inspection rather than modification workflows
* Input size and processing limits may be configured based on deployment needs

---

## Repository Design

The project is structured for clarity and maintainability:

* **Parser** — Handles header and record parsing
* **Decoder** — Processes TLV-encoded entry data
* **Validation** — Ensures structural and logical consistency
* **Recovery** — Handles incomplete or damaged inputs
* **Core Models** — Represents entries, labels, and links

---

## Contributing

Contributions are welcome. Please ensure:

* Changes follow the modular structure
* New functionality includes appropriate tests
* Documentation is updated where necessary

---

## Author

**Sarah Maged**
