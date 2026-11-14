
CC=g++
CFLAGS=-g
SRC=PDN_metal_1.cpp
OBJ=PDN_metal_1.o

all: PDN_metal_1


PDN_metal_1: $(OBJ)
	$(CC) $(CFLAGS) -o PDN_metal_1 $(OBJ)

PDN_metal_1.o: PDN_metal_1.cpp
	$(CC) $(CFLAGS) -c PDN_metal_1.cpp

clean:
	rm -f PDN_metal_1 $(OBJ)

