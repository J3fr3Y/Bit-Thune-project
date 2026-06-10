CVER = c17
UNAME_S := $(shell uname -s)
CC = gcc
DEBUGFLAGS = -ggdb -Wall -Wextra -pedantic -lcrypto
# Adjustments when using macos
ifeq ($(UNAME_S), Darwin)
##############
# BESOIN DE CHANGER ICI INCLUDE ET LIB SUR VOTRE MACHINE SOUS MACOS
# brew --prefix openssl@3 (ou peu importe l'openssl sans doute)
# adapter les liens en dessous
# -I finit par /include
# -L finit par /lib
##############
	INCLUDE = /opt/homebrew/opt/openssl@3/include
	LIB = /opt/homebrew/opt/openssl@3/lib
    CC = clang -I $(INCLUDE) -L $(LIB)
    DEBUGFLAGS = -g -Wall -Wextra -pedantic -lcrypto #-fsanitize=address
endif

PROGRAMNAME = bitthunes
GNUFLAGS = -std=$(CVER) $(DEBUGFLAGS)

.POSIX:
.PHONY: doc

bitthunes: doc src/main.o src/blockchain.o src/transaction.o src/user.o src/utils.o src/wallet.o src/Sha256/sha256.o src/Sha256/sha256_utils.o src/base58.o src/script.o
	$(CC) $(GNUFLAGS) -o $@ src/main.o src/blockchain.o src/transaction.o src/user.o src/utils.o src/wallet.o src/Sha256/sha256.o src/Sha256/sha256_utils.o src/base58.o src/script.o

clean:
	rm -rf blockchain.json bitthunes all src/*.o src/Sha256/*.o *.dSYM

force:
	$(MAKE) DEBUGFLAGS=-ggdb

doc: src/blockchain.c src/main.c src/transaction.c src/user.c src/utils.c src/wallet.c doxygen.conf
	doxygen doxygen.conf
	echo "documentation built"

src/main.o: src/main.c src/user.h src/transaction.h src/utils.h src/script.h
	$(CC) -o $@ $(GNUFLAGS) -c src/main.c

src/blockchain.o: src/blockchain.c src/blockchain.h src/transaction.h src/utils.h src/Sha256/sha256_utils.h
	$(CC) -o $@ $(GNUFLAGS) -c src/blockchain.c

src/transaction.o: src/transaction.c src/transaction.h src/blockchain.h src/utils.h src/wallet.h src/user.h src/Sha256/sha256.h src/Sha256/sha256_utils.h src/script.h
	$(CC) -o $@ $(GNUFLAGS) -c src/transaction.c

src/user.o: src/user.c src/blockchain.h src/wallet.h
	$(CC) -o $@ $(GNUFLAGS) -c src/user.c

src/utils.o: src/utils.c src/Sha256/sha256.h src/Sha256/sha256_utils.h src/blockchain.h src/user.h src/transaction.h src/wallet.h
	$(CC) -o $@ $(GNUFLAGS) -c src/utils.c

src/wallet.o: src/wallet.c src/user.h src/transaction.h
	$(CC) -o $@ $(GNUFLAGS) -c src/wallet.c

src/base58.o: src/base58.c src/base58.h
	$(CC) -o $@ $(GNUFLAGS) -c src/base58.c

src/Sha256/sha256.o: src/Sha256/sha256.c src/Sha256/sha256.h
	$(CC) -o $@ $(GNUFLAGS) -c src/Sha256/sha256.c

src/Sha256/sha256_utils.o: src/Sha256/sha256_utils.c src/Sha256/sha256.h
	$(CC) -o $@ $(GNUFLAGS) -c src/Sha256/sha256_utils.c

src/script.o: src/transaction.h src/Sha256/sha256_utils.h src/script.c
	$(CC) -o $@ $(GNUFLAGS) -c src/script.c
