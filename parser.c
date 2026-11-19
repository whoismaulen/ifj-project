#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "common.h"


//HELPERS

typedef struct {
  TokenList *tokens;
  size_t pos;
} TokensPointer;

char *copy_text(char *text) {
  char *copy = malloc(strlen(text) + 1);
  if (copy != NULL) {
    strcpy(copy, text);
  }
  return copy;
}

// returns token type in a simple syntax
TokenType get_ttype(TokensPointer *p) {
  return p->tokens->items[p->pos].type;
}

// quick check if token type matches what's excpected, includes one position shift
// usually used to just check pressence of a token like = in declaration 
int token_type_check(TokensPointer *p, TokenType type) {
  if (get_ttype(p) != type) {
    return 0;
  }
  p->pos++;
  return 1;
}

// TokenType enum to DeclaredType enum
DeclaredType convert_declared_type(TokenType type) {
  switch (type) {
    case TOKEN_INT:
      return DECL_TYPE_INT;
    case TOKEN_DOUBLE:
      return DECL_TYPE_DOUBLE;
    case TOKEN_STRING:
      return DECL_TYPE_STRING;
    case TOKEN_UNIT:
      return DECL_TYPE_UNIT;
    default:
      return DECL_TYPE_NOT_SPECIFIED;
  }
}


//Frees helpers
void free_function_call(FunctionCall *call);

void free_value(AstValue *value) {
  if (value == NULL) {
    return;
  }
  free(value->data);
  free_function_call(value->function_call);
  free_value(value->left);
  free_value(value->right);
  free(value);
}


void free_function_call_contents(FunctionCall *call) {
  if (call == NULL) {
    return;
  }
  free(call->name);

  for (size_t i = 0; i < call->arguments.count; i++) {
    free_value(call->arguments.items[i]);
  }
  free(call->arguments.items);
}

void free_function_call(FunctionCall *call) {
  if (call == NULL) {
    return;
  }

  free_function_call_contents(call);
  free(call);
}


void free_statement(Statement *statement) {

  switch (statement->type) {
    case STATEMENT_DECLARATION:
      free(statement->structur.declaration.name);
      free_value(statement->structur.declaration.value);
      break;

    case STATEMENT_ASSIGNMENT:
      free(statement->structur.assign.name);
      free_value(statement->structur.assign.value);
      break;

    case STATEMENT_WHILE:
      free_value(statement->structur.while_loop.condition);
      free_ast(&statement->structur.while_loop.body);
      break;

    case STATEMENT_IF_ELSE:
      free_value(statement->structur.if_else.condition);
      free_ast(&statement->structur.if_else.if_body);
      free_ast(&statement->structur.if_else.else_body);
      break;

    case STATEMENT_FUNCTION_DEFINITION:
      FunctionDefinition *function = &statement->structur.function_definition;
      free(function->name);

      for (size_t i = 0; i < function->parameters.count; i++) {
        free(function->parameters.items[i].name);
      }
      free(function->parameters.items);
      free_ast(&function->body);

      break;

    case STATEMENT_FUNCTION_CALL:
      free_function_call_contents(&statement->structur.function_call);
      break;

    case STATEMENT_RETURN:
      free_value(statement->structur.function_return.value);
      break;

    default:
      break;
  }
}

void free_ast(StatementsSequence *ast) {
  if (ast == NULL) {
    return;
  }

  for (size_t i = 0; i < ast->count; i++) {
    free_statement(&ast->statements[i]);
  }

  free(ast->statements);
  *ast = (StatementsSequence){0};
}



//3 similar adders/expanders
int add_argument(ArgumentList *arguments, AstValue *value) {

  if (arguments->count == arguments->capacity) {
      size_t new_capacity;
      if (arguments->capacity == 0) {
        new_capacity = 16;
      } else {
        new_capacity = arguments->capacity * 2;
      }

      AstValue **new_items =
          realloc(arguments->items, new_capacity * sizeof(*new_items));

      if (new_items == NULL) {
        return 0;
      }
      
      arguments->items = new_items;
      arguments->capacity = new_capacity;
  }
  arguments->items[arguments->count++] = value;
  return 1;
}

