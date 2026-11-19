/*
    Název projektu: Implementace překladače imperativního jazyka IFJ26
    Soubor: code_generator.c
    Popis: Generátor kódu pro IFJ26
    Autor: Maulen Nurmukhan (xnurmum00)
*/

#include <stdio.h>
#include "common.h"
#include <string.h>
#include <stdlib.h>
#include "symtable.h"

size_t label_count = 0;
size_t var_id = 0;
char *main_name = NULL;
SymTable *current_scope = NULL;
SymTable *global_functs = NULL;
DeclaredType curr_return_type = DECL_TYPE_NOT_SPECIFIED;

void generate_sequence(StatementsSequence *seq);
DataType generate_expression(AstValue *value);

DataType decl_to_data_type(DeclaredType dt) {
    switch (dt) {
        case DECL_TYPE_INT:    return TYPE_INT;
        case DECL_TYPE_DOUBLE: return TYPE_DOUBLE;
        case DECL_TYPE_STRING: return TYPE_STRING;
        case DECL_TYPE_UNIT:   return TYPE_UNIT;
        default:               return TYPE_UNKNOWN;
    }
}

// Function to print escaped characters in a string
void print_escaped(char *str) {
    if (str == NULL) return;
    for (size_t i = 0; str[i] != '\0'; i++) {
        unsigned char ch = (unsigned char)str[i];
        if (ch == '\\' && str[i + 1] != '\0') {
            char nxt = str[i + 1];
            if (nxt == 'n')  {printf("\\010"); i++; continue;}
            if (nxt == 'r')  {printf("\\013"); i++; continue;}
            if (nxt == 't')  {printf("\\009"); i++; continue;}
            if (nxt == '"')  {printf("\\034"); i++; continue;}
            if (nxt == '\\') {printf("\\092"); i++; continue;}
        }
        if (ch == '\\' || ch == '#' || ch <= 32) {
            printf("\\%03d", ch);
        } 
        else {
            printf("%c", ch);
        }
    }
}

// Function to register all functions for recursion and calls before declaration
void register_functions(StatementsSequence *ast) {
    if (ast == NULL) return;
    for (size_t i = 0; i < ast->count; i++) {
        Statement *stmt = &ast->statements[i];
        if (stmt->type == STATEMENT_FUNCTION_DEFINITION) {
            FunctionDefinition *fn = &stmt->structur.function_definition;
            DataType ret = decl_to_data_type(fn->return_type);
            DataType *ptypes = NULL;

            if (fn->parameters.count > 0) {
                ptypes = malloc(fn->parameters.count * sizeof(DataType));
                if (ptypes != NULL) {
                    for (size_t p = 0; p < fn->parameters.count; p++) {
                        ptypes[p] = decl_to_data_type(fn->parameters.items[p].type);
                    }
                }
            }

            SymbolData *fdata = symbol_data_create_func(fn->name, ret, fn->parameters.count, ptypes);
            free(ptypes);
            if (fdata != NULL && !symtable_insert(global_functs, fn->name, fdata)) {
                symbol_data_free(fdata);
            }
        }
    }
}

