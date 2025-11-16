# Updated Makefile for C Project with Recursive Structure and Full Features

# --- Project Configuration ---
PROJECT_NAME = bpe

# --- Build Tools ---
CC = gcc
AR = ar

# --- Flags ---
BASE_CFLAGS = -Wall -Wextra -Werror

ifeq ($(OPTION), prod)
	CFLAGS = $(BASE_CFLAGS) -O2
endif
ifeq ($(OPTION), dev)
	CFLAGS = $(BASE_CFLAGS) -g
endif
ifeq ($(OPTION), test)
	CFLAGS = $(BASE_CFLAGS) -g -Wno-builtin-declaration-mismatch -Wno-implicit-function-declaration
endif
ifndef CFLAGS
	CFLAGS = $(BASE_CFLAGS) -g
endif

# --- Directories ---
SRC_DIR = src
BIN_DIR = bin
OBJ_DIR = $(BIN_DIR)/obj
LIB_DIR = $(BIN_DIR)/lib
TEST_DIR = tests

# --- Installation ---
PREFIX = /usr/local
INSTALL_LIB_DIR = $(PREFIX)/lib
INSTALL_INCLUDE_DIR = $(PREFIX)/include/$(PROJECT_NAME)

# --- Source Discovery ---
SRC_FILES := $(shell find $(SRC_DIR) -type f -name "*.c")
OBJS := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRC_FILES))

TEST_SRC_FILES = $(wildcard $(TEST_DIR)/*.c)
TEST_OBJS = $(patsubst $(TEST_DIR)/%.c,$(OBJ_DIR)/test_%.o,$(TEST_SRC_FILES))

# --- External and Static Libraries ---
USER_SHARED_LIBS_NAMES = logger sfix strat memd json
EXTRA_LIB_NAMES = crypto ssl sqlite3 microhttpd curl pq
TEST_LIB_NAMES = criterion

LINK_USER_SHARED_LIBS := $(patsubst %, -l%, $(USER_SHARED_LIBS_NAMES))
LINK_EXTRA_LIBS := $(patsubst %, -l%, $(EXTRA_LIB_NAMES))
LINK_TEST_LIBS := $(patsubst %, -l%, $(TEST_LIB_NAMES))

STATIC_LIB_BIN_PATHS := $(shell find lib -type d -name "bin")
STATIC_LIB_INCLUDE_PATHS := $(shell find lib -type d -name "include")

LDFLAGS = -L$(LIB_DIR) $(patsubst %, -L%, $(STATIC_LIB_BIN_PATHS)) -L/usr/local/lib
LDLIBS = -l$(PROJECT_NAME) $(LINK_USER_SHARED_LIBS) $(LINK_EXTRA_LIBS)

SRC_INCLUDE_PATHS := $(shell find $(SRC_DIR) -type d -name "include")
INC_FLAGS = $(patsubst %, -I%, $(SRC_INCLUDE_PATHS)) $(patsubst %, -I%, $(STATIC_LIB_INCLUDE_PATHS)) -I/usr/local/include

# --- Executables ---
MAIN_APP_NAME = main
MAIN_APP_PATH = $(BIN_DIR)/$(MAIN_APP_NAME)
TEST_APP_NAME = test_runner
TEST_APP_PATH = $(BIN_DIR)/$(TEST_APP_NAME)

# --- Phony Targets ---
.PHONY: all static shared test main run_test clean clean_all dirs install uninstall bear

# --- Targets ---
all: static

dirs:
	@mkdir -p $(BIN_DIR) $(OBJ_DIR) $(LIB_DIR)

bear: clean_all dirs
	@echo "Generating compile_commands.json..."
	bear -- $(MAKE) all test
	@echo "Done."

static: $(LIB_DIR)/lib$(PROJECT_NAME).a
$(LIB_DIR)/lib$(PROJECT_NAME).a: $(OBJS) | dirs
	$(AR) rcs $@ $^

shared: $(LIB_DIR)/lib$(PROJECT_NAME).so
$(LIB_DIR)/lib$(PROJECT_NAME).so: $(OBJS) | dirs
	$(CC) -shared $(CFLAGS) -o $@ $^ $(LDFLAGS) $(LDLIBS) \
		-Wl,-install_name,/usr/local/lib/lib$(PROJECT_NAME).so

main: $(MAIN_APP_PATH)
$(MAIN_APP_PATH): $(OBJ_DIR)/main.o $(LIB_DIR)/lib$(PROJECT_NAME).a | dirs
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS) $(LDLIBS) -Wl,-rpath,$(INSTALL_LIB_DIR)

test: $(TEST_APP_PATH)
$(TEST_APP_PATH): $(TEST_OBJS) $(LIB_DIR)/lib$(PROJECT_NAME).a | dirs
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS) $(LDLIBS) $(LINK_TEST_LIBS) -Wl,-rpath,$(INSTALL_LIB_DIR)

# --- Rules ---
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | dirs
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INC_FLAGS) -c $< -o $@

$(OBJ_DIR)/main.o: main.c | dirs
	$(CC) $(CFLAGS) $(INC_FLAGS) -c $< -o $@

$(OBJ_DIR)/test_%.o: $(TEST_DIR)/%.c | dirs
	$(CC) $(CFLAGS) $(INC_FLAGS) -c $< -o $@

# --- Installation ---
install: static shared
	@mkdir -p $(INSTALL_LIB_DIR) $(INSTALL_INCLUDE_DIR)
	@cp $(LIB_DIR)/lib$(PROJECT_NAME).a $(INSTALL_LIB_DIR)/
	@cp $(LIB_DIR)/lib$(PROJECT_NAME).so $(INSTALL_LIB_DIR)/
	@rsync -av --include='*/' --include='*.h' --exclude='*' src/ $(INSTALL_INCLUDE_DIR)/
	@echo "Installed to $(PREFIX)"

uninstall:
	rm -f $(INSTALL_LIB_DIR)/lib$(PROJECT_NAME).a
	rm -f $(INSTALL_LIB_DIR)/lib$(PROJECT_NAME).so
	rm -rf $(INSTALL_INCLUDE_DIR)
	@echo "Uninstalled from $(PREFIX)"

# --- Run Targets ---
run: main
	@$(MAIN_APP_PATH)

run_test: test
	@$(TEST_APP_PATH)

# --- Clean ---
clean:
	rm -rf $(OBJ_DIR)

clean_all:
	rm -rf $(BIN_DIR)
	rm -f $(INSTALL_LIB_DIR)/lib$(PROJECT_NAME).a
	rm -f $(INSTALL_LIB_DIR)/lib$(PROJECT_NAME).so
	rm -rf $(INSTALL_INCLUDE_DIR)