int add_parameter(ParameterList *parameters,
                            FunctionParameter parameter) {

    if (parameters->count == parameters->capacity) {
      size_t new_capacity;
      if (parameters->capacity == 0) {
        new_capacity = 16;
      } else {
        new_capacity = parameters->capacity * 2;
      }

      FunctionParameter *new_items =
          realloc(parameters->items, new_capacity * sizeof(*new_items));

      if (new_items == NULL) {
        return 0;
      }
      
      parameters->items = new_items;
      parameters->capacity = new_capacity;
    }
  parameters->items[parameters->count++] = parameter;
  return 1;
}

int add_statement(StatementsSequence *ast, Statement statement) {

    if (ast->count == ast->capacity) {
      size_t new_capacity;
      if (ast->capacity == 0) {
        new_capacity = 16;
      } else {
        new_capacity = ast->capacity * 2;
      }

      Statement *new_items =
          realloc(ast->statements, new_capacity * sizeof(*new_items));

      if (new_items == NULL) {
        free_statement(&statement);
        return 0;
      }
      
      ast->statements = new_items;
      ast->capacity = new_capacity;
    }
    ast->statements[ast->count++] = statement;
  return 1;
}



//EXPRESSIONS



AstValue *parse_expression(TokensPointer *p);
int parse_offseted_block(TokensPointer *p, StatementsSequence *body, int allow_empty);

// defined here since is used as an expression
bool parse_function_call(TokensPointer *p, FunctionCall *call) {
  if (get_ttype(p) != TOKEN_ID) {
    return false;
  }

  call->name = copy_text(p->tokens->items[p->pos++].lexeme);
  if (call->name == NULL || !token_type_check(p, TOKEN_RNDBRKT_L)) {
    free_function_call_contents(call);
    *call = (FunctionCall){0};
    return false;
  }

  if (get_ttype(p) != TOKEN_RNDBRKT_R) {
      AstValue *argument = parse_expression(p);
      if (argument == NULL) {
        free_function_call_contents(call);
        *call = (FunctionCall){0};
        return false;
      }
      if (!add_argument(&call->arguments, argument)) {
        free_value(argument);
        free_function_call_contents(call);
        *call = (FunctionCall){0};
        return false;
      }

    while (token_type_check(p, TOKEN_COMMA)) {
      AstValue *argument = parse_expression(p);
      if (argument == NULL) {
        free_function_call_contents(call);
        *call = (FunctionCall){0};
        return false;
      }
      if (!add_argument(&call->arguments, argument)) {
        free_value(argument);
        free_function_call_contents(call);
        *call = (FunctionCall){0};
        return false;
      }
    }
  }

  if (!token_type_check(p, TOKEN_RNDBRKT_R)) { 
    free_function_call_contents(call);
    *call = (FunctionCall){0};
    return false;
  }
  return true;
}



// numbers in multiple comments below are priority from the task

typedef enum {
  PS_UNARY,    // 1
  PS_MUL,      // 2
  PS_ADD,      // 3
  PS_REL,      // 4
  PS_EQ,       // 5
  PS_LPAR,     // (
  PS_RPAR,     // )
  PS_OPERAND,  // i
  PS_END,      // $
  PS_INVALID   // operator in a place where operand is expected 
} PrecSymbol;


// precedence table

typedef enum {
  PR_ERR,  // syntax error
  PR_LT,   // less than
  PR_EQ,   // equals
  PR_GT,   // greater than
  PR_ACC   // accept
} PrecRelation;

// rows mean terminal on top of the stack, columns input terminal
PrecRelation prec_table[9][9] = {
  //  1     2     3     4      5    (     )     i     $
  { PR_LT,  PR_GT, PR_GT, PR_GT, PR_GT, PR_LT, PR_GT, PR_LT, PR_GT  },// 1
  { PR_LT,  PR_GT, PR_GT, PR_GT, PR_GT, PR_LT, PR_GT, PR_LT, PR_GT  },// 2
  { PR_LT,  PR_LT, PR_GT, PR_GT, PR_GT, PR_LT, PR_GT, PR_LT, PR_GT  },// 3
  { PR_LT,  PR_LT, PR_LT, PR_ERR,PR_GT, PR_LT, PR_GT, PR_LT, PR_GT  },// 4
  { PR_LT,  PR_LT, PR_LT, PR_LT, PR_ERR,PR_LT, PR_GT, PR_LT, PR_GT  },// 5
  { PR_LT,  PR_LT, PR_LT, PR_LT, PR_LT, PR_LT, PR_EQ, PR_LT, PR_ERR },// (
  { PR_ERR, PR_GT, PR_GT, PR_GT, PR_GT, PR_ERR,PR_GT, PR_ERR,PR_GT  },// )
  { PR_ERR, PR_GT, PR_GT, PR_GT, PR_GT, PR_ERR,PR_GT, PR_ERR,PR_GT  },// i
  { PR_LT,  PR_LT, PR_LT, PR_LT, PR_LT, PR_LT, PR_ERR,PR_LT, PR_ACC  }// $
};




