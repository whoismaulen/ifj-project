/*
    Název projektu: Implementace překladače imperativního jazyka IFJ26
    Soubor: main.c
    Popis: Hlavní soubor programu
    Autor: Maulen Nurmukhan (xnurmum00)
*/

#include <stdio.h>
#include <stdlib.h>
#include "common.h"
#include "semantic.h"
 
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
        return 1; // lexical error
    }

    // Syntax analysis
    state = parser(&tokens, &ast);
    if (state != 0) {
        free_memory(&tokens);
        free_ast(&ast);
        return 2; // syntax analysis error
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