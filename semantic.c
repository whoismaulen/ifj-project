/*
    Project: Implementation of the IFJ26 imperative language compiler
    File: semantic.c
    Description: Semantic analyzer implementation
    Author: Polina Datsyk (xdatsyp00)
*/

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "semantic.h"
#include "symtable.h"
// Print a semantic error message to stderr and return the error code
static int sem_error(int code, const char *msg, const char *name) {
    if (name != NULL) {
        fprintf(stderr, "Semantic error %d: %s (%s)\n", code, msg, name);
    } else {
        fprintf(stderr, "Semantic error %d: %s\n", code, msg);
    }
    return code;
}
// Convert parser type enum to DataType
static DataType get_data_type(DeclaredType decl) {
    if (decl == DECL_TYPE_INT) {
        return TYPE_INT;
    } else if (decl == DECL_TYPE_DOUBLE) {
        return TYPE_DOUBLE;
    } else if (decl == DECL_TYPE_STRING) {
        return TYPE_STRING;
    } else if (decl == DECL_TYPE_UNIT) {
        return TYPE_UNIT;
    }
    return TYPE_UNKNOWN;
}
// Check if types match for assignment
int check_assignment(DataType variable_type, DataType expression_type, bool is_val) {
    // Can't reassign val variables
    if (is_val) {
        return 7;
    }
    if (variable_type == expression_type) {
        return 0;
    }
    // Int can be implicitly converted to Double
    if (variable_type == TYPE_DOUBLE && expression_type == TYPE_INT) {
        return 0;
    }
    return 6;
}
// Check types for math operators and string +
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
    if ((left == TYPE_INT || left == TYPE_DOUBLE) && (right == TYPE_INT || right == TYPE_DOUBLE)) {
        if (left == TYPE_DOUBLE || right == TYPE_DOUBLE) {
            *result = TYPE_DOUBLE;
        } else {
            *result = TYPE_INT;
        }
        return 0;
    }
    return 6;
}
// Check types for comparison operators (==, !=,<,>,..)
static int check_logic(DataType left, TokenType op, DataType right, DataType *result) {
    if (op != TOKEN_EQUALS && op != TOKEN_NOT_EQUALS && op != TOKEN_LESS_THAN &&
        op != TOKEN_LESS_OR_EQUALS && op != TOKEN_MORE_THAN && op != TOKEN_MORE_OR_EQUALS) {
        return 6;
    }
    if ((left == TYPE_INT || left == TYPE_DOUBLE) && (right == TYPE_INT || right == TYPE_DOUBLE)) {
        *result = TYPE_BOOL;
        return 0;
    }
    if (left == TYPE_STRING && right == TYPE_STRING) {
        *result = TYPE_BOOL;
        return 0;
    }
    if (left == TYPE_UNIT && right == TYPE_UNIT && (op == TOKEN_EQUALS || op == TOKEN_NOT_EQUALS)) {
        *result = TYPE_BOOL;
        return 0;
    }
    return 6;
}
static int evaluate_ast(const AstValue *node, SymTable *symtable, DataType *out_type);
static int check_block(const StatementsSequence *seq, SymTable *table, DataType ret_type,
                       bool in_func, bool *has_ret);