// Stack and its items

typedef enum {
  ITEM_TERMINAL,
  ITEM_NONTERMINAL
} ItemKind;

typedef struct {
  ItemKind kind;
  PrecSymbol sym;
  TokenType op;
  AstValue *value;
} ExprItem;

typedef struct {
  ExprItem *items;
  size_t count;
  size_t capacity;
} ExprStack;


void expr_stack_free(ExprStack *st) {
  for (size_t i = 0; i < st->count; i++) {
    free_value(st->items[i].value);
  }

  free(st->items);
  *st = (ExprStack){0};
}

bool expr_stack_push(ExprStack *st, ExprItem item) {

  if (st->count == st->capacity) {
    size_t new_capacity;
    if (st->capacity == 0) {
      new_capacity = 16;
    } else {
      new_capacity = st->capacity * 2;
    }

    ExprItem *new_items =
          realloc(st->items, new_capacity * sizeof(*new_items));

    if (new_items == NULL) {
      return false;
    }
      
    st->items = new_items;
    st->capacity = new_capacity;
  }
  st->items[st->count++] = item;
  return true;

}


PrecSymbol expr_stack_top_terminal(ExprStack *st) {
  for (size_t i = st->count; i > 0; i--) {
    if (st->items[i - 1].kind == ITEM_TERMINAL) {
      return st->items[i - 1].sym;
    }
  }

  return PS_END;
}

PrecSymbol classify_token(TokensPointer *p, bool is_prev_operand,
                                 int depth) {
  switch (get_ttype(p)) {
    case TOKEN_INT_LIT:
    case TOKEN_DOUBLE_LIT:
    case TOKEN_STRING_LIT:
    case TOKEN_ID:
      if (is_prev_operand)
      {
        return PS_END;
      } else {
        return PS_OPERAND;
      }
      
    case TOKEN_RNDBRKT_L:
      if (is_prev_operand)
      {
        return PS_END;
      } else {
        return PS_LPAR;
      }

    case TOKEN_RNDBRKT_R:
      if (depth > 0)
      {
        return PS_RPAR;
      } else {
        return PS_END;
      }

    case TOKEN_PLUS:
    case TOKEN_MINUS:
      if (is_prev_operand)
      {
        return PS_ADD;
      } else {
        return PS_UNARY;
      }

    case TOKEN_MULTIPLY:
    case TOKEN_DIVIDE:
      if (is_prev_operand)
      {
        return PS_MUL;
      } else {
        return PS_INVALID;
      }

    case TOKEN_LESS_THAN:
    case TOKEN_LESS_OR_EQUALS:
    case TOKEN_MORE_THAN:
    case TOKEN_MORE_OR_EQUALS:
      if (is_prev_operand)
      {
        return PS_REL;
      } else {
        return PS_INVALID;
      }

    case TOKEN_EQUALS:
    case TOKEN_NOT_EQUALS:
      if (is_prev_operand)
      {
        return PS_EQ;
      } else {
        return PS_INVALID;
      }
      
    default:
      return PS_END;
  }
}

AstValue *form_operator_value(ValueType type, TokenType op,
                                   AstValue *left, AstValue *right) {
  AstValue *node = calloc(1, sizeof(*node));
  if (node == NULL) {
    free_value(left);
    free_value(right);
    return NULL;
  }
  
  node->type = type;
  node->operator = op;
  node->left = left;
  node->right = right;
  return node;
}

