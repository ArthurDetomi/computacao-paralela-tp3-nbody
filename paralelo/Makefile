# ------------------------------------------------------------------------------
# Variables
# ------------------------------------------------------------------------------

CC = mpicc

CFLAGS = -std=c17 -g -O2 -fopenmp
LDFLAGS = -fopenmp
LDLIBS = -lm -pthread

SRC_DIR = src
SRC = $(wildcard $(SRC_DIR)/*.c)

OBJ_DIR = obj
OBJ = $(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SRC))

EXE = n_corpos_paralelo
OUTPUT_DIR = output

# ------------------------------------------------------------------------------
# Rules
# ------------------------------------------------------------------------------

.PHONY: all clean release

all: $(EXE)

$(EXE): $(OBJ) | $(OUTPUT_DIR)
	$(CC) $(OBJ) -o $@ $(LDFLAGS) $(LDLIBS)

$(OBJ_DIR):
	mkdir -p $@

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUTPUT_DIR):
	mkdir -p $@

clean:
	rm -rf $(OBJ_DIR) $(EXE)

release: CFLAGS = -std=c17 -O3 -fopenmp
release: all
