CC      ?= cc
CFLAGS  ?= -std=c11 -Wall -Wextra -O2 -Isrc
LDFLAGS ?= -lm -lpthread

BUILD    = build
CORE_SRC = src/shmorth.c src/shmain.c
MOD_SRC  = $(wildcard src/modules/*.c)
SRC      = $(CORE_SRC) $(MOD_SRC)
OBJ      = $(patsubst src/%.c,$(BUILD)/%.o,$(SRC))
BIN      = $(BUILD)/shmorth
SHMUCC   = $(BUILD)/shmucc

.PHONY: all clean test docs

all: $(BIN) $(SHMUCC)

$(SHMUCC): src/shmucc.c $(BUILD)/shmorth.o
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BIN): $(OBJ)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

$(BUILD)/%.o: src/%.c src/shmorth.h
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -rf $(BUILD)

docs: $(BIN)
	./$(BIN) scripts/gendocs.sth

test: $(BIN)
	./$(BIN) tests/suite.sth
