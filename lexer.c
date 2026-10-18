#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

int add_token(TokenList *list, TokenType type, const char *start,
              size_t length) {
  char *lexeme = malloc(length + 1);
  if (lexeme == NULL) {
    return 0;
  }

  memcpy(lexeme, start, length);
  lexeme[length] = '\0';

  if (list->count == list->capacity) {
    size_t new_capacity;
    if (list->capacity == 0) {
      new_capacity = 16;
    } else {
      new_capacity = list->capacity * 2;
    }

    Token *new_items = realloc(list->items, new_capacity * sizeof(Token));
    if (new_items == NULL) {
      free(lexeme);
      return 0;
    }

    list->items = new_items;
    list->capacity = new_capacity;
  }

  list->items[list->count].type = type;
  list->items[list->count].lexeme = lexeme;
  list->count++;

  return 1;
}

void free_memory(TokenList *list) {
  if (list == NULL)
    return;

  for (size_t i = 0; i < list->count; i++) {
    free(list->items[i].lexeme);
  }

  free(list->items);
  list->items = NULL;
  list->count = 0;
  list->capacity = 0;
}

int lexer(TokenList *list, const char *input) {
  MachineState state = STATE_START;
  int i = 0;

  while (input[i] != '\0') {
    switch (state) {
    case STATE_START: {
      if (isspace(input[i])) {
        i++;
      } else if (input[i] == '+') {
        if (!add_token(list, TOKEN_PLUS, input + i, 1)) {
          return 1;
        }
        i++;
      } else if (input[i] == '-') {
        if (!add_token(list, TOKEN_MINUS, input + i, 1)) {
          return 1;
        }
        i++;
      } else if (input[i] == '*') {
        if (!add_token(list, TOKEN_MULTIPLY, input + i, 1)) {
          return 1;
        }
        i++;
      } else if (input[i] == '/') {
        if (!add_token(list, TOKEN_DIVIDE, input + i, 1)) {
          return 1;
        }
        i++;
      } else if (input[i] == '=') {
        if (!add_token(list, TOKEN_ASSIGN, input + i, 1)) {
          return 1;
        }
        i++;
      } else if (input[i] == ')') {
        if (!add_token(list, TOKEN_RNDBRKT_R, input + i, 1)) {
          return 1;
        }
        i++;
      } else if (input[i] == '(') {
        if (!add_token(list, TOKEN_RNDBRKT_L, input + i, 1)) {
          return 1;
        }
        i++;
      } else if (input[i] == ':') {
        if (!add_token(list, TOKEN_COLON, input + i, 1)) {
          return 1;
        }
        i++;
      } else if (isalpha(input[i])) {
        state = STATE_WORD;
      } else if (isdigit(input[i])) {
        state = STATE_NUMBER;
      } else {
        return 1;
      }
      break;
    }

    case STATE_NUMBER: {
      int tmp_idx = i;
      int dot_found = 0;

      while (isdigit(input[i]) || (input[i] == '.' && !dot_found)) {
        if (input[i] == '.') {
          if (isdigit(input[i + 1])) {
            dot_found = 1;
          } else {
            break;
          }
        }
        i++;
      }

      if (dot_found) {
        if (!add_token(list, TOKEN_DOUBLE_LIT, input + tmp_idx, i - tmp_idx)) {
          return 1;
        }
      } else {
        if (!add_token(list, TOKEN_INT_LIT, input + tmp_idx, i - tmp_idx)) {
          return 1;
        }
      }

      state = STATE_START;
      break;
    }

    case STATE_WORD: {
      int tmp_idx = i;

      while (isalpha(input[i]) || isdigit(input[i]) || input[i] == '_') {
        i++;
      }

      if ((i - tmp_idx) == 3 && memcmp(input + tmp_idx, "var", 3) == 0) {
        if (!add_token(list, TOKEN_VAR, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 3 && memcmp(input + tmp_idx, "Int", 3) == 0) {
        if (!add_token(list, TOKEN_INT, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 6 &&
                 memcmp(input + tmp_idx, "Double", 6) == 0) {
        if (!add_token(list, TOKEN_DOUBLE, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else {
        if (!add_token(list, TOKEN_ID, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      }

      state = STATE_START;
      break;
    }
    }
  }

  return 0;
}
