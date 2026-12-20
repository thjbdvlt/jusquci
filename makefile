SRC := $(wildcard src/*.c)
HEADERS := $(wildcard src/*.h)
CCFLAGS := -Wall -Wextra -Wconversion -Wno-unused-variable -Wno-unused-parameter
OBJS := $(SRC:.c=.o)

VERSION := 0.2.0

bindings := postgresql/jusquci.so \
						cli/jusquci \
						python/jusqucy/jusqucy.so

R_SRC := $(wildcard src/*.c) $(wildcard src/*.h)

all: jusquci.so

jusquci.so: $(SRC) $(HEADERS)
	gcc -fPIC -shared -o $@ $(CCFLAGS) $^

bindings: $(bindings) rust r

$(bindings): $(SRC)
	$(MAKE) -C $(@D)

rust: $(SRC)
	$(MAKE) -C rust build

# R package: copy core sources into r/src/ then install
r: $(R_SRC)
	cp src/*.c src/*.h r/src/
	cd r && R CMD INSTALL --no-multiarch --with-keep.source .

r-test: r
	cd r && R CMD check --no-manual --no-build-vignettes .

clean:
	rm -f jusquci.so
	$(MAKE) clean -C postgresql
	$(MAKE) clean -C cli
	$(MAKE) clean -C rust
	$(MAKE) clean -C tests
	$(MAKE) clean -C python/jusqucy
	rm -rf python/build python/*.egg-info
	rm -f r/src/parser.c r/src/affixes.c r/src/punct.c r/src/util.c \
	      r/src/html.c r/src/typifier.c \
	      r/src/parser.h r/src/affixes.h r/src/punct.h r/src/util.h \
	      r/src/html.h r/src/typifier.h
	rm -rf r/src/*.o r/src/*.so

test:
	$(MAKE) test -C tests
	$(MAKE) test -C python/tests
	$(MAKE) test -C rust
	Rscript -e 'library(testthat); library(jusquci); test_dir("r/tests/testthat")'

fuzz:
	$(MAKE) -C tests fuzz

fuzz-run:
	$(MAKE) -C tests fuzz-run

.PHONY: all clean bindings test r r-test rust fuzz fuzz-run
