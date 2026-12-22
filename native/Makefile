PYTHON ?= python3
PYTHON_CONFIG ?= $(PYTHON)-config
CPPFLAGS += $(shell $(PYTHON_CONFIG) --includes)
CFLAGS ?= -std=c23 -Wall -Wextra 
EXT_SUFFIX := $(shell $(PYTHON_CONFIG) --extension-suffix)
MODULE := build/sclerotix_native$(EXT_SUFFIX)
CC=gcc-16
.PHONY: all test clean

all: $(MODULE)

$(MODULE): src/uring_module.c src/uring_python.c include/uring_module.h |  build
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC -shared $(filter %.c,$^) $(LDFLAGS) -o $@

build:
	mkdir -p $@

test: all
	PYTHONPATH="$(CURDIR)/build" $(PYTHON) tests/test_hello.py

clean:
	rm -f $(MODULE)

test_uring:
	$(CC) $(CPPFLAGS) $(CFLAGS) src/uring_module.c tests/test_uring.c -o tests/test_uring

test_uring_write:
	$(CC) $(CPPFLAGS) $(CFLAGS) src/uring_module.c tests/test_uring_write.c -o tests/test_uring_write
