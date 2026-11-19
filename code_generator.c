/*
    Název projektu: Implementace překladače imperativního jazyka IFJ26
    Soubor: code_generator.c
    Popis: Generátor kódu pro IFJ26
    Autor: Maulen Nurmukhan (xnurmum00)
*/

#include <stdio.h>
#include "common.h"
#include <string.h>

size_t label_count = 0;
void generate_sequence(StatementsSequence *seq);
DeclaredType curr_return_type = DECL_TYPE_NOT_SPECIFIED;
char *main_name = NULL;

// Function to print escaped characters in a string
void print_escaped(char *str) {
    if (str == NULL) return;
    for (size_t i = 0; str[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)str[i];
        if (ch == '\\' || ch == '#' || ch <= 32) {
            printf("\\%03d", ch);
        } 
        else {
            printf("%c", ch);
        }
    }
}

// Function to declare variables at the beginning of the program
void declare_vars(StatementsSequence *seq) {
    if (seq == NULL) return;
    Statement *stmt;
    for (size_t i = 0; i < seq->count; i++) {
        stmt = &seq->statements[i];
        if (stmt->type == STATEMENT_DECLARATION) {
            printf("DEFVAR LF@%s\n", stmt->structur.declaration.name);
        } 
        else if (stmt->type == STATEMENT_IF_ELSE) {
            declare_vars(&stmt->structur.if_else.if_body);
            declare_vars(&stmt->structur.if_else.else_body);
        } 
        else if (stmt->type == STATEMENT_WHILE) {
            declare_vars(&stmt->structur.while_loop.body);
        }
    }
}

// Generate expressions using the stack
void generate_expression(AstValue *value) {
    if (value == NULL) return;
    double parsed_val = 0.0;

    switch (value->type) {
        case VALUE_INT_LITERAL:
            printf("PUSHS int@%s\n", value->data);
            break;

        // convert to double and print in hexadecimal format
        case VALUE_DOUBLE_LITERAL: 
            sscanf(value->data, "%lf", &parsed_val);
            printf("PUSHS float@%a\n", parsed_val);
            break;

        case VALUE_UNIT_LITERAL:
            printf("PUSHS nil@nil\n");
            break;

        case VALUE_STRING_LITERAL:
            printf("PUSHS string@");
            print_escaped(value->data);
            printf("\n");
            break;

        case VALUE_IDENTIFIER:
            printf("PUSHS LF@%s\n", value->data);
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
        
        case VALUE_LOGIC:
            generate_expression(value->left);
            generate_expression(value->right);

            switch (value->operator) {
                case TOKEN_EQUALS:
                    printf("EQS\n");
                    break;
                case TOKEN_MORE_THAN:
                    printf("GTS\n");
                    break;
                case TOKEN_LESS_THAN:
                    printf("LTS\n");
                    break;
                case TOKEN_NOT_EQUALS:
                    printf("EQS\n");
                    printf("NOTS\n");
                    break;
                case TOKEN_MORE_OR_EQUALS:
                    printf("LTS\n");
                    printf("NOTS\n");
                    break;
                case TOKEN_LESS_OR_EQUALS:
                    printf("GTS\n");
                    printf("NOTS\n");
                    break;
                default:
                    break;
            }
            break;

        default:
            break;
    }
}

