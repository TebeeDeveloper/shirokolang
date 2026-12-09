CC       ?= gcc
INCLUDES := -I. -Ishrkoc -Ishrko
CFLAGS   := -std=c23 -O3 -Wall -Wextra -Wpedantic $(INCLUDES) -w -ldl -static
SOFLAGS  := -fPIC -shared
LDFLAGS  := -lm

BUILD_DIR      := build
LIB_OUT_DIR    := ../lib
OBJ_SHRK_DIR   := $(BUILD_DIR)/obj_shrkc
OBJ_SHRKO_DIR  := $(BUILD_DIR)/obj_shrko
OBJ_SHRKOV_DIR := $(BUILD_DIR)/obj_shrkov

SHRK_BIN   := $(BUILD_DIR)/shrkoc
SHRKO_BIN  := $(BUILD_DIR)/shrko
SHRKOV_BIN := $(BUILD_DIR)/shrkov

SHRK_CORE_SRCS := shrkoc/lexer.c shrkoc/parser.c shrkoc/sema.c shrkoc/bc_writer.c shrkoc/codegen.c
SHRKO_CORE_SRCS := shrko/vm.c shrko/module.c

SHRK_SRCS   := shrkoc/main.c $(SHRK_CORE_SRCS)
SHRKO_SRCS  := shrko/main.c $(SHRKO_CORE_SRCS)
SHRKOV_SRCS := shrkov.c $(SHRK_CORE_SRCS) $(SHRKO_CORE_SRCS)

MOD_SRCS   := $(wildcard mod/*.c)
MOD_SOS    := $(patsubst mod/%.c,$(LIB_OUT_DIR)/%.so,$(MOD_SRCS))

SHRK_OBJS   := $(patsubst %.c,$(OBJ_SHRK_DIR)/%.o,$(SHRK_SRCS))
SHRKO_OBJS  := $(patsubst %.c,$(OBJ_SHRKO_DIR)/%.o,$(SHRKO_SRCS))
SHRKOV_OBJS := $(patsubst %.c,$(OBJ_SHRKOV_DIR)/%.o,$(SHRKOV_SRCS))

.PHONY: all mods run clean

all: $(SHRK_BIN) $(SHRKO_BIN) $(SHRKOV_BIN) mods

mods: $(MOD_SOS)

$(SHRK_BIN): $(SHRK_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(SHRKO_BIN): $(SHRKO_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(SHRKOV_BIN): $(SHRKOV_OBJS)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

$(LIB_OUT_DIR)/%.so: mod/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(SOFLAGS) $< -o $@ $(LDFLAGS)

$(OBJ_SHRK_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(OBJ_SHRKO_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

$(OBJ_SHRKOV_DIR)/%.o: %.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

-include $(SHRK_OBJS:.o=.d) $(SHRKO_OBJS:.o=.d) $(SHRKOV_OBJS:.o=.d)

run: all
	$(SHRKOV_BIN) test.shrko

clean:
	rm -rf $(BUILD_DIR) $(LIB_OUT_DIR)/*.so
