/*
    Project name: Implementation of the IFJ26 imperative language compiler
    File: symtable.h
    Description: Interface for the symbol table (binary search tree)
    Author: Rachenko Dmytro (xrached00)
*/

#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>
#include <stddef.h>

// datatype enum for language
typedef enum {
  TYPE_INT,
  TYPE_DOUBLE,
  TYPE_STRING,
  TYPE_BOOL,
  TYPE_UNIT,
  TYPE_UNKNOWN
} DataType;

// symbol structural info
typedef struct symbol_data {
  char *name;
  DataType type;
  bool is_function;
  bool is_mutable; // flag for var or val

  DataType return_type;
  size_t param_count;
  DataType *param_types;
} SymbolData;

typedef struct symtable SymTable;

// functions proto
SymTable *symtable_init(SymTable *parent);
void symtable_free(SymTable *table);

SymbolData *symbol_data_create_var(const char *name, DataType type,
                                   bool is_mutable);
SymbolData *symbol_data_create_func(const char *name, DataType return_type,
                                    size_t param_count,
                                    const DataType *param_types);
void symbol_data_free(SymbolData *data);

bool symtable_insert(SymTable *table, const char *key, SymbolData *data);
SymbolData *symtable_lookup_current(SymTable *table, const char *key);
SymbolData *symtable_lookup_recursive(SymTable *table, const char *key);

#endif