void generate_statement(Statement *stmt) {
    if (stmt == NULL) return;
    size_t id;
    FunctionCall *call;
    IfElseStatement *if_stmt;
    WhileStatement *while_stmt;
    FunctionDefinition *funct;
    ReturnStatement *retrn;

    switch (stmt->type) {
        case STATEMENT_DECLARATION:
            if (stmt->structur.declaration.value != NULL) {
                generate_expression(stmt->structur.declaration.value);
                printf("POPS LF@%s\n", stmt->structur.declaration.name);
            }
            break;

        case STATEMENT_ASSIGNMENT:
            generate_expression(stmt->structur.assign.value);
            printf("POPS LF@%s\n", stmt->structur.assign.name);
            break;

        case STATEMENT_FUNCTION_CALL:
            call = &stmt->structur.function_call;
            if (call->name != NULL && strcmp(call->name, "print") == 0) {
                for (size_t i = 0; i < call->arguments.count; i++) {
                    generate_expression(call->arguments.items[i]);
                    printf("POPS GF@%%print_tmp\n");
                    printf("WRITE GF@%%print_tmp\n");
                }
            }
            else if (call->name != NULL) {
                for (size_t i = 0; i < call->arguments.count; i++) {
                    generate_expression(call->arguments.items[i]);
                }
                printf("CALL $%s\n", call->name);
                printf("POPS GF@%%print_tmp\n");
            }
            break;
        
        case STATEMENT_IF_ELSE:
            if_stmt = &stmt->structur.if_else;
            id = label_count++;

            generate_expression(if_stmt->condition);
            printf("PUSHS bool@false\n");
            printf("JUMPIFEQS $if_else_%zu\n", id);

            generate_sequence(&if_stmt->if_body);
            printf("JUMP $if_end_%zu\n", id);

            printf("LABEL $if_else_%zu\n", id);
            generate_sequence(&if_stmt->else_body);

            printf("LABEL $if_end_%zu\n", id);
            break;
        
        case STATEMENT_WHILE:
            while_stmt = &stmt->structur.while_loop;
            id = label_count++;

            printf("LABEL $while_start_%zu\n", id);
            generate_expression(while_stmt->condition);
            printf("PUSHS bool@false\n");
            printf("JUMPIFEQS $while_end_%zu\n", id);

            generate_sequence(&while_stmt->body);
            printf("JUMP $while_start_%zu\n", id);

            printf("LABEL $while_end_%zu\n", id);
            break;
        
        case STATEMENT_FUNCTION_DEFINITION:
            funct = &stmt->structur.function_definition;
            if (funct->is_main == MAIN) {
                main_name = funct->name;
            }
            curr_return_type = funct->return_type;

            printf("LABEL $%s\n", funct->name);
            printf("CREATEFRAME\n");
            printf("PUSHFRAME\n");

            for (size_t i = 0; i < funct->parameters.count; i++) {
                printf("DEFVAR LF@%s\n", funct->parameters.items[i].name);
            }
            for (size_t i = funct->parameters.count; i > 0; i--) {
                printf("POPS LF@%s\n", funct->parameters.items[i - 1].name);
            }

            declare_vars(&funct->body);
            generate_sequence(&funct->body);

            printf("PUSHS nil@nil\n");
            printf("POPFRAME\n");
            printf("RETURN\n");
            curr_return_type = DECL_TYPE_NOT_SPECIFIED;
            break;
        
        case STATEMENT_RETURN:
            retrn = &stmt->structur.function_return;
            if (retrn->value != NULL) {
                generate_expression(retrn->value);
                if (curr_return_type == DECL_TYPE_UNIT) {
                    printf("POPS GF@%%print_tmp\n");
                    printf("PUSHS nil@nil\n");
                }
            } 
            else {
                printf("PUSHS nil@nil\n");
            }
            printf("POPFRAME\n");
            printf("RETURN\n");
            break;

        default:
            break;
    }
}

void generate_sequence(StatementsSequence *seq) {
    if (seq == NULL) return;

    for (size_t i = 0; i < seq->count; i++) {
        generate_statement(&seq->statements[i]);
    }
}

void generate_code(StatementsSequence *ast) {
    if (ast == NULL) return;
    main_name = NULL;
    printf(".IFJcode26\n");
    printf("DEFVAR GF@%%print_tmp\n");
    printf("JUMP $$main\n");

    generate_sequence(ast);

    if (main_name != NULL) {
        printf("LABEL $$main\n");
        printf("CALL $%s\n", main_name);
        printf("POPS GF@%%print_tmp\n");
        printf("EXIT int@0\n");
    }
}