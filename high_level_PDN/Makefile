
CC=g++
CFLAGS=-g
SRC=high_level_PDN.cpp
OBJ=high_level_PDN.o

all: high_level_PDN


high_level_PDN: $(OBJ)
	$(CC) $(CFLAGS) -o high_level_PDN $(OBJ)

high_level_PDN.o: high_level_PDN.cpp
	$(CC) $(CFLAGS) -c high_level_PDN.cpp

clean:
	rm -f high_level_PDN $(OBJ)

