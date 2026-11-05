/*
    Název projektu: Implementace překladače imperativního jazyka IFJ26
    Soubor: code_generator.c
    Popis: Generátor kódu pro IFJ26
    Autor: Maulen Nurmukhan (xnurmum00)
*/

#include <stdio.h>
#include "common.h"

// generate expressions using the stack
void generate_expression(AstValue *value) {
    if (value == NULL) return;

    switch (value->type) {
        case VALUE_INT_LITERAL:
            printf("PUSHS int@%s\n", value->data);
            break;

        // convert to double and print in hexadecimal format
        case VALUE_DOUBLE_LITERAL: {
            double parsed_val = 0.0;
            sscanf(value->data, "%lf", &parsed_val);
            printf("PUSHS float@%a\n", parsed_val);
            break;
        }

        case VALUE_IDENTIFIER:
            printf("PUSHS GF@%s\n", value->data);
            break;

        case VALUE_MATH:
            generate_expression(value->left);
            generate_expression(value->right);

            switch (value->operator) {
                case TOKEN_PLUS:
                    printf("ADDS\n");
                    break;
                case TOKEN_MINUS:
                    printf("SUBS\n");
                    break;
                case TOKEN_MULTIPLY:
                    printf("MULS\n");
                    break;
                case TOKEN_DIVIDE:
                    printf("DIVS\n");
                    break;
                default: 
                    break;
            }
            break;
    }
}

void generate_statement(Statement *stmt) {
    if (stmt == NULL) return;

    switch (stmt->type) {
        case STATEMENT_VAR_DECLARATION:
            printf("DEFVAR GF@%s\n", stmt->structur.variable_declaration.name);

            if (stmt->structur.variable_declaration.value != NULL) {
                generate_expression(stmt->structur.variable_declaration.value);
                printf("POPS GF@%s\n", stmt->structur.variable_declaration.name);
            }
            break;

        case STATEMENT_ASSIGNMENT:
            generate_expression(stmt->structur.assign.value);
            printf("POPS GF@%s\n", stmt->structur.assign.name);
            break;

        case STATEMENT_PRINT:
            generate_expression(stmt->structur.print.value);
            printf("POPS GF@%%print_tmp\n");
            printf("WRITE GF@%%print_tmp\n");
            break;
    }
}

void generate_code(OutputAST *ast) {
    if (ast == NULL) return;

    printf(".IFJcode26\n");
    printf("DEFVAR GF@%%print_tmp\n");

    for (size_t i = 0; i < ast->count; i++) {
        generate_statement(&ast->statements[i]);
    }
}