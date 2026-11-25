# Project name: Implementation of a compiler for the imperative language IFJ26
# File: Makefile
# Description: Makefile for building the project
# Author: Maulen Nurmukhan (xnurmum00)

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -g
TARGET = ifj26
SRCS = main.c lexer.c parser.c semantic.c symtable.c code_generator.c

.PHONY: build clean

build:
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET)