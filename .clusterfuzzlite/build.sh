#!/bin/bash -eu
cd "$SRC"
mkdir -p build
for src in bytes book decode routes review writer archive audit ledger timetable search recovery planning metrics reporting snapshot inventory comparison manifest integrity history serialization forecast retention
do
  "$CXX" $CXXFLAGS -std=c++17 -I"$SRC/include" -c "$SRC/src/${src}.cpp" -o "build/${src}.o"
done
COMMON_OBJS="build/bytes.o build/book.o build/decode.o build/routes.o build/review.o build/writer.o build/archive.o build/audit.o build/ledger.o build/timetable.o build/search.o build/recovery.o build/planning.o build/metrics.o build/reporting.o build/snapshot.o build/inventory.o build/comparison.o build/manifest.o build/integrity.o build/history.o build/serialization.o build/forecast.o build/retention.o"
"$CXX" $CXXFLAGS -std=c++17 -I"$SRC/include" "$SRC/fuzz/parser_fuzzer.cc" $COMMON_OBJS $LIB_FUZZING_ENGINE -o "$OUT/parser_fuzzer"
"$CXX" $CXXFLAGS -std=c++17 -I"$SRC/include" "$SRC/fuzz/decoder_fuzzer.cc" $COMMON_OBJS $LIB_FUZZING_ENGINE -o "$OUT/decoder_fuzzer"
"$CXX" $CXXFLAGS -std=c++17 -I"$SRC/include" "$SRC/fuzz/index_fuzzer.cc" $COMMON_OBJS $LIB_FUZZING_ENGINE -o "$OUT/index_fuzzer"
"$CXX" $CXXFLAGS -std=c++17 -I"$SRC/include" "$SRC/fuzz/recovery_fuzzer.cc" $COMMON_OBJS $LIB_FUZZING_ENGINE -o "$OUT/recovery_fuzzer"