AstValue *form_value(TokensPointer *p) {
  TokenType type = get_ttype(p);

  if (type == TOKEN_ID && p->pos + 1 < p->tokens->count &&
      p->tokens->items[p->pos + 1].type == TOKEN_RNDBRKT_L) {
    FunctionCall *call = calloc(1, sizeof(*call));
    if (call == NULL) {
      return NULL;
    }

    if (!parse_function_call(p, call)) {
      free(call);
      return NULL;
    }

    AstValue *value = calloc(1, sizeof(*value));
    if (value == NULL) {
      free_function_call(call);
      return NULL;
    }

    value->type = VALUE_FUNCTION_CALL;
    value->function_call = call;
    return value;
  }

  ValueType value_type;
  switch (type) {
    case TOKEN_INT_LIT:
      value_type = VALUE_INT_LITERAL;
      break;

    case TOKEN_DOUBLE_LIT:
      value_type = VALUE_DOUBLE_LITERAL;
      break;

    case TOKEN_STRING_LIT:
      value_type = VALUE_STRING_LITERAL;
      break;

    case TOKEN_ID:
      value_type = VALUE_IDENTIFIER;
      break;

    default:
      return NULL;
  }

  char *data = copy_text(p->tokens->items[p->pos++].lexeme);
  if (data == NULL) {
    return NULL;
  }

  AstValue *value = calloc(1, sizeof(*value));
  if (value == NULL) {
    free(data);
    return NULL;
  }
  value->type = value_type;
  value->data = data;
  return value;
}

bool expr_shift(TokensPointer *p, ExprStack *st, PrecSymbol sym) {
  ExprItem item;
  
  item.kind = ITEM_TERMINAL;
  item.sym = sym;
  item.op = get_ttype(p);
  item.value = NULL;

  if (sym == PS_OPERAND) {
    item.value = form_value(p);
    if (item.value == NULL) {
      return false;
    }
    if (!expr_stack_push(st, item)) {
      free_value(item.value);
      return false;
    }

    return true;
  }

  if (!expr_stack_push(st, item)) {
    return false;
  }
  p->pos++;
  return true;
}

bool expr_reduce(ExprStack *st) {
  size_t right = st->count;

  while (right > 0 &&
         st->items[right - 1].kind != ITEM_TERMINAL) {
    right--;
  }

  if (right == 0) {
    return false;
  }

  right--;

  size_t start = 0;
  bool found_boundary = false;

  while (1) {
    size_t left = right;

    while (left > 0 &&
           st->items[left - 1].kind != ITEM_TERMINAL) {
      left--;
    }

    if (left == 0) {
      if (prec_table[PS_END][st->items[right].sym] == PR_LT) {
        start = 0;
        found_boundary = true;
      }
      break;
    }

    left--;

    PrecRelation relation =
        prec_table[st->items[left].sym][st->items[right].sym];

    if (relation == PR_LT) {
      start = left + 1;
      found_boundary = true;
      break;
    }

    if (relation == PR_ERR) {
      return false;
    }

    right = left;
  }

  if (!found_boundary) {
    return false;
  }

  ExprItem *h = &st->items[start];
  size_t len = st->count - start;
  AstValue *result = NULL;

  if (len == 1 &&
      h[0].kind == ITEM_TERMINAL &&
      h[0].sym == PS_OPERAND) {
    result = h[0].value;

  } else if (len == 2 &&
             h[0].kind == ITEM_TERMINAL &&
             h[0].sym == PS_UNARY &&
             h[1].kind == ITEM_NONTERMINAL) {

    result = form_operator_value(
        VALUE_MATH, h[0].op, NULL, h[1].value);

  } else if (len == 3 &&
             h[0].kind == ITEM_NONTERMINAL &&
             h[1].kind == ITEM_TERMINAL &&
             h[2].kind == ITEM_NONTERMINAL &&
             (h[1].sym == PS_MUL ||
              h[1].sym == PS_ADD ||
              h[1].sym == PS_REL ||
              h[1].sym == PS_EQ)) {
    ValueType type;            
    if (h[1].sym == PS_REL || h[1].sym == PS_EQ) {
      type = VALUE_LOGIC;
    } else {
      type = VALUE_MATH;
    }

    result = form_operator_value(
        type, h[1].op, h[0].value, h[2].value);

  } else if (len == 3 &&
             h[0].kind == ITEM_TERMINAL &&
             h[0].sym == PS_LPAR &&
             h[1].kind == ITEM_NONTERMINAL &&
             h[2].kind == ITEM_TERMINAL &&
             h[2].sym == PS_RPAR) {

    result = h[1].value;

  } else {
    return false;
  }

  st->count = start;

  if (result == NULL) {
    return false;
  }

  ExprItem nonterminal = {
      ITEM_NONTERMINAL, PS_END, 0, result
  };

  if (!expr_stack_push(st, nonterminal)) {
    free_value(result);
    return false;
  }

  return true;
}



