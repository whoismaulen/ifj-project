#ifndef SYMTABLE_H
#define SYMTABLE_H

#include <stdbool.h>

// Data types in the language
typedef enum {
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_BOOL,
    TYPE_UNKNOWN
} DataType;

// Symbol data
typedef struct symbol_data {
    char *name;
    DataType type;
    bool is_function;
} SymbolData;

// Opaque symbol table type
typedef struct symtable SymTable;

// Function prototypes
SymTable *symtable_init(SymTable *parent);
void symtable_free(SymTable *table);

bool symtable_insert(SymTable *table, const char *key, SymbolData *data);
SymbolData *symtable_lookup_recursive(SymTable *table, const char *key);

#endif