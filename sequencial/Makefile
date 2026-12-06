# ------------------------------------------------------------------------------
# Platform specific tweaks
# ------------------------------------------------------------------------------

ifeq ($(OS),Windows_NT)
    MKDIR=powershell -file .\utils\mkdir.ps1 -dirs
    RMRF=powershell -file .\utils\rm.ps1 -dirs
else
    MKDIR=mkdir -p
    RMRF=rm -rf
endif

# ------------------------------------------------------------------------------
# Variables
# ------------------------------------------------------------------------------

CC=gcc

CFLAGS=-std=c17 -g -O2
LDFLAGS=
LDLIBS=-lm -pthread

INCLUDE_DIRS=-I. $(foreach path,$(wildcard ./lib/*), -I$(path)/include/)
LINK_DIRS=
LINKS=
DEFINE=

SRC_DIR=src
SRC=$(wildcard $(SRC_DIR)/*.c) $(wildcard $(SRC_DIR)/**/*.c)

OBJ_DIR=obj
OBJ=$(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC))
OBJ_SUB_DIRS=$(sort $(dir $(OBJ)))

EXE=n_corpos
OUTPUT_DIR=output

# ------------------------------------------------------------------------------
# Rules
# ------------------------------------------------------------------------------

.PHONY: all clean full-clean release

all: $(EXE)

$(OBJ_DIR):
	$(MKDIR) "$@"
	$(MKDIR) $(OBJ_SUB_DIRS)

$(EXE): $(OBJ) | $(OBJ_DIR) $(OUTPUT_DIR)
	$(CC) $(CFLAGS) $(OBJ) -o $@ $(LDFLAGS) $(INCLUDE_DIRS) $(LINK_DIRS) $(LINKS) $(DEFINE) $(LDLIBS)

$(OBJ): $(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@ $(INCLUDE_DIRS) $(LINK_DIRS) $(LINKS) $(DEFINE)

$(OUTPUT_DIR):
	$(MKDIR) "$@"

full-clean: clean

clean:
	$(RMRF) $(OBJ_DIR) $(EXE) $(OUTPUT_DIR)

release: CFLAGS=-std=c17 -O3
release: all
