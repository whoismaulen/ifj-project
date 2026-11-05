#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

/* Lexer */

typedef enum {
  TOKEN_VAR,
  TOKEN_INT,
  TOKEN_DOUBLE,
  TOKEN_ID,
  TOKEN_INT_LIT,
  TOKEN_DOUBLE_LIT,
  TOKEN_ASSIGN,
  TOKEN_PLUS,
  TOKEN_MINUS,
  TOKEN_MULTIPLY,
  TOKEN_DIVIDE,
  TOKEN_RNDBRKT_R,
  TOKEN_RNDBRKT_L,
  TOKEN_COLON
} TokenType;

typedef enum { STATE_START, STATE_NUMBER, STATE_WORD } MachineState;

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

/* parser */

/* expressions*/
typedef enum {
  VALUE_INT_LITERAL,
  VALUE_DOUBLE_LITERAL,
  VALUE_IDENTIFIER,
  VALUE_MATH
} ValueType;

typedef struct AstValue AstValue;

struct AstValue {
  ValueType type;

  char *data;

  // operators
  TokenType operator;
  AstValue *left;
  AstValue *right;
};

/* statements */
typedef enum {
  DECL_TYPE_INT,
  DECL_TYPE_DOUBLE,
  DECL_TYPE_NOT_SPECIFIED
} DeclaredType;

typedef struct {
  char *name;

  DeclaredType declared_type;
  AstValue *value;
} VariableDeclaration;

typedef struct {
  char *name;
  AstValue *value;
} Assignment;

typedef struct {
  AstValue *value;
} PrintStatement;

typedef enum {
  STATEMENT_VAR_DECLARATION,
  STATEMENT_ASSIGNMENT,
  STATEMENT_PRINT
} StatementType;

typedef struct {
  StatementType type;

  union {
    VariableDeclaration variable_declaration;
    Assignment assign;
    PrintStatement print;
  } structur;
} Statement;

/* Main tree*/
typedef struct {
  Statement *statements;
  size_t count;
  size_t capacity;
} OutputAST;

int parser(TokenList *tokens, OutputAST *ast);
void free_ast(OutputAST *ast);
void generate_code(OutputAST *ast);

#endif
