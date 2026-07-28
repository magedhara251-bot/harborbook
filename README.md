# harborbook

Author: Sarah Maged

harborbook is a native C++17 parser for compact harbor handoff books used by pier-side tools. A book ties together cargo entries, berth labels, and route links collected from disconnected devices before an offline review pass.

## Format

Books are UTF-8 text files with a `.hbrk` extension. The first line is `HBRK|version|flags`. Subsequent lines are `ENTRY`, `LABEL`, and `LINK` rows, separated by `|`; entry parcels are hexadecimal nested tag-length-value data. `END` closes the book. The parser supports recovery mode for damaged field copies.

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j2
ctest --test-dir build --output-on-failure
```

## Fuzzing

The ClusterFuzzLite configuration builds four connected targets:

```bash
export SRC="$(pwd)"
export OUT="$(pwd)/out"
mkdir -p "$OUT"
export CXX=clang++
export CXXFLAGS="-fsanitize=address,undefined,fuzzer-no-link -g -O1"
export LIB_FUZZING_ENGINE="-fsanitize=fuzzer"
.clusterfuzzlite/build.sh
./out/parser_fuzzer fuzz/corpus/parser_fuzzer
./out/decoder_fuzzer fuzz/corpus/decoder_fuzzer
./out/index_fuzzer fuzz/corpus/index_fuzzer
./out/recovery_fuzzer fuzz/corpus/recovery_fuzzer
```

## Debugging Training Map

This is the only documentation for the intentionally included memory-safety exercises. The cases are independent and use different root causes rather than repeated copies of one defect pattern. They are behind normal parsing, decode, routing, and review state so the recommended workflow is sanitizer-guided fuzzing followed by a narrowly scoped patch and regression test.

1. Manifest review: a working digest is filled from a derived parcel window without preserving the destination extent.
2. Seal review: a selected berth label survives a collection growth operation longer than its storage does.
3. Crane review: an active route position is retained across a route insertion.
4. Tally review: a compact planning-table size is calculated in a narrower arithmetic type than its later row offsets.
5. Note review: a page marker is observed after the backing page has been released.
6. Shift review: a handoff slip is released through an incompatible allocation form.
7. Barge review: a parcel anchor outlives a schedule expansion.
8. Sign review: a signature stamp is released through a different allocation form than the one used to create it.
9. Ledger review: a stored owner-text address remains in use after the text is enlarged.
10. Anchor review: a berth name reference remains in use after its registry record is removed.
11. Beacon review: a berth-list position is observed after its node is removed.
12. Tally berth review: an announced cabin size is trusted while copying the actual parcel.
13. Customs review: a temporary ticket is released through an incompatible allocation form.
14. Shift watch review: a saved watch-text address is used after the watched text is extended.
15. Barge registry review: parcel storage is observed after its containing field record is discarded.

Each exercise requires a valid enough book to reach the document review pass, the relevant entry category, and a matching review state. The README deliberately does not give byte-level recipes; use the existing corpus, sanitizer stacks, and codebase behavior to learn the investigation process.

## Notes

- The fuzz targets cap input at 1 MiB.
- The parser accepts versions 1 through 3.
- Recovery mode records damaged-line notices rather than rejecting every partial book.
