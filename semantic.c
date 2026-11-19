/*
    Název projektu: Implementace překladače imperativního jazyka IFJ26
    Soubor: semantic.c
    Popis: Sémantický analyzátor
    Autor: Polina Datsyk (xdatsyp00)
*/
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "semantic.h"
#include "symtable.h"
#include "common.h"

static DataType decl_to_data_type(DeclaredType decl) {
    if (decl == DECL_TYPE_INT) {
        return TYPE_INT;
    } else if (decl == DECL_TYPE_DOUBLE) {
        return TYPE_DOUBLE;
    } else if (decl == DECL_TYPE_STRING) {
        return TYPE_STRING;
    } else if (decl == DECL_TYPE_UNIT) {
        return TYPE_UNIT;
    } else {
        return TYPE_UNKNOWN;
    }
}
int check_assignment(DataType variable_type, DataType expression_type, bool is_val) {
    if (is_val) {
        return 7;
    }
    if (variable_type == expression_type) {
        return 0;
    }
    if (variable_type == TYPE_DOUBLE && expression_type == TYPE_INT) {
        return 0;
    }
    return 6;
}
int check_binary(DataType left, TokenType op, DataType right, DataType *result) {
    if (op != TOKEN_PLUS && op != TOKEN_MINUS && op != TOKEN_MULTIPLY && op != TOKEN_DIVIDE) {
        return 6;
    }
    if (op == TOKEN_PLUS && left == TYPE_STRING && right == TYPE_STRING) {
        *result = TYPE_STRING;
        return 0;
    }
    if (left == TYPE_STRING || right == TYPE_STRING) {
        return 6;
    }
    if ((left == TYPE_INT || left == TYPE_DOUBLE) &&
        (right == TYPE_INT || right == TYPE_DOUBLE)) {
        if (left == TYPE_DOUBLE || right == TYPE_DOUBLE) {
            *result = TYPE_DOUBLE;
        } else {
            *result = TYPE_INT;
        }
        return 0;
    }
    return 6;
}
static int check_logic(DataType left, TokenType op, DataType right, DataType *result) {
    if (op != TOKEN_EQUALS && op != TOKEN_NOT_EQUALS &&
        op != TOKEN_LESS_THAN && op != TOKEN_MORE_THAN &&
        op != TOKEN_LESS_OR_EQUALS && op != TOKEN_MORE_OR_EQUALS) {
        return 6;
    }
    if (left == TYPE_STRING && right == TYPE_STRING) {
        *result = TYPE_BOOL;
        return 0;
    }
    if ((left == TYPE_INT || left == TYPE_DOUBLE) &&
        (right == TYPE_INT || right == TYPE_DOUBLE)) {
        *result = TYPE_BOOL;
        return 0;
    }
    if (left == TYPE_UNIT && right == TYPE_UNIT &&
        (op == TOKEN_EQUALS || op == TOKEN_NOT_EQUALS)) {
        *result = TYPE_BOOL;
        return 0;
    }
    return 6;
}
static int evaluate_ast(const AstValue *node, SymTable *symtable, DataType *out_type);
static int check_builtin_call(const FunctionCall *call, SymTable *table, DataType *out_type, bool *is_builtin) {
    *is_builtin = true;
    size_t argc = call->arguments.count;
    if (strcmp(call->name, "print") == 0) {
        if (argc != 1) {
            return 5;
        }
        DataType t;
        int err = evaluate_ast(call->arguments.items[0], table, &t);
        if (err != 0) {
            return err;
        }
        if (out_type != NULL) {
            *out_type = TYPE_UNIT;
        }
        return 0;
    }
    if (strcmp(call->name, "readLine") == 0) {
        if (argc != 0) {
            return 5;
        }
        if (out_type != NULL) {
            *out_type = TYPE_STRING;
        }
        return 0;
    }
    if (strcmp(call->name, "readInt") == 0) {
        if (argc != 0) {
            return 5;
        }
        if (out_type != NULL) {
            *out_type = TYPE_INT;
        }
        return 0;
    }
    if (strcmp(call->name, "readDouble") == 0) {
        if (argc != 0) {
            return 5;
        }
        if (out_type != NULL) {
            *out_type = TYPE_DOUBLE;
        }
        return 0;
    }
    if (strcmp(call->name, "toStr") == 0) {
        if (argc != 1) {
            return 5;
        }
        DataType t;
        int err = evaluate_ast(call->arguments.items[0], table, &t);
        if (err != 0) {
            return err;
        }
        if (out_type != NULL) {
            *out_type = TYPE_STRING;
        }
        return 0;
    }
    if (strcmp(call->name, "toInt") == 0) {
        if (argc != 1) {
            return 5;
        }
        DataType t;
        int err = evaluate_ast(call->arguments.items[0], table, &t);
        if (err != 0) {
            return err;
        }
        if (t != TYPE_DOUBLE && t != TYPE_INT) {
            return 5;
        }
        if (out_type != NULL) {
            *out_type = TYPE_INT;
        }
        return 0;
    }
    if (strcmp(call->name, "strLength") == 0) {
        if (argc != 1) {
            return 5;
        }
        DataType t;
        int err = evaluate_ast(call->arguments.items[0], table, &t);
        if (err != 0) {
            return err;
        }
        if (t != TYPE_STRING) {
            return 5;
        }
        if (out_type != NULL) {
            *out_type = TYPE_INT;
        }
        return 0;
    }
    if (strcmp(call->name, "chr") == 0) {
        if (argc != 1) {
            return 5;
        }
        DataType t;
        int err = evaluate_ast(call->arguments.items[0], table, &t);
        if (err != 0) {
            return err;
        }
        if (t != TYPE_INT) {
            return 5;
        }
        if (out_type != NULL) {
            *out_type = TYPE_STRING;
        }
        return 0;
    }
    if (strcmp(call->name, "ord") == 0) {
        if (argc != 2) {
            return 5;
        }
        DataType t0, t1;
        int err = evaluate_ast(call->arguments.items[0], table, &t0);
        if (err != 0) {
            return err;
        }
        err = evaluate_ast(call->arguments.items[1], table, &t1);
        if (err != 0) {
            return err;
        }
        if (t0 != TYPE_STRING || t1 != TYPE_INT) {
            return 5;
        }
        if (out_type != NULL) {
            *out_type = TYPE_INT;
        }
        return 0;
    }
    if (strcmp(call->name, "substr") == 0) {
        if (argc != 3) {
            return 5;
        }
        DataType t0, t1, t2;
        int err = evaluate_ast(call->arguments.items[0], table, &t0);
        if (err != 0) {
            return err;
        }
        err = evaluate_ast(call->arguments.items[1], table, &t1);
        if (err != 0) {
            return err;
        }
        err = evaluate_ast(call->arguments.items[2], table, &t2);
        if (err != 0) {
            return err;
        }
        if (t0 != TYPE_STRING || t1 != TYPE_INT || t2 != TYPE_INT) {
            return 5;
        }
        if (out_type != NULL) {
            *out_type = TYPE_STRING;
        }
        return 0;
    }
    *is_builtin = false;
    return 0;
}
static int check_function_call(const FunctionCall *call, SymTable *table, DataType *out_type) {
    if (call == NULL || call->name == NULL) {
        return 99;
    }
    bool is_builtin = false;
    int builtin_err = check_builtin_call(call, table, out_type, &is_builtin);
    if (is_builtin) {
        return builtin_err;
    }
    SymbolData *func = symtable_lookup_recursive(table, call->name);
    if (func == NULL || !func->is_function) {
        return 3;
    }
    if (func->param_count != call->arguments.count) {
        return 5;
    }
    for (size_t i = 0; i < call->arguments.count; i++) {
        DataType arg_type;
        int err = evaluate_ast(call->arguments.items[i], table, &arg_type);
        if (err != 0) {
            return err;
        }
        if (check_assignment(func->param_types[i], arg_type, false) != 0) {
            return 5;
        }
    }
    if (out_type != NULL) {
        *out_type = func->return_type;
    }
    return 0;
}
static int evaluate_ast(const AstValue *node, SymTable *symtable, DataType *out_type) {
    if (node == NULL) {
        return 99;
    }
    if (node->type == VALUE_INT_LITERAL) {
        *out_type = TYPE_INT;
        return 0;
    }
    if (node->type == VALUE_DOUBLE_LITERAL) {
        *out_type = TYPE_DOUBLE;
        return 0;
    }
    if (node->type == VALUE_STRING_LITERAL) {
        *out_type = TYPE_STRING;
        return 0;
    }
    if (node->type == VALUE_UNIT_LITERAL) {
        *out_type = TYPE_UNIT;
        return 0;
    }
    if (node->type == VALUE_IDENTIFIER) {
        SymbolData *sym = symtable_lookup_recursive(symtable, node->data);
        if (sym == NULL || sym->is_function) {
            return 3;
        }
        *out_type = sym->type;
        return 0;
    }
    if (node->type == VALUE_MATH) {
        if (node->left == NULL && (node->operator == TOKEN_MINUS || node->operator == TOKEN_PLUS)) {
            DataType right_type;
            int err = evaluate_ast(node->right, symtable, &right_type);
            if (err != 0) {
                return err;
            }
            if (right_type != TYPE_INT && right_type != TYPE_DOUBLE) {
                return 6;
            }
            *out_type = right_type;
            return 0;
        }
        DataType left_type, right_type;
        int err = evaluate_ast(node->left, symtable, &left_type);
        if (err != 0) {
            return err;
        }
        err = evaluate_ast(node->right, symtable, &right_type);
        if (err != 0) {
            return err;
        }
        return check_binary(left_type, node->operator, right_type, out_type);
    }
    if (node->type == VALUE_LOGIC) {
        DataType left_type, right_type;
        int err = evaluate_ast(node->left, symtable, &left_type);
        if (err != 0) {
            return err;
        }
        err = evaluate_ast(node->right, symtable, &right_type);
        if (err != 0) {
            return err;
        }
        return check_logic(left_type, node->operator, right_type, out_type);
    }
    if (node->type == VALUE_FUNCTION_CALL) {
        return check_function_call(node->function_call, symtable, out_type);
    }
    return 99;
}
static int analyze_sequence(const StatementsSequence *seq, SymTable *table, DataType expected_return_type, bool *has_return) {
    if (seq == NULL) {
        return 0;
    }
    for (size_t i = 0; i < seq->count; i++) {
        Statement stmt = seq->statements[i];
        if (stmt.type == STATEMENT_DECLARATION) {
            DataType expr_type = TYPE_UNKNOWN;
            if (stmt.structur.declaration.value != NULL) {
                int err = evaluate_ast(stmt.structur.declaration.value, table, &expr_type);
                if (err != 0) {
                    return err;
                }
            }
            DataType var_type = decl_to_data_type(stmt.structur.declaration.declared_type);
            if (var_type == TYPE_UNKNOWN) {
                if (expr_type == TYPE_UNKNOWN) {
                    return 6;
                }
                var_type = expr_type;
            } else if (expr_type != TYPE_UNKNOWN) {
                if (check_assignment(var_type, expr_type, false) != 0) {
                    return 6;
                }
            }
            bool is_mutable = false;
            if (stmt.structur.declaration.is_changeable == CHANGEABLE) {
                is_mutable = true;
            }
            SymbolData *new_sym = symbol_data_create_var(stmt.structur.declaration.name, var_type, is_mutable);
            if (new_sym == NULL) {
                return 99;
            }
            if (!symtable_insert(table, stmt.structur.declaration.name, new_sym)) {
                symbol_data_free(new_sym);
                return 4;
            }
        }
        else if (stmt.type == STATEMENT_ASSIGNMENT) {
            DataType expr_type;
            int err = evaluate_ast(stmt.structur.assign.value, table, &expr_type);
            if (err != 0) {
                return err;
            }
            SymbolData *sym = symtable_lookup_recursive(table, stmt.structur.assign.name);
            if (sym == NULL || sym->is_function) {
                return 3;
            }
            err = check_assignment(sym->type, expr_type, !sym->is_mutable);
            if (err != 0) {
                return err;
            }
        }
        else if (stmt.type == STATEMENT_WHILE) {
            DataType cond_type;
            int err = evaluate_ast(stmt.structur.while_loop.condition, table, &cond_type);
            if (err != 0) {
                return err;
            }
            if (cond_type != TYPE_BOOL) {
                return 6;
            }

            SymTable *loop_scope = symtable_init(table);
            if (loop_scope == NULL) {
                return 99;
            }
            err = analyze_sequence(&stmt.structur.while_loop.body, loop_scope, expected_return_type, NULL);
            symtable_free(loop_scope);
            if (err != 0) {
                return err;
            }
        }
        else if (stmt.type == STATEMENT_IF_ELSE) {
            DataType cond_type;
            int err = evaluate_ast(stmt.structur.if_else.condition, table, &cond_type);
            if (err != 0) {
                return err;
            }
            if (cond_type != TYPE_BOOL) {
                return 6;
            }
            bool if_ret = false;
            SymTable *if_scope = symtable_init(table);
            if (if_scope == NULL) {
                return 99;
            }
            err = analyze_sequence(&stmt.structur.if_else.if_body, if_scope, expected_return_type, &if_ret);
            symtable_free(if_scope);
            if (err != 0) {
                return err;
            }
            bool else_ret = false;
            SymTable *else_scope = symtable_init(table);
            if (else_scope == NULL) {
                return 99;
            }
            err = analyze_sequence(&stmt.structur.if_else.else_body, else_scope, expected_return_type, &else_ret);
            symtable_free(else_scope);
            if (err != 0) {
                return err;
            }
            if (has_return != NULL && if_ret && else_ret) {
                *has_return = true;
            }
        }
        else if (stmt.type == STATEMENT_FUNCTION_CALL) {
            DataType call_ret = TYPE_UNKNOWN;
            int err = check_function_call(&stmt.structur.function_call, table, &call_ret);
            if (err != 0) {
                return err;
            }
            if (has_return != NULL && i + 1 == seq->count && expected_return_type != TYPE_UNIT) {
                if (check_assignment(expected_return_type, call_ret, false) != 0) {
                    return 6;
                }
                *has_return = true;
            }
        }
        else if (stmt.type == STATEMENT_RETURN) {
            if (has_return != NULL) {
                *has_return = true;
            }
            if (stmt.structur.function_return.value == NULL) {
                if (expected_return_type != TYPE_UNIT) {
                    return 10;
                }
            } else {
                if (expected_return_type == TYPE_UNIT) {
                    return 10;
                }
                DataType ret_type;
                int err = evaluate_ast(stmt.structur.function_return.value, table, &ret_type);
                if (err != 0) {
                    return err;
                }
                if (check_assignment(expected_return_type, ret_type, false) != 0) {
                    return 6;
                }
            }
        }
    }
    return 0;
}
int semantic_analyze(const StatementsSequence *ast) {
    if (ast == NULL) {
        return 0;
    }
    SymTable *global_table = symtable_init(NULL);
    if (global_table == NULL) {
        return 99;
    }
    bool has_main = false;
    for (size_t i = 0; i < ast->count; i++) {
        Statement stmt = ast->statements[i];
        if (stmt.type == STATEMENT_FUNCTION_DEFINITION) {
            FunctionDefinition def = stmt.structur.function_definition;
            DataType ret_type;
            if (def.return_type == DECL_TYPE_NOT_SPECIFIED) {
                ret_type = TYPE_UNIT;
            } else {
                ret_type = decl_to_data_type(def.return_type);
            }
            if (def.is_main == MAIN) {
                if (has_main) {
                    symtable_free(global_table);
                    return 4;
                }
                has_main = true;
                if (def.parameters.count > 0) {
                    symtable_free(global_table);
                    return 5;
                }
                if (ret_type != TYPE_UNIT) {
                    symtable_free(global_table);
                    return 6;
                }
            }
            DataType *param_types = NULL;
            if (def.parameters.count > 0) {
                param_types = malloc(sizeof(DataType) * def.parameters.count);
                if (param_types == NULL) {
                    symtable_free(global_table);
                    return 99;
                }
                for (size_t p = 0; p < def.parameters.count; p++) {
                    param_types[p] = decl_to_data_type(def.parameters.items[p].type);
                }
            }
            SymbolData *func_sym = symbol_data_create_func(def.name, ret_type, def.parameters.count, param_types);
            free(param_types);
            if (func_sym == NULL) {
                symtable_free(global_table);
                return 99;
            }
            if (!symtable_insert(global_table, def.name, func_sym)) {
                symbol_data_free(func_sym);
                symtable_free(global_table);
                return 4;
            }
        }
    }
    if (!has_main) {
        symtable_free(global_table);
        return 3;
    }
    for (size_t i = 0; i < ast->count; i++) {
        Statement stmt = ast->statements[i];
        if (stmt.type == STATEMENT_FUNCTION_DEFINITION) {
            FunctionDefinition def = stmt.structur.function_definition;
            SymTable *func_scope = symtable_init(global_table);
            if (func_scope == NULL) {
                symtable_free(global_table);
                return 99;
            }
            for (size_t p = 0; p < def.parameters.count; p++) {
                DataType p_type = decl_to_data_type(def.parameters.items[p].type);
                SymbolData *param_sym = symbol_data_create_var(def.parameters.items[p].name, p_type, false);
                if (param_sym == NULL) {
                    symtable_free(func_scope);
                    symtable_free(global_table);
                    return 99;
                }
                if (!symtable_insert(func_scope, def.parameters.items[p].name, param_sym)) {
                    symbol_data_free(param_sym);
                    symtable_free(func_scope);
                    symtable_free(global_table);
                    return 4;
                }
            }
            DataType ret_type;
            if (def.return_type == DECL_TYPE_NOT_SPECIFIED) {
                ret_type = TYPE_UNIT;
            } else {
                ret_type = decl_to_data_type(def.return_type);
            }
            bool has_return = false;
            int err = analyze_sequence(&def.body, func_scope, ret_type, &has_return);
            symtable_free(func_scope);
            if (err != 0) {
                symtable_free(global_table);
                return err;
            }
            if (ret_type != TYPE_UNIT && !has_return) {
                symtable_free(global_table);
                return 10;
            }
        }
    }
    symtable_free(global_table);
    return 0;
}
