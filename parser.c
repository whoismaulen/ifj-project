#include <stdlib.h>
#include <string.h>

#include "common.h"

char *copy_text(char *text) {
  char *copy = malloc(strlen(text) + 1);
  if (copy != NULL) {
    strcpy(copy, text);
  }
  return copy;
}

void free_value(AstValue *value) {
  if (value == NULL) {
    return;
  }

  free_value(value->left);
  free_value(value->right);
  free(value->data);
  free(value);
}

void free_ast(OutputAST *ast) {
  if (ast == NULL) {
    return;
  }

  for (size_t i = 0; i < ast->count; i++) {
    Statement *statement = &ast->statements[i];

    if (statement->type == STATEMENT_VAR_DECLARATION) {
      free(statement->structur.variable_declaration.name);
      free_value(statement->structur.variable_declaration.value);
    } else if (statement->type == STATEMENT_ASSIGNMENT) {
      free(statement->structur.assign.name);
      free_value(statement->structur.assign.value);
    } else {
      free_value(statement->structur.print.value);
    }
  }

  free(ast->statements);
  *ast = (OutputAST){0};
}

// Value from type and string
AstValue *form_value(ValueType type, char *text) {
  AstValue *value = calloc(1, sizeof(AstValue));
  if (value == NULL) {
    return NULL;
  }

  value->data = copy_text(text);
  if (value->data == NULL) {
    return NULL;
  }

  value->type = type;
  return value;
}

// Value from 2 values and a math operator
AstValue *form_math(TokenType op, AstValue *left, AstValue *right) {
  AstValue *value = calloc(1, sizeof(AstValue));
  if (value == NULL) {
    return NULL;
  }

  value->type = VALUE_MATH;
  value->operator = op;
  value->left = left;
  value->right = right;
  return value;
}

AstValue *form_expression(TokenList *tokens, size_t *pos, int min_priority) {
  if (tokens == NULL || pos == NULL || *pos >= tokens->count) {
    return NULL;
  }

  AstValue *left = NULL;
  Token *token = &tokens->items[*pos];

  switch (token->type) {
  case TOKEN_PLUS:
  case TOKEN_MINUS: {
    (*pos)++;

    AstValue *right = form_expression(tokens, pos, 3);
    if (right == NULL) {
      return NULL;
    }

    if (token->type == TOKEN_PLUS) {
      left = right;
    } else { // for minus forms 0 - value
      AstValue *zero = form_value(VALUE_INT_LITERAL, "0");
      if (zero == NULL) {
        return NULL;
      }

      left = form_math(TOKEN_MINUS, zero, right);
      if (left == NULL) {
        return NULL;
      }
    }
    break;
  }

  case TOKEN_INT_LIT:
    (*pos)++;
    left = form_value(VALUE_INT_LITERAL, token->lexeme);
    break;

  case TOKEN_DOUBLE_LIT:
    (*pos)++;
    left = form_value(VALUE_DOUBLE_LITERAL, token->lexeme);
    break;

  case TOKEN_ID:
    (*pos)++;
    left = form_value(VALUE_IDENTIFIER, token->lexeme);
    break;

  case TOKEN_RNDBRKT_L:
    (*pos)++;
    left = form_expression(tokens, pos, 1);

    if (left == NULL || *pos >= tokens->count ||
        tokens->items[*pos].type != TOKEN_RNDBRKT_R) {
      return NULL;
    }

    (*pos)++;
    break;

  default:
    return NULL;
  }

  if (left == NULL) {
    return NULL;
  }

  while (*pos < tokens->count) {
    TokenType op = tokens->items[*pos].type;
    int priority;

    if (tokens->items[*pos].type == TOKEN_PLUS ||
        tokens->items[*pos].type == TOKEN_MINUS) {
      priority = 1;
    } else if (op == TOKEN_MULTIPLY || op == TOKEN_DIVIDE) {
      priority = 2;
    } else {
      break;
    }

    if (priority < min_priority) {
      break;
    }

    (*pos)++;

    AstValue *right = form_expression(tokens, pos, priority + 1);
    if (right == NULL) {
      return NULL;
    }

    AstValue *combined = form_math(op, left, right);
    if (combined == NULL) {
      return NULL;
    }

    left = combined;
  }

  return left;
}

int parser(TokenList *tokens, OutputAST *ast) {
  if (tokens == NULL || ast == NULL) {
    return 1;
  }

  *ast = (OutputAST){0};
  size_t pos = 0;

  while (pos < tokens->count) {
    Statement statement = {0};

    if (tokens->items[pos].type == TOKEN_VAR) {
      statement.type = STATEMENT_VAR_DECLARATION;
      pos++;

      if (tokens->items[pos].type != TOKEN_ID) {
        return 1;
      }

      statement.structur.variable_declaration.name =
          copy_text(tokens->items[pos].lexeme);
      if (statement.structur.variable_declaration.name == NULL) {
        return 1;
      }
      pos++;

      if (tokens->items[pos].type == TOKEN_COLON) {
        pos++;
        if (tokens->items[pos].type == TOKEN_INT) {
          statement.structur.variable_declaration.declared_type = DECL_TYPE_INT;
        } else if (tokens->items[pos].type == TOKEN_DOUBLE) {
          statement.structur.variable_declaration.declared_type =
              DECL_TYPE_DOUBLE;
        }
        pos = pos + 2;
      } else if (tokens->items[pos].type == TOKEN_ASSIGN) {
        statement.structur.variable_declaration.declared_type =
            DECL_TYPE_NOT_SPECIFIED;
        pos++;
      } else {
        return 1;
      }

      statement.structur.variable_declaration.value =
          form_expression(tokens, &pos, 1);
      if (statement.structur.variable_declaration.value == NULL) {
        return 1;
      }

    } else if (tokens->items[pos].type == TOKEN_ID &&
               strcmp(tokens->items[pos].lexeme, "print") == 0 &&
               pos + 1 < tokens->count &&
               tokens->items[pos + 1].type == TOKEN_RNDBRKT_L) {
      statement.type = STATEMENT_PRINT;
      pos = pos + 2;

      statement.structur.print.value = form_expression(tokens, &pos, 1);
      if (statement.structur.print.value == NULL || pos >= tokens->count ||
          tokens->items[pos++].type != TOKEN_RNDBRKT_R) {
        return 1;
      }

    } else if (tokens->items[pos].type == TOKEN_ID && pos + 1 < tokens->count &&
               tokens->items[pos + 1].type == TOKEN_ASSIGN) {
      statement.type = STATEMENT_ASSIGNMENT;
      statement.structur.assign.name = copy_text(tokens->items[pos].lexeme);
      if (statement.structur.assign.name == NULL) {
        return 1;
      }

      pos = pos + 2;
      statement.structur.assign.value = form_expression(tokens, &pos, 1);
      if (statement.structur.assign.value == NULL) {
        return 1;
      }

    } else {
      return 1;
    }

    if (ast->count == ast->capacity) {
      size_t new_capacity;
      if (ast->capacity == 0) {
        new_capacity = 16;
      } else {
        new_capacity = ast->capacity * 2;
      }

      Statement *new_items =
          realloc(ast->statements, new_capacity * sizeof(Statement));

      if (new_items == NULL) {
        return 1;
      }
      
      ast->statements = new_items;
      ast->capacity = new_capacity;
    }

    ast->statements[ast->count++] = statement;
  }

  return 0;
}
