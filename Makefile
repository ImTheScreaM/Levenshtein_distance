# Сборка библиотеки edit_distance, приложения и тестов
CC      ?= gcc
AR      ?= ar
CFLAGS  ?= -std=c11 -Wall -Wextra -O2
CPPFLAGS = -Iinclude -Isrc -MMD -MP

BUILD = build
SRC   = src/ed_common.c src/ed_dp.c src/ed_bitpar.c
OBJ   = $(SRC:src/%.c=$(BUILD)/%.o)
LIB   = $(BUILD)/libedit.a

# Параметры сборки зависят от операционной системы
ifeq ($(OS),Windows_NT)
  EXE     = .exe
  SHARED  = $(BUILD)/edit_distance.dll
  SHFLAGS = -shared -DED_BUILD_DLL -static-libgcc
else ifeq ($(shell uname -s),Darwin)
  EXE     =
  SHARED  = $(BUILD)/libedit_distance.dylib
  SHFLAGS = -dynamiclib -fPIC
else
  EXE     =
  SHARED  = $(BUILD)/libedit_distance.so
  SHFLAGS = -shared -fPIC
endif

APP   = $(BUILD)/ed$(EXE)
TEST  = $(BUILD)/test_random$(EXE)
CASES = $(BUILD)/test_cases$(EXE)
BENCH = $(BUILD)/bench$(EXE)

.PHONY: all shared test cases bench sanitize clean

all: $(LIB) $(APP) $(SHARED)

shared: $(SHARED)

$(LIB): $(OBJ)
	$(AR) rcs $@ $^

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

$(SHARED): $(SRC) | $(BUILD)
	$(CC) $(CFLAGS) -Iinclude -Isrc $(SHFLAGS) $(SRC) -o $@

$(APP): app/main.c $(LIB)
	$(CC) $(CFLAGS) $(CPPFLAGS) $< $(LIB) -o $@

$(TEST): tests/test_random.c $(LIB)
	$(CC) $(CFLAGS) $(CPPFLAGS) $< $(LIB) -o $@

$(CASES): tests/test_cases.c $(LIB)
	$(CC) $(CFLAGS) $(CPPFLAGS) $< $(LIB) -o $@

$(BENCH): tests/bench.c $(LIB)
	$(CC) $(CFLAGS) $(CPPFLAGS) $< $(LIB) -o $@

test: $(TEST) $(CASES)
	./$(CASES)
	./$(TEST)

cases: $(CASES)
	./$(CASES)

bench: $(BENCH)
	./$(BENCH)

# Проверка на утечки памяти и неопределённое поведение
sanitize: | $(BUILD)
	$(CC) -std=c11 -g -O1 -fsanitize=address,undefined -Iinclude -Isrc \
	    tests/test_random.c $(SRC) -o $(BUILD)/test_random_san
	$(CC) -std=c11 -g -O1 -fsanitize=address,undefined -Iinclude -Isrc \
	    tests/test_cases.c $(SRC) -o $(BUILD)/test_cases_san
	./$(BUILD)/test_cases_san
	./$(BUILD)/test_random_san

$(BUILD):
	mkdir -p $(BUILD)

clean:
	rm -rf $(BUILD)

-include $(OBJ:.o=.d)
