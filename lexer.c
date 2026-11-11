#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

typedef enum {
  STATE_START,
  STATE_NUMBER,
  STATE_WORD,
  STATE_STRING_LITERAL,
  STATE_OTHER_SYMBOLS
} MachineState;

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

  // Checking header presence and setting index
  if (memcmp(input, "import ifj26.*", 14) != 0) {
    return 1;
  }
  int i = 14;
  int last_line_ws_chars = 0;

  // FSM
  while (input[i] != '\0') {
    switch (state) {
    case STATE_START: {
      // Switching states for specific input
      if (isalpha(input[i])) {
        state = STATE_WORD;
      } else if (isdigit(input[i])) {
        state = STATE_NUMBER;
      } else if (input[i] == '"') {
        state = STATE_STRING_LITERAL;
      } else {
        state = STATE_OTHER_SYMBOLS;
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

      // Skipping to the end of a word, i - tmp_idx is now length of a word 
      while (isalpha(input[i]) || isdigit(input[i]) || input[i] == '_') {
        i++;
      }

      if ((i - tmp_idx) == 3 && memcmp(input + tmp_idx, "var", 3) == 0) {
        if (!add_token(list, TOKEN_VAR, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 3 && memcmp(input + tmp_idx, "val", 3) == 0) {
        if (!add_token(list, TOKEN_VAL, input + tmp_idx, (i - tmp_idx))) {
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
      } else if ((i - tmp_idx) == 6 &&
                 memcmp(input + tmp_idx, "String", 6) == 0) {
        if (!add_token(list, TOKEN_STRING, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 4 &&
                 memcmp(input + tmp_idx, "Unit", 4) == 0) {
        if (!add_token(list, TOKEN_UNIT, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 5 &&
                 memcmp(input + tmp_idx, "While", 5) == 0) {
        if (!add_token(list, TOKEN_WHILE, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 2 &&
                 memcmp(input + tmp_idx, "do", 2) == 0) {
        if (!add_token(list, TOKEN_DO, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 2 &&
                 memcmp(input + tmp_idx, "if", 2) == 0) {
        if (!add_token(list, TOKEN_IF, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 4 &&
                 memcmp(input + tmp_idx, "then", 4) == 0) {
        if (!add_token(list, TOKEN_THEN, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 4 &&
                 memcmp(input + tmp_idx, "else", 4) == 0) {
        if (!add_token(list, TOKEN_ELSE, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 3 &&
                 memcmp(input + tmp_idx, "def", 3) == 0) {
        if (!add_token(list, TOKEN_DEF, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 6 &&
                 memcmp(input + tmp_idx, "return", 6) == 0) {
        if (!add_token(list, TOKEN_RETURN, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      }
      else {
        if (!add_token(list, TOKEN_ID, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      }

      state = STATE_START;
      break;
    }

    case STATE_STRING_LITERAL: {
      // i++ to make i point to the first character of a string
      i++;
      int tmp_idx = i;

      while (input[i] != '"') {
        i++;
      }

      if (!add_token(list, TOKEN_STRING_LIT, input + tmp_idx, (i - tmp_idx))) {
          return 1;
      }

      // i++ to again skip a quotation mark
      i++;
      state = STATE_START;
      break;
    }

    case STATE_OTHER_SYMBOLS: {
      if (input[i] == '+') {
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
      } else if (input[i] == '=' && input[i + 1] == '=') {
        if (!add_token(list, TOKEN_EQUALS, input + i, 2)) {
          return 1;
        }
        i = i + 2;
      } else if (input[i] == '!' && input[i + 1] == '=') {
        if (!add_token(list, TOKEN_NOT_EQUALS, input + i, 2)) {
          return 1;
        }
        i = i + 2;
      } else if (input[i] == '>' && input[i + 1] == '=') {
        if (!add_token(list, TOKEN_MORE_OR_EQUALS, input + i, 2)) {
          return 1;
        }
        i = i + 2;
      } else if (input[i] == '<' && input[i + 1] == '=') {
        if (!add_token(list, TOKEN_LESS_OR_EQUALS, input + i, 2)) {
          return 1;
        }
        i = i + 2;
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
      } else if (input[i] == ',') {
        if (!add_token(list, TOKEN_COMMA, input + i, 1)) {
          return 1;
        }
        i++;
      } else if (input[i] == '@') {
        if (!add_token(list, TOKEN_AT, input + i, 1)) {
          return 1;
        }
        i++;
      } else if (input[i] == '<') {
        if (!add_token(list, TOKEN_LESS_THAN, input + i, 1)) {
          return 1;
        }
        i++;
      } else if (input[i] == '>') {
        if (!add_token(list, TOKEN_MORE_THAN, input + i, 1)) {
          return 1;
        }
        i++;
      // Skipping spaces, offset change is detected below
      } else if (input[i] == ' ') {
        i++;
      } 
      else if (input[i] == '\n') {
        if (!add_token(list, TOKEN_NEWLINE, input + i, 1)) {
          return 1;
        }
        i++;
        // Offset change check is integrated into new line detection
        int tmp = 0;
        while (input[i] == '\t') {
          tmp++;
          i++;
        }
        if (tmp < last_line_ws_chars) {
          if (!add_token(list, TOKEN_OFFSET_DECREASE, NULL, 0)) {
            return 1;
          }
        }
        else if (tmp > last_line_ws_chars) {
          if (!add_token(list, TOKEN_OFFSET_INCREASE, NULL, 0)) {
            return 1;
          }
        }
        last_line_ws_chars = tmp;
      } else {
        return 1;
      }
      state = STATE_START;
      break;
    }
    }
  }

  return 0;
}
