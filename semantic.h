/*
    Project: Implementation of the IFJ26 imperative language compiler
    File: semantic.h
    Description: Semantic analyzer interface and declarations
    Author: Polina Datsyk (xdatsyp00)
*/

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "common.h"
#include "symtable.h"
#include <stdbool.h>

int check_assignment(DataType variable_type, DataType expression_type,
                     bool is_val);
int check_binary(DataType left, TokenType op, DataType right, DataType *result);
int semantic_analyze(const StatementsSequence *ast);

#endif