// Function to declare variables at the beginning of the program
void declare_vars(StatementsSequence *seq) {
    if (seq == NULL) return;
    for (size_t i = 0; i < seq->count; i++) {
        Statement *stmt = &seq->statements[i];
        if (stmt->type == STATEMENT_DECLARATION) {
            char *orig = stmt->structur.declaration.name;
            size_t len = strlen(orig) + 32;
            char *uniq = malloc(len);
            if (uniq != NULL) {
                snprintf(uniq, len, "%s$%zu", orig, var_id++);
                printf("DEFVAR LF@%s\n", uniq);
                free(orig);
                stmt->structur.declaration.name = uniq;
            }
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

// Generate function call and handle built-in functions
DataType generate_function_call(FunctionCall *call) {
    if (call == NULL || call->name == NULL) return TYPE_UNKNOWN;

    // print(value: Any): Unit
    if (strcmp(call->name, "print") == 0) {
        if (call->arguments.count >= 1) {
            DataType t = generate_expression(call->arguments.items[0]);
            printf("POPS GF@%%tmp1\n");
            if (t == TYPE_UNIT) {
                printf("WRITE string@()\n");
            } 
            else if (t == TYPE_UNKNOWN) {
                size_t id = label_count++;
                printf("TYPE GF@%%tmp2 GF@%%tmp1\n");
                printf("JUMPIFNEQ $pr_val_%zu GF@%%tmp2 string@nil\n", id);
                printf("WRITE string@()\n");
                printf("JUMP $pr_end_%zu\n", id);
                printf("LABEL $pr_val_%zu\n", id);
                printf("WRITE GF@%%tmp1\n");
                printf("LABEL $pr_end_%zu\n", id);
            } 
            else {
                printf("WRITE GF@%%tmp1\n");
            }
        }
        printf("PUSHS nil@nil\n");
        return TYPE_UNIT;
    }

    // readLine(): String
    if (strcmp(call->name, "readLine") == 0) {
        size_t id = label_count++;
        printf("READ GF@%%tmp1 string\n");
        printf("TYPE GF@%%tmp2 GF@%%tmp1\n");
        printf("JUMPIFNEQ $rl_ok_%zu GF@%%tmp2 string@nil\n", id);
        printf("MOVE GF@%%tmp1 string@\n");
        printf("LABEL $rl_ok_%zu\n", id);
        printf("PUSHS GF@%%tmp1\n");
        return TYPE_STRING;
    }

    // readInt(): Int (returns 0 on error or EOF)
    if (strcmp(call->name, "readInt") == 0) {
        size_t id = label_count++;
        printf("READ GF@%%tmp1 int\n");
        printf("TYPE GF@%%tmp2 GF@%%tmp1\n");
        printf("JUMPIFNEQ $ri_ok_%zu GF@%%tmp2 string@nil\n", id);
        printf("MOVE GF@%%tmp1 int@0\n");
        printf("LABEL $ri_ok_%zu\n", id);
        printf("PUSHS GF@%%tmp1\n");
        return TYPE_INT;
    }

    // readDouble(): Double (returns 0.0 on error or EOF)
    if (strcmp(call->name, "readDouble") == 0) {
        size_t id = label_count++;
        printf("READ GF@%%tmp1 float\n");
        printf("TYPE GF@%%tmp2 GF@%%tmp1\n");
        printf("JUMPIFNEQ $rd_ok_%zu GF@%%tmp2 string@nil\n", id);
        printf("MOVE GF@%%tmp1 float@0x0p+0\n");
        printf("LABEL $rd_ok_%zu\n", id);
        printf("PUSHS GF@%%tmp1\n");
        return TYPE_DOUBLE;
    }

    // toStr(value: Any): String
    if (strcmp(call->name, "toStr") == 0 && call->arguments.count >= 1) {
        size_t id = label_count++;
        generate_expression(call->arguments.items[0]);
        printf("POPS GF@%%tmp1\n");
        printf("TYPE GF@%%tmp2 GF@%%tmp1\n");
        printf("JUMPIFEQ $ts_int_%zu GF@%%tmp2 string@int\n", id);
        printf("JUMPIFEQ $ts_flt_%zu GF@%%tmp2 string@float\n", id);
        printf("JUMPIFEQ $ts_nil_%zu GF@%%tmp2 string@nil\n", id);
        printf("JUMP $ts_end_%zu\n", id);
        printf("LABEL $ts_int_%zu\nINT2STR GF@%%tmp1 GF@%%tmp1\nJUMP $ts_end_%zu\n", id, id);
        printf("LABEL $ts_flt_%zu\nFLOAT2STR GF@%%tmp1 GF@%%tmp1\nJUMP $ts_end_%zu\n", id, id);
        printf("LABEL $ts_nil_%zu\nMOVE GF@%%tmp1 string@()\n", id);
        printf("LABEL $ts_end_%zu\nPUSHS GF@%%tmp1\n", id);
        return TYPE_STRING;
    }

    // toInt(value: Double): Int
    if (strcmp(call->name, "toInt") == 0 && call->arguments.count >= 1) {
        generate_expression(call->arguments.items[0]);
        printf("FLOAT2INTS\n");
        return TYPE_INT;
    }

    // strLength(value: String): Int
    if (strcmp(call->name, "strLength") == 0 && call->arguments.count >= 1) {
        generate_expression(call->arguments.items[0]);
        printf("POPS GF@%%tmp1\nSTRLEN GF@%%tmp1 GF@%%tmp1\nPUSHS GF@%%tmp1\n");
        return TYPE_INT;
    }

    // chr(code: Int): String
    if (strcmp(call->name, "chr") == 0 && call->arguments.count >= 1) {
        generate_expression(call->arguments.items[0]);
        printf("INT2CHARS\n");
        return TYPE_STRING;
    }

    // ord(value: String, index: Int): Int (returns -1 if index out of bounds)
    if (strcmp(call->name, "ord") == 0 && call->arguments.count >= 2) {
        size_t id = label_count++;
        generate_expression(call->arguments.items[0]);
        generate_expression(call->arguments.items[1]);
        printf("POPS GF@%%tmp2\nPOPS GF@%%tmp1\n");
        printf("LT GF@%%tmp3 GF@%%tmp2 int@0\n");
        printf("JUMPIFEQ $ord_err_%zu GF@%%tmp3 bool@true\n", id);
        printf("STRLEN GF@%%tmp3 GF@%%tmp1\n");
        printf("LT GF@%%tmp3 GF@%%tmp2 GF@%%tmp3\n");
        printf("JUMPIFEQ $ord_ok_%zu GF@%%tmp3 bool@true\n", id);
        printf("LABEL $ord_err_%zu\nPUSHS int@-1\nJUMP $ord_end_%zu\n", id, id);
        printf("LABEL $ord_ok_%zu\nSTRI2INT GF@%%tmp1 GF@%%tmp1 GF@%%tmp2\nPUSHS GF@%%tmp1\n", id);
        printf("LABEL $ord_end_%zu\n", id);
        return TYPE_INT;
    }

    // substr(value: String, start: Int, end: Int): String (40)
    if (strcmp(call->name, "substr") == 0 && call->arguments.count >= 3) {
        size_t id = label_count++;
        generate_expression(call->arguments.items[0]);
        generate_expression(call->arguments.items[1]);
        generate_expression(call->arguments.items[2]);
        printf("POPS GF@%%tmp3\nPOPS GF@%%tmp2\nPOPS GF@%%tmp1\n");
        printf("LT GF@%%tmp4 GF@%%tmp2 int@0\nJUMPIFEQ $sub_err_%zu GF@%%tmp4 bool@true\n", id);
        printf("LT GF@%%tmp4 GF@%%tmp3 int@0\nJUMPIFEQ $sub_err_%zu GF@%%tmp4 bool@true\n", id);
        printf("GT GF@%%tmp4 GF@%%tmp2 GF@%%tmp3\nJUMPIFEQ $sub_err_%zu GF@%%tmp4 bool@true\n", id);
        printf("STRLEN GF@%%tmp4 GF@%%tmp1\n");
        printf("GT GF@%%tmp4 GF@%%tmp3 GF@%%tmp4\nJUMPIFEQ $sub_err_%zu GF@%%tmp4 bool@true\n", id);
        printf("MOVE GF@%%tmp4 string@\nPUSHS GF@%%tmp1\n");
        printf("LABEL $sub_loop_%zu\n", id);
        printf("LT GF@%%tmp1 GF@%%tmp2 GF@%%tmp3\n");
        printf("JUMPIFNEQ $sub_done_%zu GF@%%tmp1 bool@true\n", id);
        printf("POPS GF@%%tmp1\nPUSHS GF@%%tmp1\n");
        printf("GETCHAR GF@%%tmp1 GF@%%tmp1 GF@%%tmp2\n");
        printf("CONCAT GF@%%tmp4 GF@%%tmp4 GF@%%tmp1\n");
        printf("ADD GF@%%tmp2 GF@%%tmp2 int@1\n");
        printf("JUMP $sub_loop_%zu\n", id);
        printf("LABEL $sub_done_%zu\nPOPS GF@%%tmp1\nPUSHS GF@%%tmp4\nJUMP $sub_end_%zu\n", id, id);
        printf("LABEL $sub_err_%zu\nEXIT int@40\n", id);
        printf("LABEL $sub_end_%zu\n", id);
        return TYPE_STRING;
    }

    // user defined functions
    SymbolData *func_sym = symtable_lookup_recursive(global_functs, call->name);
    for (size_t i = 0; i < call->arguments.count; i++) {
        DataType arg_type = generate_expression(call->arguments.items[i]);
        if (func_sym != NULL && i < func_sym->param_count &&
            func_sym->param_types[i] == TYPE_DOUBLE && arg_type == TYPE_INT) {
            printf("INT2FLOATS\n");
        }
    }
    printf("CALL $%s\n", call->name);
    return func_sym ? func_sym->return_type : TYPE_UNKNOWN;
}

// Generate expressions using the stack
DataType generate_expression(AstValue *value) {
    if (value == NULL) return TYPE_UNKNOWN;
    double parsed_val = 0.0;

    switch (value->type) {
        case VALUE_INT_LITERAL:
            printf("PUSHS int@%s\n", value->data);
            return TYPE_INT;

        case VALUE_DOUBLE_LITERAL:
            sscanf(value->data, "%lf", &parsed_val);
            printf("PUSHS float@%a\n", parsed_val);
            return TYPE_DOUBLE;

        case VALUE_UNIT_LITERAL:
            printf("PUSHS nil@nil\n");
            return TYPE_UNIT;

        case VALUE_STRING_LITERAL:
            printf("PUSHS string@");
            print_escaped(value->data);
            printf("\n");
            return TYPE_STRING;

        case VALUE_IDENTIFIER: {
            SymbolData *sym = symtable_lookup_recursive(current_scope, value->data);
            printf("PUSHS LF@%s\n", sym ? sym->name : value->data);
            return sym ? sym->type : TYPE_UNKNOWN;
        }

        case VALUE_FUNCTION_CALL:
            return generate_function_call(value->function_call);

        case VALUE_MATH: {
            if (value->left == NULL && value->operator == TOKEN_MINUS) {
                DataType rt = generate_expression(value->right);
                printf("POPS GF@%%tmp1\n");
                printf(rt == TYPE_DOUBLE ? "PUSHS float@0x0p+0\n" : "PUSHS int@0\n");
                printf("PUSHS GF@%%tmp1\nSUBS\n");
                return rt;
            }

            DataType lt = generate_expression(value->left);
            DataType rt = generate_expression(value->right);

            if (value->operator == TOKEN_PLUS && lt == TYPE_STRING && rt == TYPE_STRING) {
                printf("POPS GF@%%tmp2\nPOPS GF@%%tmp1\n");
                printf("CONCAT GF@%%tmp1 GF@%%tmp1 GF@%%tmp2\n");
                printf("PUSHS GF@%%tmp1\n");
                return TYPE_STRING;
            }

            DataType res = (lt == TYPE_DOUBLE || rt == TYPE_DOUBLE) ? TYPE_DOUBLE : TYPE_INT;
            if (lt == TYPE_INT && rt == TYPE_DOUBLE) {
                printf("POPS GF@%%tmp1\nINT2FLOATS\nPUSHS GF@%%tmp1\n");
            } else if (lt == TYPE_DOUBLE && rt == TYPE_INT) {
                printf("INT2FLOATS\n");
            }

            switch (value->operator) {
                case TOKEN_PLUS:     printf("ADDS\n"); break;
                case TOKEN_MINUS:    printf("SUBS\n"); break;
                case TOKEN_MULTIPLY: printf("MULS\n"); break;
                case TOKEN_DIVIDE:   printf(res == TYPE_INT ? "IDIVS\n" : "DIVS\n"); break;
                default: break;
            }
            return res;
        }
        
        case VALUE_LOGIC: {
            DataType lt = generate_expression(value->left);
            DataType rt = generate_expression(value->right);

            if (lt == TYPE_INT && rt == TYPE_DOUBLE) {
                printf("POPS GF@%%tmp1\nINT2FLOATS\nPUSHS GF@%%tmp1\n");
            } 
            else if (lt == TYPE_DOUBLE && rt == TYPE_INT) {
                printf("INT2FLOATS\n");
            }

            switch (value->operator) {
                case TOKEN_EQUALS:         printf("EQS\n"); break;
                case TOKEN_MORE_THAN:      printf("GTS\n"); break;
                case TOKEN_LESS_THAN:      printf("LTS\n"); break;
                case TOKEN_NOT_EQUALS:     printf("EQS\nNOTS\n"); break;
                case TOKEN_MORE_OR_EQUALS: printf("LTS\nNOTS\n"); break;
                case TOKEN_LESS_OR_EQUALS: printf("GTS\nNOTS\n"); break;
                default: break;
            }
            return TYPE_BOOL;
        }

        default:
            return TYPE_UNKNOWN;
    }
}

void generate_statement(Statement *stmt) {
    if (stmt == NULL) return;
    size_t id;
    IfElseStatement *if_stmt;
    WhileStatement *while_stmt;
    FunctionDefinition *funct;
    ReturnStatement *retrn;

    switch (stmt->type) {
        case STATEMENT_DECLARATION:
            if (stmt->structur.declaration.value != NULL) {
                DataType expr_type = generate_expression(stmt->structur.declaration.value);
                DataType var_type = decl_to_data_type(stmt->structur.declaration.declared_type);
                if (var_type == TYPE_UNKNOWN) {
                    var_type = expr_type;
                }
                if (var_type == TYPE_DOUBLE && expr_type == TYPE_INT) {
                    printf("INT2FLOATS\n");
                }

                char *unique_name = stmt->structur.declaration.name;
                printf("POPS LF@%s\n", unique_name);

                char *base_name = malloc(strlen(unique_name) + 1);
                if (base_name != NULL) {
                    strcpy(base_name, unique_name);
                    char *dollar = strchr(base_name, '$');
                    if (dollar != NULL) *dollar = '\0';

                    SymbolData *sdata = symbol_data_create_var(unique_name, var_type, true);
                    if (!symtable_insert(current_scope, base_name, sdata)) {
                        symbol_data_free(sdata);
                    }
                    free(base_name);
                }
            }
            break;

        case STATEMENT_ASSIGNMENT: {
            DataType expr_type = generate_expression(stmt->structur.assign.value);
            SymbolData *sym = symtable_lookup_recursive(current_scope, stmt->structur.assign.name);
            if (sym != NULL && sym->type == TYPE_DOUBLE && expr_type == TYPE_INT) {
                printf("INT2FLOATS\n");
            }
            printf("POPS LF@%s\n", sym ? sym->name : stmt->structur.assign.name);
            break;
        }

        case STATEMENT_FUNCTION_CALL:
            generate_function_call(&stmt->structur.function_call);
            printf("POPS GF@%%tmp1\n");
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
        
        case STATEMENT_FUNCTION_DEFINITION: {
            funct = &stmt->structur.function_definition;
            if (funct->is_main == MAIN) {
                main_name = funct->name;
            }
            curr_return_type = funct->return_type;
            SymbolData *func_sym = symtable_lookup_recursive(global_functs, funct->name);

            printf("LABEL $%s\n", funct->name);
            printf("CREATEFRAME\n");
            printf("PUSHFRAME\n");

            current_scope = symtable_init(NULL);
            for (size_t i = 0; i < funct->parameters.count; i++) {
                char *pname = funct->parameters.items[i].name;
                DataType ptype = decl_to_data_type(funct->parameters.items[i].type);
                printf("DEFVAR LF@%s\n", pname);
                SymbolData *pdata = symbol_data_create_var(pname, ptype, false);
                if (!symtable_insert(current_scope, pname, pdata)) {
                    symbol_data_free(pdata);
                }
            }
            for (size_t i = funct->parameters.count; i > 0; i--) {
                printf("POPS LF@%s\n", funct->parameters.items[i - 1].name);
            }

            declare_vars(&funct->body);

            size_t stmt_count = funct->body.count;
            for (size_t i = 0; i + 1 < stmt_count; i++) {
                generate_statement(&funct->body.statements[i]);
            }

            if (stmt_count > 0) {
                Statement *last = &funct->body.statements[stmt_count - 1];
                if (last->type == STATEMENT_FUNCTION_CALL) {
                    DataType ret_t = generate_function_call(&last->structur.function_call);
                    if (curr_return_type == DECL_TYPE_UNIT) {
                        printf("POPS GF@%%tmp1\nPUSHS nil@nil\n");
                    } 
                    else {
                        if (curr_return_type == DECL_TYPE_DOUBLE && ret_t == TYPE_INT) {
                            printf("INT2FLOATS\n");
                        }
                        if (func_sym != NULL && func_sym->return_type == TYPE_UNKNOWN) {
                            func_sym->return_type = ret_t;
                        }
                    }
                } 
                else {
                    generate_statement(last);
                    if (func_sym != NULL && func_sym->return_type == TYPE_UNKNOWN) {
                        func_sym->return_type = TYPE_UNIT;
                    }
                    printf("PUSHS nil@nil\n");
                }
            } 
            else {
                printf("PUSHS nil@nil\n");
            }

            symtable_free(current_scope);
            current_scope = NULL;

            printf("POPFRAME\n");
            printf("RETURN\n");
            curr_return_type = DECL_TYPE_NOT_SPECIFIED;
            break;
        }
        
        case STATEMENT_RETURN:
            retrn = &stmt->structur.function_return;
            if (retrn->value != NULL) {
                DataType expr_type = generate_expression(retrn->value);
                if (curr_return_type == DECL_TYPE_UNIT) {
                    printf("POPS GF@%%tmp1\n");
                    printf("PUSHS nil@nil\n");
                } 
                else if (curr_return_type == DECL_TYPE_DOUBLE && expr_type == TYPE_INT) {
                    printf("INT2FLOATS\n");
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

    SymTable *out_scope = current_scope;
    if (out_scope != NULL) {
        current_scope = symtable_init(out_scope);
    }

    for (size_t i = 0; i < seq->count; i++) {
        generate_statement(&seq->statements[i]);
    }

    if (out_scope != NULL) {
        symtable_free(current_scope);
        current_scope = out_scope;
    }
}

void generate_code(StatementsSequence *ast) {
    if (ast == NULL) return;
    main_name = NULL;
    global_functs = symtable_init(NULL);
    register_functions(ast);
    printf(".IFJcode26\n");
    printf("DEFVAR GF@%%tmp1\n");
    printf("DEFVAR GF@%%tmp2\n");
    printf("DEFVAR GF@%%tmp3\n");
    printf("DEFVAR GF@%%tmp4\n");
    printf("JUMP $$main\n");

    generate_sequence(ast);

    if (main_name != NULL) {
        printf("LABEL $$main\n");
        printf("CALL $%s\n", main_name);
        printf("POPS GF@%%tmp1\n");
        printf("EXIT int@0\n");
    }

    symtable_free(global_functs);
    global_functs = NULL;
}