/*
    Project name: Implementation of a compiler for the imperative language IFJ26
    File: common.h
    Description: Common header file
    Author: Dmytro Yefimets (xyefimd00)
*/

#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

/* Lexer */

typedef enum {
  // Reserved words
  TOKEN_VAR,
  TOKEN_VAL,
  TOKEN_INT,
  TOKEN_DOUBLE,
  TOKEN_STRING,
  TOKEN_UNIT,
  TOKEN_WHILE,
  TOKEN_DO,
  TOKEN_IF,
  TOKEN_THEN,
  TOKEN_ELSE,
  TOKEN_DEF,
  TOKEN_RETURN,

  // ID
  TOKEN_ID,

  // Literals
  TOKEN_INT_LIT,
  TOKEN_DOUBLE_LIT,
  TOKEN_STRING_LIT,

  // Math operators
  TOKEN_ASSIGN,
  TOKEN_PLUS,
  TOKEN_MINUS,
  TOKEN_MULTIPLY,
  TOKEN_DIVIDE,

  // Logical operators
  TOKEN_EQUALS,
  TOKEN_NOT_EQUALS,
  TOKEN_MORE_THAN,
  TOKEN_LESS_THAN,
  TOKEN_MORE_OR_EQUALS,
  TOKEN_LESS_OR_EQUALS,

  // Formatting
  TOKEN_NEWLINE,
  TOKEN_OFFSET_INCREASE,
  TOKEN_OFFSET_DECREASE,

  // Other characters
  TOKEN_RNDBRKT_R,
  TOKEN_RNDBRKT_L,
  TOKEN_COLON,
  TOKEN_SEMICOLON,
  TOKEN_COMMA,
  TOKEN_AT
} TokenType;

typedef struct {
  TokenType type;
  char *lexeme;
} Token;

typedef struct {
  Token *items;
  size_t count;
  size_t capacity;
} TokenList;

int lexer(TokenList *list, const char *input);
void print_list(const TokenList *list);
void free_memory(TokenList *list);

/* Parser */

// Expressions
typedef enum {
  VALUE_INT_LITERAL,
  VALUE_DOUBLE_LITERAL,
  VALUE_STRING_LITERAL,
  VALUE_UNIT_LITERAL,
  VALUE_IDENTIFIER,
  VALUE_MATH,
  VALUE_LOGIC,
  VALUE_FUNCTION_CALL
} ValueType;

typedef struct AstValue AstValue;
typedef struct FunctionCall FunctionCall;

struct AstValue {
  ValueType type;

  // Used only for literals and IDs
  char *data;

  // Used only when ValueType in VALUE_MATH or VALUE_LOGIC
  TokenType operator;
  AstValue *left;
  AstValue *right;

  // Used when value is a function call
  FunctionCall *function_call;
};

// Statements
typedef enum {
  DECL_TYPE_INT,
  DECL_TYPE_DOUBLE,
  DECL_TYPE_STRING,
  DECL_TYPE_UNIT,
  DECL_TYPE_NOT_SPECIFIED
} DeclaredType;

typedef enum {
  CHANGEABLE,  // var
  UNCHANGEABLE // val
} IsChangeable;

typedef struct {
  char *name;

  DeclaredType declared_type;
  AstValue *value;
  IsChangeable is_changeable;
} Declaration;

typedef struct {
  char *name;
  AstValue *value;
} Assignment;

typedef struct Statement Statement;

// Used for both blocks of code and a whole AST
typedef struct {
  Statement *statements;
  size_t count;
  size_t capacity;
} StatementsSequence;

typedef struct {
  AstValue *condition;
  StatementsSequence body;
} WhileStatement;

typedef struct {
  AstValue *condition;
  StatementsSequence if_body;
  StatementsSequence else_body;
} IfElseStatement;

typedef struct {
  char *name;
  DeclaredType type;
} FunctionParameter;

typedef struct {
  FunctionParameter *items;
  size_t count;
  size_t capacity;
} ParameterList;

typedef enum { MAIN, NOT_MAIN } IsMain;

typedef struct {
  char *name;
  IsMain is_main;
  ParameterList parameters;
  DeclaredType return_type;
  StatementsSequence body;
} FunctionDefinition;

typedef struct {
  AstValue **items;
  size_t count;
  size_t capacity;
} ArgumentList;

struct FunctionCall {
  char *name;
  ArgumentList arguments;
};

typedef struct {
  AstValue *value;
} ReturnStatement;

typedef enum {
  STATEMENT_DECLARATION,
  STATEMENT_ASSIGNMENT,
  STATEMENT_WHILE,
  STATEMENT_IF_ELSE,
  STATEMENT_FUNCTION_DEFINITION,
  STATEMENT_FUNCTION_CALL,
  STATEMENT_RETURN
} StatementType;

struct Statement {
  StatementType type;

  union {
    Declaration declaration;
    Assignment assign;
    WhileStatement while_loop;
    IfElseStatement if_else;
    FunctionDefinition function_definition;
    FunctionCall function_call;
    ReturnStatement function_return;
  } structur;
};

int parser(TokenList *tokens, StatementsSequence *ast);
void free_ast(StatementsSequence *ast);

/* Code generator*/
void generate_code(StatementsSequence *ast);

#endif
