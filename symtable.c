#include "symtable.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

// Internal structure of a BST node
typedef struct bst_node {
    char *key;
    SymbolData *data;
    struct bst_node *left;
    struct bst_node *right;
} BstNode;

// Symbol table structure supporting scoping via parent pointer
struct symtable {
    BstNode *root;
    SymTable *parent; 
};

// 3) Creates a new local scope (for functions or code blocks) linked to its parent scope
SymTable *symtable_init(SymTable *parent) {
    SymTable *table = malloc(sizeof(SymTable));
    if (table == NULL) {
        return NULL; // Error: Memory allocation failed
    }
    table->root = NULL;
    table->parent = parent;
    return table;
}

// Recursive helper function to free BST nodes
static void bst_free_recursive(BstNode *node) {
    if (node == NULL) return;
    bst_free_recursive(node->left);
    bst_free_recursive(node->right);

    free(node->key);
    if (node->data != NULL) {
        free(node->data->name);
        free(node->data);
    }
    free(node);
}

// Frees the entire symbol table and its tree structure
void symtable_free(SymTable *table) {
    if (table == NULL) return;
    bst_free_recursive(table->root);
    free(table);
}

// 2) Checks if a variable exists and returns its type/data.
 
// "Use of an undeclared identifier/variable".
SymbolData *symtable_lookup_recursive(SymTable *table, const char *key) {
    SymTable *current_table = table;
    
    while (current_table != NULL) {
        BstNode *current = current_table->root;
        while (current != NULL) {
            int cmp = strcmp(key, current->key);
            if (cmp == 0) {
                return current->data; // Found! Type can be accessed via current->data->type
            } else if (cmp < 0) {
                current = current->left;
            } else {
                current = current->right;
            }
        }
        // Traverse up to the outer (parent) scope
        current_table = current_table->parent;
    }
    return NULL; 
}

// Helper recursive insertion function for the BST
static BstNode *bst_insert_recursive(BstNode *node, const char *key, SymbolData *data, bool *success) {
    if (node == NULL) {
        BstNode *new_node = malloc(sizeof(BstNode));
        if (new_node == NULL) {
            *success = false;
            return NULL;
        }
        
        new_node->key = strdup(key);
        if (new_node->key == NULL) {
            free(new_node);
            *success = false;
            return NULL;
        }

        new_node->data = data;
        new_node->left = NULL;
        new_node->right = NULL;
        *success = true;
        return new_node;
    }

    int cmp = strcmp(key, node->key);
    if (cmp < 0) {
        node->left = bst_insert_recursive(node->left, key, data, success);
    } else if (cmp > 0) {
        node->right = bst_insert_recursive(node->right, key, data, success);
    } else {
         
        // This triggers a semantic/lexical conflict during variable declaration.
        *success = false; 
    }
    return node;
}

// 1) Inserts a symbol into the current scope table
bool symtable_insert(SymTable *table, const char *key, SymbolData *data) {
    if (table == NULL || key == NULL || data == NULL) {
        return false;
    }

    bool success = false;
    table->root = bst_insert_recursive(table->root, key, data, &success);
    return success;
}

// Variable declaration (int, double)
bool declare_variable(SymTable *table, const char *name, DataType type) {
    SymbolData *var_data = malloc(sizeof(SymbolData));
    if (var_data == NULL) return false;

    var_data->name = strdup(name);
    var_data->type = type; // TYPE_INT or TYPE_DOUBLE
    var_data->is_function = false;

    if (!symtable_insert(table, name, var_data)) {
        
        fprintf(stderr, "Semantic Error: Variable '%s' is already declared in this scope.\n", name);
        free(var_data->name);
        free(var_data);
        return false;
    }
    return true;
}

// Variable assignment validation (target = source)

bool check_assignment(SymTable *table, const char *target_name, const char *source_name) {
    SymbolData *target = symtable_lookup_recursive(table, target_name);
    SymbolData *source = symtable_lookup_recursive(table, source_name);

    if (target == NULL) {
        
        fprintf(stderr, "Semantic Error: Target variable '%s' is not declared.\n", target_name);
        return false;
    }
    if (source == NULL) {
        
        fprintf(stderr, "Semantic Error: Source variable '%s' is not declared.\n", source_name);
        return false;
    }

    // Type compatibility check (e.g., assigning double to int)
    if (target->type == TYPE_INT && source->type == TYPE_DOUBLE) {
        
        printf("Warning: Implicit type conversion from double to int.\n");
    }

    return true;
}

// Mathematical expressions (+, -, *, /) type checker

DataType check_math_expression(SymTable *table, const char *var1_name, const char *var2_name, char op) {
    SymbolData *v1 = symtable_lookup_recursive(table, var1_name);
    SymbolData *v2 = symtable_lookup_recursive(table, var2_name);

    if (v1 == NULL || v2 == NULL) {
        
        fprintf(stderr, "Semantic Error: Undefined variable used in mathematical expression '%c'.\n", op);
        return TYPE_UNKNOWN;
    }

    // If any operand is double, the resulting expression type is double
    if (v1->type == TYPE_DOUBLE || v2->type == TYPE_DOUBLE) {
        return TYPE_DOUBLE;
    }

    return TYPE_INT;
}

// Processing print() function call

bool check_and_process_print(SymTable *table, const char *var_name) {
    SymbolData *var = symtable_lookup_recursive(table, var_name);
    
    if (var == NULL) {
        
        fprintf(stderr, "Semantic Error: Attempt to print undeclared variable '%s'.\n", var_name);
        return false;
    }

    // Generate IFJcode26 instruction based on type
    if (var->type == TYPE_INT) {
        printf("WRITE int@%s\n", var->name);
    } else if (var->type == TYPE_DOUBLE) {
        printf("WRITE float@%s\n", var->name);
    } else if (var->type == TYPE_STRING) {
        printf("WRITE string@%s\n", var->name);
    }

    return true;
}