# Compiler and flags
CC = gcc
CFLAGS_DEBUG = -g -O0 -Wall -MMD -MP -I./
CFLAGS_RELEASE = -O3 -Wall -MMD -MP -I./

PARSON = parson.c

# Default to debug build if BUILD not set
BUILD ?= debug
ifeq ($(BUILD),release)
    CFLAGS = $(CFLAGS_RELEASE)
else
    CFLAGS = $(CFLAGS_DEBUG)
endif

# Libraries
LIBS_COMMON = -lcurl -lhiredis -lcjson -lpcre
LIBS_LMDB = -llmdb

# Binaries and their sources/libs
BINARIES = final final_lmdb import_lmdb final_uthash final_pred_pair final_by_class_pred_pair final_by_classic_class_pred_pair

final_SRC = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_final.c $(PARSON)
final_LIBS = $(LIBS_COMMON)
final_OUT = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_final

final_lmdb_SRC = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_final_ver_lmdb.c $(PARSON)
final_lmdb_LIBS = $(LIBS_COMMON) $(LIBS_LMDB)
final_lmdb_OUT = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_final_ver_lmdb

import_lmdb_SRC = ArangoDB/Export-redis-data-to-lmdb/import-redis-data-to-lmdb.c
import_lmdb_LIBS = $(LIBS_LMDB)
import_lmdb_OUT = ArangoDB/Export-redis-data-to-lmdb/import-redis-data-to-lmdb

final_uthash_SRC = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_final_ver_uthash.c $(PARSON)
final_uthash_LIBS = $(LIBS_COMMON)
final_uthash_OUT = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_final_ver_uthash

final_pred_pair_SRC = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_pred_pair_final.c $(PARSON)
final_pred_pair_LIBS = $(LIBS_COMMON)
final_pred_pair_OUT = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_pred_pair_final

final_by_class_pred_pair_SRC = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_by_class_pred_pair_final.c $(PARSON)
final_by_class_pred_pair_LIBS = $(LIBS_COMMON)
final_by_class_pred_pair_OUT = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_by_class_pred_pair_final

final_by_classic_class_pred_pair_SRC = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_by_classic_class_pred_pair_final.c $(PARSON)
final_by_classic_class_pred_pair_LIBS = $(LIBS_COMMON)
final_by_classic_class_pred_pair_OUT = ArangoDB/arangodb_oneCollectPerPredicate_b_proc_and_bench_quer_by_classic_class_pred_pair_final

# Phony targets
.PHONY: all clean run-% help debug release run-%-debug run-%-release

# Build all binaries
all: $(BINARIES)

# Pattern rule to build each binary
$(BINARIES):
	$(CC) $(CFLAGS) $($@_SRC) -o $($@_OUT) $($@_LIBS)

# Explicit debug/release builds
debug: BUILD=debug
debug: clean all

release: BUILD=release
release: clean all

# Run binary by short name (using current BUILD mode)
run-%:
	./$($*_OUT)

# Run in debug mode (forces rebuild of only the requested binary) and open gdb
run-%-debug:
	$(MAKE) BUILD=debug clean $*
	$(eval BIN=$($*_OUT))
	gdb ./$(BIN)

# Run in release mode (forces rebuild of only the requested binary)
run-%-release:
	$(MAKE) BUILD=release clean $*
	./$($*_OUT)

# Clean all object, dependency, and binary files
clean:
	rm -f $(foreach bin,$(BINARIES),$($(bin)_OUT))
	rm -f $(foreach src,$(final_SRC) $(final_lmdb_SRC) $(import_lmdb_SRC),$(src:.c=.o) $(src:.c=.d))

# Include all dependency files (.d) if they exist
-include $(foreach src,$(final_SRC) $(final_lmdb_SRC) $(import_lmdb_SRC),$(src:.c=.d))

# Help target
help:
	@echo "Available targets:"
	@echo "  make                Build all binaries (debug mode by default)"
	@echo "  make BUILD=release  Build all binaries with optimizations"
	@echo "  make debug          Clean + rebuild everything in debug mode"
	@echo "  make release        Clean + rebuild everything in release mode"
	@echo "  make run-<name>     Run a binary (names: $(BINARIES))"
	@echo "  make run-<name>-debug    Rebuild in debug mode and run with gdb"
	@echo "  make run-<name>-release  Rebuild in release mode and run normally"
