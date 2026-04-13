CVER = c23
CC = gcc
DEBUGFLAGS = -ggdb -fanalyser -pedantic -Wall -Wextra
GFLAGS = $(CC) -std=$(CVER) $(DEBUGFLAGS)

printvars:

