CC      := gcc
CCFLAGS := -Wall -Wextra -Wconversion -Wno-unused-variable -Wno-unused-parameter -g
SRC     := ../src/parser.c ../src/affixes.c ../src/punct.c ../src/util.c ../src/html.c ../src/typifier.c

# Fuzzing (requires clang with libFuzzer)
FUZZ_CC      := clang
FUZZ_CFLAGS  := -Wall -Wextra -g -O1 -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer
FUZZ_TIME    ?= 60

# Convert JSON test cases to TSV for the C runner (C has no JSON parser)
cases.tsv: cases.json
	jq -r '.[] | [.input, (.tokens | join("|")), ((.types // []) | map(tostring) | join("|"))] | @tsv' $< > $@

test_tokenizer: test_tokenizer.c $(SRC)
	$(CC) $(CCFLAGS) -o $@ $^

run_cases: run_cases.c $(SRC) cases.tsv
	$(CC) $(CCFLAGS) -o $@ run_cases.c $(SRC)

fuzz_tokenizer: fuzz_tokenizer.c $(SRC)
	$(FUZZ_CC) $(FUZZ_CFLAGS) -o $@ $^

fuzz: fuzz_tokenizer

fuzz-run: fuzz_tokenizer
	@mkdir -p corpus
	@cp seeds/* corpus/ 2>/dev/null || true
	./fuzz_tokenizer -max_total_time=$(FUZZ_TIME) -print_final_stats=1 \
	  -artifact_prefix=./crash- corpus/ 2>&1 | tail -20

fuzz-smoke: fuzz_tokenizer
	@mkdir -p corpus
	@cp seeds/* corpus/ 2>/dev/null || true
	./fuzz_tokenizer -max_total_time=10 -runs=10000 corpus/ 2>&1 | tail -5

test: test_tokenizer run_cases
	./test_tokenizer
	./run_cases cases.tsv

clean:
	rm -f test_tokenizer run_cases cases.tsv fuzz_tokenizer
	rm -rf corpus crash-*

.PHONY: test clean fuzz fuzz-run fuzz-smoke
