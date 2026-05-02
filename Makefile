CVER = c17
CC = gcc
DEBUGFLAGS = -ggdb -Wall -Wextra -pedantic -fanalyzer
PROGRAMNAME = bitthunes
GNUFLAGS = -std=$(CVER) $(DEBUGFLAGS)
SOURCEDIR = src/
SOURCEFILENAMES = main

.PHONY: doc

objects = src/Sha256/sha256_utils.o src/user.o src/utils.o src/wallet.o src/main.o src/transaction.o  src/blockchain.o src/Sha256/sha256.o
bitthunes: $(objects)
	$(CC) $(GNUFLAGS) $^ -o bitthunes

# Syntax - targets ...: target-pattern: prereq-patterns ...
# In the case of the first target, foo.o, the target-pattern matches foo.o and sets the "stem" to be "foo".
# It then replaces the '%' in prereq-patterns with that stem
$(objects): %.o: %.c
	$(CC) $(GNUFLAGS) -c $^ -o $@

# Note: all.c does not use this rule because Make prioritizes more specific matches when there is more than one match.

clean:
	rm -f blockchain.json bitthunes all src/*.o src/Sha256/*.o $(PROGRAMNAME)

doc:
	doxygen doxygen.conf
	echo "documentation built"
