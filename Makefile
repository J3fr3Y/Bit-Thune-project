CVER = c23
CC = gcc
DEBUGFLAGS = -ggdb -Wall -Wextra -pendantic -fstaticanalyser
PROGRAMNAME = bitthunes
GNUFLAGS = $(CC) -std=$(CVER) $(DEBUGFLAGS) -o $(PROGRAMNAME)

objects = src/Sha256/sha256_utils.o src/user.o src/utils.o src/wallet.o src/main.o src/transaction.o  src/blockchain.o src/Sha256/sha256.o
bitthunes: $(objects)
	$(CC) $^ -o bitthunes

# Syntax - targets ...: target-pattern: prereq-patterns ...
# In the case of the first target, foo.o, the target-pattern matches foo.o and sets the "stem" to be "foo".
# It then replaces the '%' in prereq-patterns with that stem
$(objects): %.o: %.c
	$(CC) -c $^ -o $@

# Note: all.c does not use this rule because Make prioritizes more specific matches when there is more than one match.

clean:
	rm -f blockchain.json bitthunes all src/*.o src/Sha256/*.o $(PROGRAMNAME)
