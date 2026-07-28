#!/bin/bash -eu
cd "$SRC"
mkdir -p build
for src in bytes book decode routes review writer
do
  "$CXX" $CXXFLAGS -std=c++17 -I"$SRC/include" -c "$SRC/src/${src}.cpp" -o "build/${src}.o"
done
COMMON_OBJS="build/bytes.o build/book.o build/decode.o build/routes.o build/review.o build/writer.o"
"$CXX" $CXXFLAGS -std=c++17 -I"$SRC/include" "$SRC/fuzz/parser_fuzzer.cc" $COMMON_OBJS $LIB_FUZZING_ENGINE -o "$OUT/parser_fuzzer"
"$CXX" $CXXFLAGS -std=c++17 -I"$SRC/include" "$SRC/fuzz/decoder_fuzzer.cc" $COMMON_OBJS $LIB_FUZZING_ENGINE -o "$OUT/decoder_fuzzer"
"$CXX" $CXXFLAGS -std=c++17 -I"$SRC/include" "$SRC/fuzz/index_fuzzer.cc" $COMMON_OBJS $LIB_FUZZING_ENGINE -o "$OUT/index_fuzzer"
"$CXX" $CXXFLAGS -std=c++17 -I"$SRC/include" "$SRC/fuzz/recovery_fuzzer.cc" $COMMON_OBJS $LIB_FUZZING_ENGINE -o "$OUT/recovery_fuzzer"

