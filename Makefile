CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE -g
LDFLAGS =

TARGETS = kierownik dostawca pracownik

all: $(TARGETS)

kierownik: kierownik.o common.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

dostawca: dostawca.o common.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

pracownik: pracownik.o common.o
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c common.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o $(TARGETS)

clean-all: clean
	rm -f magazyn_stan.txt symulacja.log

.PHONY: all clean clean-all
