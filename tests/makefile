CC      := gcc
CCFLAGS := -Wall -Wextra -Wconversion -Wno-unused-variable -Wno-unused-parameter -g
SRC     := ../src/parser.c ../src/affixes.c ../src/punct.c ../src/util.c ../src/html.c ../src/typifier.c

# Convert JSON test cases to TSV for the C runner (C has no JSON parser)
cases.tsv: cases.json
	jq -r '.[] | [.input, (.tokens | join("|")), ((.types // []) | map(tostring) | join("|"))] | @tsv' $< > $@

test_tokenizer: test_tokenizer.c $(SRC)
	$(CC) $(CCFLAGS) -o $@ $^

run_cases: run_cases.c $(SRC) cases.tsv
	$(CC) $(CCFLAGS) -o $@ run_cases.c $(SRC)

test: test_tokenizer run_cases
	./test_tokenizer
	./run_cases cases.tsv

clean:
	rm -f test_tokenizer run_cases cases.tsv

.PHONY: test clean