AstValue *parse_expression(TokensPointer *p) {
  ExprStack st = {0};
  AstValue *result = NULL;
  bool is_prev_operand = false;
  int depth = 0;

  while (true) {
    PrecSymbol input = classify_token(p, is_prev_operand, depth);
    if (input == PS_INVALID) {
      break;
    }

    PrecSymbol top = expr_stack_top_terminal(&st);
    PrecRelation relation = prec_table[top][input];

    if (relation == PR_LT) {
      if (!expr_shift(p, &st, input)) {
        break;
      }
    } else if (relation == PR_EQ) {
      if (!expr_shift(p, &st, input)) {
        break;
      }
    } else if (relation == PR_GT) {
      if (!expr_reduce(&st)) {
        break;
      }

      continue;
    } else if (relation == PR_ACC) {
      if (st.count == 1 && st.items[0].kind == ITEM_NONTERMINAL) {
        result = st.items[0].value;
        st.count = 0;
      }

      break;
    } else {
      break;
    }

    if (input == PS_LPAR) {
      depth++;
    } else if (input == PS_RPAR) {
      depth--;
    }

    if (input == PS_OPERAND || input == PS_RPAR)
    {
      is_prev_operand = true;
    } else {
      is_prev_operand = false;
    }
    
  }

  
  expr_stack_free(&st);
  return result;
}




//STATEMENTS

bool parse_declaration(TokensPointer *p, Statement *statement) {
  
  IsChangeable is_changeable;
  if (get_ttype(p) == TOKEN_VAR)
  {
    is_changeable = CHANGEABLE;
  } else if (get_ttype(p) == TOKEN_VAL) {
    is_changeable = UNCHANGEABLE;
  }

  p->pos++;

  if (get_ttype(p) != TOKEN_ID) {
    return false;
  }

  char *name = copy_text(p->tokens->items[p->pos].lexeme);
  if (name == NULL) {
    return false;
  }

  p->pos++;

  DeclaredType declared_type = DECL_TYPE_NOT_SPECIFIED;

  if (token_type_check(p, TOKEN_COLON)) {
    declared_type = convert_declared_type(get_ttype(p));
    if (declared_type == DECL_TYPE_NOT_SPECIFIED) {
      free(name);
      return false;
    }
    p->pos++;
  }

  if (!token_type_check(p, TOKEN_ASSIGN)) {
    free(name);
    return false;
  }

  AstValue *value = parse_expression(p);
  if (value == NULL) {
    free(name);
    return false;
  }

  statement->type = STATEMENT_DECLARATION;
  statement->structur.declaration.name = name;
  statement->structur.declaration.declared_type = declared_type;
  statement->structur.declaration.value = value;
  statement->structur.declaration.is_changeable = is_changeable;

  return true;
}

bool parse_assignment(TokensPointer *p, Statement *statement) {

  char *name = copy_text(p->tokens->items[p->pos].lexeme);
  if (name == NULL) {
    return false;
  }
  p->pos++;

  if (!token_type_check(p, TOKEN_ASSIGN)) {
    free(name);
    return false;
  }

  AstValue *value = parse_expression(p);
  if (value == NULL) {
    free(name);
    return false;
  }

  statement->type = STATEMENT_ASSIGNMENT;
  statement->structur.assign.name = name;
  statement->structur.assign.value = value;
  return true;
}

bool parse_function_call_statement(TokensPointer *p, Statement *statement) {
  FunctionCall call = {0};
  if (!parse_function_call(p, &call)) {
    return false;
  }
  statement->type = STATEMENT_FUNCTION_CALL;
  statement->structur.function_call = call;
  return true;
}

// helper used only for the following function
void free_function_definition(FunctionDefinition *function) {

  free(function->name);

  for (size_t i = 0; i < function->parameters.count; i++) {
    free(function->parameters.items[i].name);
  }

  free(function->parameters.items);
  free_ast(&function->body);
}

