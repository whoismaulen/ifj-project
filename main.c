/*
    Project name: Implementation of a compiler for the imperative language IFJ26
    File: main.c
    Description: Main program file
    Author: Maulen Nurmukhan (xnurmum00)
*/

#include "common.h"
#include "semantic.h"
#include <stdio.h>
#include <stdlib.h>

int main() {
  // Set up a dynamic buffer to read input from stdin
  size_t cap = 4096;
  size_t len = 0;
  char *input = malloc(cap);
  if (!input) {
    return 99;
  }
  // Read input from stdin until EOF
  int c;
  while ((c = getchar()) != EOF) {
    if (len >= cap - 1) {
      cap *= 2;
      char *temp = realloc(input, cap);
      if (!temp) {
        free(input);
        return 99; // internal error - memory allocation failed
      }
      input = temp;
    }
    input[len++] = c;
  }
  input[len] = '\0';

  // Initialize the token list and AST
  TokenList tokens = {0};
  StatementsSequence ast = {0};

  // Lexical analysis
  int state = lexer(&tokens, input);
  free(input);
  if (state != 0) {
    free_memory(&tokens);
    return state; // lexical error
  }

  // Syntax analysis
  state = parser(&tokens, &ast);
  if (state != 0) {
    free_memory(&tokens);
    free_ast(&ast);
    return state; // syntax analysis error
  }

  // Semantic analysis
  state = semantic_analyze(&ast);
  if (state != 0) {
    free_memory(&tokens);
    free_ast(&ast);
    return state; // semantic error with specific error code
  }

  // Code generation
  generate_code(&ast);

  free_memory(&tokens);
  free_ast(&ast);

  return 0;
}