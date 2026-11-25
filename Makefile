# Název projektu: Implementace překladače imperativního jazyka IFJ26
# Soubor: Makefile
# Popis: Makefile soubor pro sestavení projektu
# Autor: Maulen Nurmukhan (xnurmum00)

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g
TARGET = ifj26
SRCS = main.c lexer.c parser.c semantic.c symtable.c code_generator.c

.PHONY: build clean

build:
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET)