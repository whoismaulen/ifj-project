#ifndef SEMANTIC_H
#define SEMANTIC_H

#include <stdbool.h>
#include "common.h"

typedef enum {
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_STRING,
    TYPE_UNIT
} DataType;

int check_assignment(DataType variable_type, DataType expression_type, bool is_val);
int check_binary(DataType left, TokenType op, DataType right, DataType *result);
int semantic_analyze(const OutputAST *ast);

#endif
