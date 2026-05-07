CVER = c17
CC = gcc
DEBUGFLAGS = -ggdb -Wall -Wextra -pedantic 
PROGRAMNAME = bitthunes
GNUFLAGS = -std=$(CVER) $(DEBUGFLAGS)

.POSIX:
.PHONY: doc 

ifneq ($(OS),Windows_NT)
    UNAME_S := $(shell uname -s)
    ifneq ($(UNAME_S),Darwin)
        DEBUGFLAGS += -fanalyzer
    endif
endif

bitthunes: doc src/main.o src/blockchain.o src/transaction.o src/user.o src/utils.o src/wallet.o src/Sha256/sha256.o src/Sha256/sha256_utils.o 
	$(CC) -o $@ src/main.o src/blockchain.o src/transaction.o src/user.o src/utils.o src/wallet.o src/Sha256/sha256.o src/Sha256/sha256_utils.o

clean:
	rm -f blockchain.json bitthunes all src/*.o src/Sha256/*.o

force:
	$(MAKE) DEBUGFLAGS=-ggdb

doc: src/blockchain.c src/main.c src/transaction.c src/user.c src/utils.c src/wallet.c doxygen.conf
	doxygen doxygen.conf
	echo "documentation built"

src/main.o: src/main.c src/user.h src/transaction.h src/utils.h
	$(CC) -o $@ $(GNUFLAGS) -c src/main.c

src/blockchain.o: src/blockchain.c src/blockchain.h src/transaction.h src/utils.h src/Sha256/sha256_utils.h
	$(CC) -o $@ $(GNUFLAGS) -c src/blockchain.c

src/transaction.o: src/transaction.c src/transaction.h src/blockchain.h src/utils.h src/wallet.h src/user.h src/Sha256/sha256.h src/Sha256/sha256_utils.h
	$(CC) -o $@ $(GNUFLAGS) -c src/transaction.c

src/user.o: src/user.c src/blockchain.h src/wallet.h
	$(CC) -o $@ $(GNUFLAGS) -c src/user.c

src/utils.o: src/utils.c src/Sha256/sha256.h src/Sha256/sha256_utils.h src/blockchain.h src/user.h src/transaction.h src/wallet.h
	$(CC) -o $@ $(GNUFLAGS) -c src/utils.c

src/wallet.o: src/wallet.c src/user.h src/transaction.h
	$(CC) -o $@ $(GNUFLAGS) -c src/wallet.c

src/Sha256/sha256.o: src/Sha256/sha256.c src/Sha256/sha256.h
	$(CC) -o $@ $(GNUFLAGS) -c src/Sha256/sha256.c

src/Sha256/sha256_utils.o: src/Sha256/sha256_utils.c src/Sha256/sha256.h
	$(CC) -o $@ $(GNUFLAGS) -c src/Sha256/sha256_utils.c