bool parse_function_definition(TokensPointer *p, Statement *statement,
                                     IsMain is_main) {
  if (!token_type_check(p, TOKEN_DEF)) {
    return false;
  }

  if (get_ttype(p) != TOKEN_ID) {
    return false;
  }

  FunctionDefinition function = {0};
  function.is_main = is_main;
  function.return_type = DECL_TYPE_NOT_SPECIFIED;
  function.name = copy_text(p->tokens->items[p->pos++].lexeme);
  if (function.name == NULL) {
    free_function_definition(&function);
    return false;
  }

  if (!token_type_check(p, TOKEN_RNDBRKT_L)) {
    free_function_definition(&function);
    return false;
  }

  if (get_ttype(p) != TOKEN_RNDBRKT_R) {
      if (get_ttype(p) != TOKEN_ID) {
        free_function_definition(&function);
        return false;
      }

      FunctionParameter parameter = {0};
      parameter.name = copy_text(p->tokens->items[p->pos].lexeme);
      p->pos++;
      if (parameter.name == NULL || !token_type_check(p, TOKEN_COLON)) {
        free(parameter.name);
        free_function_definition(&function);
        return false;
      }

      parameter.type = convert_declared_type(get_ttype(p));
      if (parameter.type == DECL_TYPE_NOT_SPECIFIED) {
        free(parameter.name);
        free_function_definition(&function);
        return false;
      }

      p->pos++;
      if (!add_parameter(&function.parameters, parameter)) {
        free(parameter.name);
        free_function_definition(&function);
        return false;
      }
    
    while (token_type_check(p, TOKEN_COMMA)) {
      if (get_ttype(p) != TOKEN_ID) {
        free_function_definition(&function);
        return false;
      }

      FunctionParameter parameter = {0};
      parameter.name = copy_text(p->tokens->items[p->pos].lexeme);
      p->pos++;
      if (parameter.name == NULL || !token_type_check(p, TOKEN_COLON)) {
        free(parameter.name);
        free_function_definition(&function);
        return false;
      }

      parameter.type = convert_declared_type(get_ttype(p));
      if (parameter.type == DECL_TYPE_NOT_SPECIFIED) {
        free(parameter.name);
        free_function_definition(&function);
        return false;
      }

      p->pos++;
      if (!add_parameter(&function.parameters, parameter)) {
        free(parameter.name);
        free_function_definition(&function);
        return false;
      }
    }
  }

  if (!token_type_check(p, TOKEN_RNDBRKT_R)) {
    free_function_definition(&function);
    return false;
  }

  if (token_type_check(p, TOKEN_COLON)) {
    function.return_type = convert_declared_type(get_ttype(p));

    if (function.return_type == DECL_TYPE_NOT_SPECIFIED) {
      free_function_definition(&function);
      return false;
    }
    p->pos++;
  }

  if (!token_type_check(p, TOKEN_ASSIGN)) {
    free_function_definition(&function);
    return false;
  }

  if (!parse_offseted_block(p, &function.body, 0)) {
    free_function_definition(&function);
    return false;
  }

  statement->type = STATEMENT_FUNCTION_DEFINITION;
  statement->structur.function_definition = function;

  return true;
}

bool parse_return(TokensPointer *p, Statement *statement) {
  p->pos++;

  ReturnStatement result = {0};
  TokenType next = get_ttype(p);
  if (next != TOKEN_NEWLINE && next != TOKEN_OFFSET_DECREASE && p->pos < p->tokens->count) {
    result.value = parse_expression(p);
    if (result.value == NULL) {
      return false;
    }
  }
  statement->type = STATEMENT_RETURN;
  statement->structur.function_return = result;
  return true;
}

bool parse_block(TokensPointer *p, StatementsSequence *block);

// allow_empty for situations like block after else
int parse_offseted_block(TokensPointer *p, StatementsSequence *body,
                               int allow_empty) {
  while (get_ttype(p) == TOKEN_NEWLINE) {
    p->pos++;
  }

  if (get_ttype(p) != TOKEN_OFFSET_INCREASE) {
    return allow_empty;
  }

  p->pos++;
  if (!parse_block(p, body)) {
    return 0;
  }

  if (get_ttype(p) != TOKEN_OFFSET_DECREASE) {
    return p->pos >= p->tokens->count;
  }
  p->pos++;
  return 1;
}

