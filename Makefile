CVER = c23
CC = gcc
DEBUGFLAGS = -ggdb -Wall -Wextra -pendantic -fstaticanalyser
PROGRAMNAME = bitthunes
GNUFLAGS = $(CC) -std=$(CVER) $(DEBUGFLAGS) -o $(PROGRAMNAME)

.PHONY: doc

doc: doxygen.conf
	doxygen doxygen.conf
