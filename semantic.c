#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "semantic.h"
#include "symtable.h"
#include "common.h"

static char *cpy_string(const char *s) {
    size_t size = strlen(s) + 1;
    char *copy = malloc(size);

    if (copy != NULL) {
        memcpy(copy, s, size);
    }

    return copy;
}

int check_assignment(DataType variable_type, DataType expression_type, bool is_val) {
    // val нельзя изменять 
    if (is_val) {
        return 7; // ошибка
    }
    // одинаковые типы
    if (variable_type == expression_type) {
        return 0;
    }
    // единственное неявное преобразование
    if (variable_type == TYPE_DOUBLE && expression_type == TYPE_INT) {
        return 0;
    }
    // остальные комбинации запрещены
    return 6;
}

int check_binary(DataType left, TokenType op, DataType right, DataType *result) {
    if (op != TOKEN_PLUS && op != TOKEN_MINUS && op != TOKEN_MULTIPLY && op != TOKEN_DIVIDE) {
        return 6;
    }
    // String + String
    if (op == TOKEN_PLUS && left == TYPE_STRING && right == TYPE_STRING) {
        *result = TYPE_STRING;
        return 0;
    }
    // Если одна сторона String, но это не String + String, операция запрещена
    if (left == TYPE_STRING || right == TYPE_STRING) {
        return 6;
    }
    // Числовая операция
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

static int evaluate_ast(const AstValue *node, const SymTable *symtable, DataType *out_type) {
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
    if (node->type == VALUE_STRING_LITERAL) { // Добавили поддержку строк из нового common.h
        *out_type = TYPE_STRING;
        return 0;
    }
    if (node->type == VALUE_IDENTIFIER) {
        SymbolData *sym = symtable_lookup_recursive((SymTable*)symtable, node->data);
        if (sym == NULL) {
            return 3; // Ошибка: переменная не существует
        }
        *out_type = sym->type;
        return 0;
    }
    if (node->type == VALUE_MATH) {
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
            return 6; 
        }
        return 0;
    }
    return 99; 
}

int semantic_analyze(const StatementsSequence *ast) {
    if (ast == NULL) return 0;

    SymTable *table = symtable_init(NULL);

    for (size_t i = 0; i < ast->count; i++) {
        Statement stmt = ast->statements[i];

        // Обновлено под новый common.h: STATEMENT_DECLARATION и .declaration
        if (stmt.type == STATEMENT_DECLARATION) {
            DataType expr_type;
            int err = evaluate_ast(stmt.structur.declaration.value, table, &expr_type);
            if (err != 0) { 
                symtable_free(table); 
                return err; 
            }
            
            DataType var_type = expr_type; 
            if (stmt.structur.declaration.declared_type == DECL_TYPE_INT) {
                var_type = TYPE_INT;
            } else if (stmt.structur.declaration.declared_type == DECL_TYPE_DOUBLE) {
                var_type = TYPE_DOUBLE;
            } else if (stmt.structur.declaration.declared_type == DECL_TYPE_STRING) {
                var_type = TYPE_STRING;
            }

            // При создании переменной передаем false (так как её только инициализируют)
            if (check_assignment(var_type, expr_type, false) != 0) { 
                symtable_free(table); 
                return 6; 
            }

            SymbolData *new_sym = malloc(sizeof(SymbolData));
            if (new_sym == NULL) {
                symtable_free(table);
                return 99;
            }
            new_sym->name = cpy_string(stmt.structur.declaration.name);
            new_sym->type = var_type;
            new_sym->is_function = false;
            // Когда Дима Р. добавит bool is_val в SymbolData, раскомментируй строку ниже:
            // new_sym->is_val = (stmt.structur.declaration.is_changeable == UNCHANGEABLE);

            if (!symtable_insert(table, stmt.structur.declaration.name, new_sym)) {
                free(new_sym->name);
                free(new_sym);
                symtable_free(table); 
                return 4; 
            }
        } 
        
        else if (stmt.type == STATEMENT_ASSIGNMENT) {
            DataType expr_type;
            int err = evaluate_ast(stmt.structur.assign.value, table, &expr_type);
            if (err != 0) { 
                symtable_free(table); 
                return err; 
            }

            SymbolData *sym = symtable_lookup_recursive(table, stmt.structur.assign.name);
            if (sym == NULL) { 
                symtable_free(table); 
                return 3; 
            }

            // Когда Дима Р. добавит is_val, замени false на sym->is_val
            err = check_assignment(sym->type, expr_type, false);
            if (err != 0) { 
                symtable_free(table); 
                return err; 
            }
        }
        
        // В новом common.h вместо STATEMENT_PRINT теперь вызов функции
        else if (stmt.type == STATEMENT_FUNCTION_CALL) {
            for (size_t j = 0; j < stmt.structur.function_call.arguments.count; j++) {
                DataType arg_type;
                int err = evaluate_ast(stmt.structur.function_call.arguments.items[j], table, &arg_type);
                if (err != 0) {
                    symtable_free(table);
                    return err;
                }
            }
        }
    }
    
    symtable_free(table);
    return 0;
}
