/*
    Project name: Implementation of the IFJ26 imperative language compiler
    File: symtable.c
    Description: Implementation of the symbol table using a binary search tree
    (BST) with scope management
    Author: Rachenko Dmytro (xrached00)
*/

#include "symtable.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct bst_node {
  char *key;
  SymbolData *data;
  struct bst_node *left;
  struct bst_node *right;
} BstNode;

struct symtable {
  BstNode *root;
  SymTable *parent;
};

// initialize symtable scope
SymTable *symtable_init(SymTable *parent) {
  SymTable *table = malloc(sizeof(SymTable));
  if (table == NULL) {
    return NULL;
  }
  table->root = NULL;
  table->parent = parent;
  return table;
}

static char *cpy_string(const char *s) {
  if (s == NULL)
    return NULL;
  size_t size = strlen(s) + 1;
  char *copy = malloc(size);
  if (copy != NULL) {
    memcpy(copy, s, size);
  }
  return copy;
}

// create new varible info data
SymbolData *symbol_data_create_var(const char *name, DataType type,
                                   bool is_mutable) {
  SymbolData *data = calloc(1, sizeof(SymbolData));
  if (data == NULL) {
    return NULL;
  }

  data->name = cpy_string(name);
  if (data->name == NULL) {
    free(data);
    return NULL;
  }
  data->type = type;
  data->is_function = false;
  data->is_mutable = is_mutable;
  return data;
}

// create new function details info
SymbolData *symbol_data_create_func(const char *name, DataType return_type,
                                    size_t param_count,
                                    const DataType *param_types) {
  SymbolData *data = calloc(1, sizeof(SymbolData));
  if (data == NULL) {
    return NULL;
  }

  data->name = cpy_string(name);
  if (data->name == NULL) {
    free(data);
    return NULL;
  }

  data->type = return_type;
  data->return_type = return_type;
  data->is_function = true;
  data->is_mutable = false;
  data->param_count = param_count;

  if (param_count > 0 && param_types != NULL) {
    data->param_types = malloc(param_count * sizeof(DataType));
    if (data->param_types == NULL) {
      free(data->name);
      free(data);
      return NULL;
    }
    memcpy(data->param_types, param_types, param_count * sizeof(DataType));
  }
  return data;
}

// free single data item
void symbol_data_free(SymbolData *data) {
  if (data == NULL)
    return;
  free(data->name);
  if (data->param_types != NULL) {
    free(data->param_types);
  }
  free(data);
}

// recursive clear helper
static void bst_free_recursive(BstNode *node) {
  if (node == NULL)
    return;
  bst_free_recursive(node->left);
  bst_free_recursive(node->right);

  free(node->key);
  symbol_data_free(node->data);
  free(node);
}

// destroy whole table
void symtable_free(SymTable *table) {
  if (table == NULL)
    return;
  bst_free_recursive(table->root);
  free(table);
}

// look up only in current level table
SymbolData *symtable_lookup_current(SymTable *table, const char *key) {
  if (table == NULL || key == NULL)
    return NULL;

  BstNode *cur = table->root;
  while (cur != NULL) {
    int cmp = strcmp(key, cur->key);
    if (cmp == 0) {
      return cur->data;
    } else if (cmp < 0) {
      cur = cur->left;
    } else {
      cur = cur->right;
    }
  }
  return NULL;
}

// recurse search variable up to roots
SymbolData *symtable_lookup_recursive(SymTable *table, const char *key) {
  SymTable *cur_tab = table;

  while (cur_tab != NULL) {
    SymbolData *found = symtable_lookup_current(cur_tab, key);
    if (found != NULL) {
      return found;
    }
    cur_tab = cur_tab->parent;
  }
  return NULL;
}

// helper node insert tree recursion
static BstNode *bst_insert_recursive(BstNode *node, const char *key,
                                     SymbolData *data, bool *succ) {
  if (node == NULL) {
    BstNode *new_node = malloc(sizeof(BstNode));
    if (new_node == NULL) {
      *succ = false;
      return NULL;
    }

    new_node->key = cpy_string(key);
    if (new_node->key == NULL) {
      free(new_node);
      *succ = false;
      return NULL;
    }

    new_node->data = data;
    new_node->left = NULL;
    new_node->right = NULL;
    *succ = true;
    return new_node;
  }

  int cmp = strcmp(key, node->key);
  if (cmp < 0) {
    node->left = bst_insert_recursive(node->left, key, data, succ);
  } else if (cmp > 0) {
    node->right = bst_insert_recursive(node->right, key, data, succ);
  } else {
    *succ = false;
  }
  return node;
}

// insert element to current table
bool symtable_insert(SymTable *table, const char *key, SymbolData *data) {
  if (table == NULL || key == NULL || data == NULL) {
    return false;
  }

  bool succ = false;
  table->root = bst_insert_recursive(table->root, key, data, &succ);
  return succ;
}
