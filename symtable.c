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

static char *cpy_string(const char *s) {
    size_t size = strlen(s) + 1;
    char *copy = malloc(size);

    if (copy != NULL) {
        memcpy(copy, s, size);
    }

    return copy;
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
        
        new_node->key = cpy_string(key);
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