bool parse_if(TokensPointer *p, Statement *statement) {
  p->pos++;
  

  AstValue *condition = parse_expression(p);
  if (condition == NULL || !token_type_check(p, TOKEN_THEN)) {
    free_value(condition);
    return false;
  }

  IfElseStatement if_else = {0};
  if_else.condition = condition;

  if (!parse_offseted_block(p, &if_else.if_body, 0)) {
    free_value(if_else.condition);
    free_ast(&if_else.if_body);
    return false;
  }

  while (get_ttype(p) == TOKEN_NEWLINE) {
    p->pos++;
  }
  if (!token_type_check(p, TOKEN_ELSE)) {
    free_value(if_else.condition);
    free_ast(&if_else.if_body);
    return false;
  }

  if (!parse_offseted_block(p, &if_else.else_body, 1)) {
    free_value(if_else.condition);
    free_ast(&if_else.if_body);
    free_ast(&if_else.else_body);
    return false;
  }

  statement->type = STATEMENT_IF_ELSE;
  statement->structur.if_else = if_else;
  return true;
}

bool parse_while(TokensPointer *p, Statement *statement) {
  p->pos++;

  AstValue *condition = parse_expression(p);
  if (condition == NULL || !token_type_check(p, TOKEN_DO)) {
    free_value(condition);
    return false;
  }

  WhileStatement whiledo = {0};
  whiledo.condition = condition;

  if (!parse_offseted_block(p, &whiledo.body, 0)) {
    free_value(whiledo.condition);
    free_ast(&whiledo.body);
    return false;
  }

  statement->type = STATEMENT_WHILE;
  statement->structur.while_loop = whiledo;
  return true;
}

// is actually used only for the whole program, while etc. use parse_offseted_block
// extended function
bool parse_block(TokensPointer *p, StatementsSequence *block) {
  while (p->pos < p->tokens->count) {

    while (get_ttype(p) == TOKEN_NEWLINE) {
      p->pos++;
    }

    TokenType type = get_ttype(p);
    if (type == TOKEN_OFFSET_DECREASE) {
      return true;
    }
    if (type == TOKEN_OFFSET_INCREASE) {
      return false;
    }

    Statement statement = {0};
    bool parsed = false;

    bool blocked_statement = false;
    if (type == TOKEN_IF || type == TOKEN_WHILE || type == TOKEN_DEF || type == TOKEN_AT) {
      blocked_statement = true;
    }


    switch (type) {
      case TOKEN_VAR:
        parsed = parse_declaration(p, &statement);
        break;

      case TOKEN_VAL:
        parsed = parse_declaration(p, &statement);
        break;

      case TOKEN_ID:
        if (p->pos + 1 < p->tokens->count &&
            p->tokens->items[p->pos + 1].type == TOKEN_RNDBRKT_L) {
          parsed = parse_function_call_statement(p, &statement);
        } else {
          parsed = parse_assignment(p, &statement);
        }
        break;

      case TOKEN_IF:
        parsed = parse_if(p, &statement);
        break;

      case TOKEN_WHILE:
        parsed = parse_while(p, &statement);
        break;

      case TOKEN_DEF:
        parsed = parse_function_definition(p, &statement, NOT_MAIN);
        break;

      case TOKEN_AT:
        p->pos++;
        if (get_ttype(p) != TOKEN_ID ||
            strcmp(p->tokens->items[p->pos].lexeme, "main") != 0) {
          parsed = false;
          break;
        }
        p->pos++;

        while (get_ttype(p) == TOKEN_NEWLINE) {
          p->pos++;
        }

        parsed = parse_function_definition(p, &statement, MAIN);
        break;

      case TOKEN_RETURN:
        parsed = parse_return(p, &statement);
        break;

      default:
        parsed = false;
        break;
    }

    type = get_ttype(p);
    if (!parsed ||
        (!blocked_statement && p->pos < p->tokens->count &&
         type != TOKEN_NEWLINE &&
         type != TOKEN_OFFSET_DECREASE)) {
      free_statement(&statement);
      return false;
    }

    if (!add_statement(block, statement)) {
      return false;
    }
  }

  return true;
}

int parser(TokenList *tokens, StatementsSequence *ast) {
  if (tokens == NULL || ast == NULL) {
    return 1;
  }

  *ast = (StatementsSequence){0};

  TokensPointer p;
  p.tokens = tokens;
  p.pos = 0;

  if (!parse_block(&p, ast)) {
    free_ast(ast);
    return 1;
  }

  while (p.tokens->items[p.pos].type == TOKEN_NEWLINE) {
    p.pos++;
  }
  if (p.pos != tokens->count) {
    printf("parsing error\n");
    free_ast(ast);
    return 1;
  }

  return 0;
}
