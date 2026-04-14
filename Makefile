CC=gcc
CFLAGS=-Wall -pthread -O2
SRC_DIR=src
OBJ_DIR=obj
SOURCES=$(wildcard $(SRC_DIR)/*.c)
OBJECTS=$(patsubst $(SRC_DIR)/%.c, $(OBJ_DIR)/%.o, $(SOURCES))

all: clean create_dirs server

create_dirs:
	mkdir -p $(OBJ_DIR)

server: $(OBJECTS)
	$(CC) $(OBJECTS) -o server $(CFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR) server