// Check built-in functions (print, readLine, substr...)
static int check_builtins(const FunctionCall *call, SymTable *table, DataType *out_type,
                          bool *found) {
    *found = true;
    size_t argc = call->arguments.count;
    if (strcmp(call->name, "print") == 0) {
        if (argc != 1) {
            return sem_error(5, "Incorrect namber of arguments", call->name);
        }
        DataType t;
        int err = evaluate_ast(call->arguments.items[0], table, &t);
        if (err != 0) {
            return err;
        }
        *out_type = TYPE_UNIT;
        return 0;
    }
    if (strcmp(call->name, "readLine") == 0) {
        if (argc != 0) {
            return sem_error(5, "Incorrect namber of arguments", call->name);
        }
        *out_type = TYPE_STRING;
        return 0;
    }
    if (strcmp(call->name, "readInt") == 0) {
        if (argc != 0) {
            return sem_error(5, "Incorrect namber of arguments", call->name);
        }
        *out_type = TYPE_INT;
        return 0;
    }
    if (strcmp(call->name, "readDouble") == 0) {
        if (argc != 0) {
            return sem_error(5, "Incorrect namber of arguments", call->name);
        }
        *out_type = TYPE_DOUBLE;
        return 0;
    }
    if (strcmp(call->name, "toStr") == 0) {
        if (argc != 1) {
            return sem_error(5, "Incorrect namber of arguments", call->name);
        }
        DataType t;
        int err = evaluate_ast(call->arguments.items[0], table, &t);
        if (err != 0) {
            return err;
        }
        *out_type = TYPE_STRING;
        return 0;
    }
    if (strcmp(call->name, "toInt") == 0) {
        if (argc != 1) {
            return sem_error(5, "Incorrect namber of arguments", call->name);
        }
        DataType t;
        int err = evaluate_ast(call->arguments.items[0], table, &t);
        if (err != 0) {
            return err;
        }
        if (t != TYPE_DOUBLE) {
            return sem_error(5, "Incorrect argument type", call->name);
        }
        *out_type = TYPE_INT;
        return 0;
    }
    if (strcmp(call->name, "strLength") == 0) {
        if (argc != 1) {
            return sem_error(5, "Incorrect namber of arguments", call->name);
        }
        DataType t;
        int err = evaluate_ast(call->arguments.items[0], table, &t);
        if (err != 0) {
            return err;
        }
        if (t != TYPE_STRING) {
            return sem_error(5, "Incorrect argument type", call->name);
        }
        *out_type = TYPE_INT;
        return 0;
    }
    if (strcmp(call->name, "chr") == 0) {
        if (argc != 1) {
            return sem_error(5, "Incorrect namber of argumentsv", call->name);
        }
        DataType t;
        int err = evaluate_ast(call->arguments.items[0], table, &t);
        if (err != 0) {
            return err;
        }
        if (t != TYPE_INT) {
            return sem_error(5, "Incorrect argument type", call->name);
        }
        *out_type = TYPE_STRING;
        return 0;
    }
    if (strcmp(call->name, "ord") == 0) {
        if (argc != 2) {
            return sem_error(5, "Incorrect namber of arguments", call->name);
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
            return sem_error(5, "Incorrect argument tyoe", call->name);
        }
        *out_type = TYPE_INT;
        return 0;
    }
    if (strcmp(call->name, "substr") == 0) {
        if (argc != 3) {
            return sem_error(5, "Incorrect namber of arguments", call->name);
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
            return sem_error(5, "Incorrect argument type", call->name);
        }
        *out_type = TYPE_STRING;
        return 0;
    }
    *found = false;
    return 0;
}
// Check function call (built-in or user-defined)
static int evaluate_call(const FunctionCall *call, SymTable *symtable, DataType *out_type) {
    if (call == NULL || call->name == NULL) {
        return 99;
    }
    bool is_builtin = false;
    int err = check_builtins(call, symtable, out_type, &is_builtin);
    if (is_builtin) {
        return err;
    }
    SymbolData *fn = symtable_lookup_recursive(symtable, call->name);
    if (fn == NULL || !fn->is_function) {
        return sem_error(3, "Undeclared function", call->name);
    }
    if (call->arguments.count != fn->param_count) {
        return sem_error(5, "Incorrect number of arguments", call->name);
    }
    for (size_t i = 0; i < call->arguments.count; i++) {
        DataType arg_type;
        err = evaluate_ast(call->arguments.items[i], symtable, &arg_type);
        if (err != 0) {
            return err;
        }
        if (check_assignment(fn->param_types[i], arg_type, false) != 0) {
            return sem_error(5, "Incorrect argument type", call->name);
        }
    }
    *out_type = fn->return_type;
    return 0;
}
// Figure out the data type of an expression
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
            return sem_error(3, "Undeclared variable", node->data);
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
                return sem_error(6, "Invalid type for unary operator", NULL);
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
        if (check_binary(left_type, node->operator, right_type, out_type) != 0) {
            return sem_error(6, "Incompatible types in expression", NULL);
        }
        return 0;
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
        if (check_logic(left_type, node->operator, right_type, out_type) != 0) {
            return sem_error(6, "Incompatible types in comparison", NULL);
        }
        return 0;
    }
    if (node->type == VALUE_FUNCTION_CALL) {
        return evaluate_call(node->function_call, symtable, out_type);
    }
    return 99;
}
// Check all statements inside a block
static int check_block(const StatementsSequence *seq, SymTable *table, DataType ret_type,
                       bool in_func, bool *has_ret) {
    if (seq == NULL) {
        return 0;
    }
    for (size_t i = 0; i < seq->count; i++) {
        Statement stmt = seq->statements[i];
        if (stmt.type == STATEMENT_DECLARATION) {
            // Variable declaration
            DataType expr_type;
            int err = evaluate_ast(stmt.structur.declaration.value, table, &expr_type);
            if (err != 0) {
                return err;
            }
            DataType var_type = expr_type;
            if (stmt.structur.declaration.declared_type != DECL_TYPE_NOT_SPECIFIED) {
                var_type = get_data_type(stmt.structur.declaration.declared_type);
            }
            if (check_assignment(var_type, expr_type, false) != 0) {
                return sem_error(6, "Value type does not match variable type",
                                 stmt.structur.declaration.name);
            }
            bool is_mutable = false;
            if (stmt.structur.declaration.is_changeable == CHANGEABLE) {
                is_mutable = true;
            }
            SymbolData *new_sym =
                symbol_data_create_var(stmt.structur.declaration.name, var_type, is_mutable);
            if (new_sym == NULL) {
                return 99;
            }
            if (!symtable_insert(table, stmt.structur.declaration.name, new_sym)) {
                symbol_data_free(new_sym);
                return sem_error(4, "Redeclaration of variable",
                                 stmt.structur.declaration.name);
            }
        } else if (stmt.type == STATEMENT_ASSIGNMENT) {
            // Variable assignment
            SymbolData *sym = symtable_lookup_recursive(table, stmt.structur.assign.name);
            if (sym == NULL || sym->is_function) {
                return sem_error(3, "Undeclared variable", stmt.structur.assign.name);
            }
            DataType expr_type;
            int err = evaluate_ast(stmt.structur.assign.value, table, &expr_type);
            if (err != 0) {
                return err;
            }
            err = check_assignment(sym->type, expr_type, !sym->is_mutable);
            if (err != 0) {
                return sem_error(err, "Invalid assignment", stmt.structur.assign.name);
            }
        } else if (stmt.type == STATEMENT_WHILE) {
            // While loop (new local scope for body)
            DataType cond_type;
            int err = evaluate_ast(stmt.structur.while_loop.condition, table, &cond_type);
            if (err != 0) {
                return err;
            }
            if (cond_type != TYPE_BOOL) {
                return sem_error(6, "While condition must be boolean", NULL);
            }
            SymTable *loop_table = symtable_init(table);
            if (loop_table == NULL) {
                return 99;
            }
            err = check_block(&stmt.structur.while_loop.body, loop_table, ret_type, in_func, NULL);
            symtable_free(loop_table);
            if (err != 0) {
                return err;
            }
        } else if (stmt.type == STATEMENT_IF_ELSE) {
            // If-else branches (separate scopes, both must return for has_ret)
            DataType cond_type;
            int err = evaluate_ast(stmt.structur.if_else.condition, table, &cond_type);
            if (err != 0) {
                return err;
            }
            if (cond_type != TYPE_BOOL) {
                return sem_error(6, "If condition must be boolean", NULL);
            }
            bool if_ret = false;
            SymTable *if_table = symtable_init(table);
            if (if_table == NULL) {
                return 99;
            }
            err = check_block(&stmt.structur.if_else.if_body, if_table, ret_type, in_func, &if_ret);
            symtable_free(if_table);
            if (err != 0) {
                return err;
            }
            bool else_ret = false;
            SymTable *else_table = symtable_init(table);
            if (else_table == NULL) {
                return 99;
            }
            err = check_block(&stmt.structur.if_else.else_body, else_table, ret_type, in_func,
                              &else_ret);
            symtable_free(else_table);
            if (err != 0) {
                return err;
            }
            if (has_ret != NULL && if_ret && else_ret) {
                *has_ret = true;
            }
        } else if (stmt.type == STATEMENT_FUNCTION_CALL) {
            DataType call_ret = TYPE_UNKNOWN;
            int err = evaluate_call(&stmt.structur.function_call, table, &call_ret);
            if (err != 0) {
                return err;
            }
            if (has_ret != NULL && i + 1 == seq->count && ret_type != TYPE_UNIT) {
                if (check_assignment(ret_type, call_ret, false) != 0) {
                    return sem_error(6, "Invalid assignment", NULL);
                }
                *has_ret = true;
            }
        } else if (stmt.type == STATEMENT_RETURN) {
            if (!in_func) {
                return sem_error(10, "Return statement outside of function", NULL);
            }
            if (has_ret != NULL) {
                *has_ret = true;
            }
            if (stmt.structur.function_return.value == NULL) {
                if (ret_type != TYPE_UNIT) {
                    return sem_error(10, "Empty return in a non-Unit function", NULL);
                }
            } else {
                if (ret_type == TYPE_UNIT) {
                    return sem_error(10, "Returning a value from a Unit function", NULL);
                }
                DataType val_type;
                int err = evaluate_ast(stmt.structur.function_return.value, table, &val_type);
                if (err != 0) {
                    return err;
                }
                if (check_assignment(ret_type, val_type, false) != 0) {
                    return sem_error(6, "Invalid assignment", NULL);
                }
            }
        }
    }
    return 0;
}
// Main semantic analysis function (runs in two passes)
int semantic_analyze(const StatementsSequence *ast) {
    if (ast == NULL) {
        return 0;
    }
    SymTable *global_table = symtable_init(NULL);
    if (global_table == NULL) {
        return 99;
    }
    // First pass: register all functions in global table and check @main
    bool has_main = false;
    for (size_t i = 0; i < ast->count; i++) {
        Statement stmt = ast->statements[i];
        if (stmt.type == STATEMENT_FUNCTION_DEFINITION) {
            FunctionDefinition def = stmt.structur.function_definition;
            DataType fn_ret = TYPE_UNIT;
            if (def.return_type != DECL_TYPE_NOT_SPECIFIED) {
                fn_ret = get_data_type(def.return_type);
            }
            if (def.is_main == MAIN) {
                if (has_main) {
                    symtable_free(global_table);
                    return sem_error(4, "Redeclaration of @main", def.name);
                }
                has_main = true;
                if (def.parameters.count > 0) {
                    symtable_free(global_table);
                    return sem_error(5, "@main must not have parameters", def.name);
                }
                if (fn_ret != TYPE_UNIT) {
                    symtable_free(global_table);
                    return sem_error(6, "@main must return Unit", def.name);
                }
            }
            size_t pcount = def.parameters.count;
            DataType *ptypes = NULL;
            if (pcount > 0) {
                ptypes = malloc(pcount * sizeof(DataType));
                if (ptypes == NULL) {
                    symtable_free(global_table);
                    return 99;
                }
                for (size_t p = 0; p < pcount; p++) {
                    ptypes[p] = get_data_type(def.parameters.items[p].type);
                }
            }
            SymbolData *fn_sym = symbol_data_create_func(def.name, fn_ret, pcount, ptypes);
            free(ptypes);
            if (fn_sym == NULL) {
                symtable_free(global_table);
                return 99;
            }
            if (!symtable_insert(global_table, def.name, fn_sym)) {
                symbol_data_free(fn_sym);
                symtable_free(global_table);
                return sem_error(4, "Redeclaration of function", def.name);
            }
        }
    }
    if (!has_main) {
        symtable_free(global_table);
        return sem_error(3, "Missing @main function", NULL);
    }
    // Second pass: check bodies of all functions
    for (size_t i = 0; i < ast->count; i++) {
        Statement stmt = ast->statements[i];
        if (stmt.type == STATEMENT_FUNCTION_DEFINITION) {
            FunctionDefinition def = stmt.structur.function_definition;
            SymTable *fn_table = symtable_init(global_table);
            if (fn_table == NULL) {
                symtable_free(global_table);
                return 99;
            }
            // Add function parameters to local scope
            for (size_t p = 0; p < def.parameters.count; p++) {
                FunctionParameter param = def.parameters.items[p];
                SymbolData *p_sym =
                    symbol_data_create_var(param.name, get_data_type(param.type), false);
                if (p_sym == NULL || !symtable_insert(fn_table, param.name, p_sym)) {
                    if (p_sym != NULL) {
                        symbol_data_free(p_sym);
                    }
                    symtable_free(fn_table);
                    symtable_free(global_table);
                    return sem_error(4, "Redeclaration of parameter", param.name);
                }
            }
            DataType fn_ret = TYPE_UNIT;
            if (def.return_type != DECL_TYPE_NOT_SPECIFIED) {
                fn_ret = get_data_type(def.return_type);
            }
            bool has_ret = false;
            int err = check_block(&def.body, fn_table, fn_ret, true, &has_ret);
            symtable_free(fn_table);
            if (err != 0) {
                symtable_free(global_table);
                return err;
            }
            if (fn_ret != TYPE_UNIT && !has_ret) {
                symtable_free(global_table);
                return sem_error(10, "Missing return statement in function", def.name);
            }
        }
    }
    symtable_free(global_table);
    return 0;
}
