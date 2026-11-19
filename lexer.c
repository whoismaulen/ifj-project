/*
    Název projektu: Implementace překladače imperativního jazyka IFJ26
    Soubor: lexer.c
    Popis: Lexikální analyzátor
    Autor: Dmytro Yefimets (xyefimd00)
*/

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

  int offsets[100] = {0};
  int offset_width = 0;

  // FSM
  while (input[i] != '\0') {
    switch (state) {
    case STATE_START: {
      // Switching states for specific input
      if (isalpha(input[i]) || input[i] == '_') {
        state = STATE_WORD;
      } else if (isdigit(input[i]) || input[i] == '.') {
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
      int exponent_found = 0;
      int int_length = 0;

      if (input[i] == '.') {
        dot_found = 1;
        i++;

        if (!isdigit(input[i])) {
          return 1;
        }

        while (isdigit(input[i]) || input[i] == '_') {
          if (input[i] == '_' && !isdigit(input[i + 1])) {
            return 1;
          }

          i++;
        }
      } else {
        while (isdigit(input[i]) || input[i] == '_') {
          if (input[i] == '_' && !isdigit(input[i + 1])) {
            return 1;
          }

          i++;
        }

        int_length = i - tmp_idx;

        if (input[i] == '.') {
          dot_found = 1;
          i++;

          if (!isdigit(input[i])) {
            return 1;
          }

          while (isdigit(input[i]) || input[i] == '_') {
            if (input[i] == '_' && !isdigit(input[i + 1])) {
              return 1;
            }

            i++;
          }
        }
      }

      if (input[i] == 'e' || input[i] == 'E') {
        exponent_found = 1;
        i++;

        if (input[i] == '+' || input[i] == '-') {
          i++;
        }

        if (!isdigit(input[i])) {
          return 1;
        }

        while (isdigit(input[i]) || input[i] == '_') {
          if (input[i] == '_' && !isdigit(input[i + 1])) {
            return 1;
          }

          i++;
        }
      }

      int is_double;
      if (dot_found || exponent_found) {
        is_double = 1;
      } else {
        is_double = 0;
      }

      if (is_double && (input[i] == 'd' || input[i] == 'D')) {
        i++;
      }

      if (!is_double && input[tmp_idx] == '0' && int_length > 1) {
        return 1;
      }

      if (is_double) {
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
                 memcmp(input + tmp_idx, "while", 5) == 0) {
        if (!add_token(list, TOKEN_WHILE, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 2 && memcmp(input + tmp_idx, "do", 2) == 0) {
        if (!add_token(list, TOKEN_DO, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 2 && memcmp(input + tmp_idx, "if", 2) == 0) {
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
      } else if ((i - tmp_idx) == 3 && memcmp(input + tmp_idx, "def", 3) == 0) {
        if (!add_token(list, TOKEN_DEF, input + tmp_idx, (i - tmp_idx))) {
          return 1;
        }
      } else if ((i - tmp_idx) == 6 &&
                 memcmp(input + tmp_idx, "return", 6) == 0) {
        if (!add_token(list, TOKEN_RETURN, input + tmp_idx, (i - tmp_idx))) {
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

    case STATE_STRING_LITERAL: {
      if (input[i] == '"' && input[i + 1] == '"' && input[i + 2] == '"') {
        i = i + 3;
        int tmp_idx = i;
        int newline_count = 0;

        while (
            !(input[i] == '"' && input[i + 1] == '"' && input[i + 2] == '"')) {
          if (input[i] == '\n') {
            newline_count++;
          } else if (input[i] == '\0') {
            return 1;
          }
          i++;
        }

        size_t source_length = (size_t)(i - tmp_idx);
        size_t output_length = source_length + newline_count;
        char *literal = malloc(output_length + 1);
        if (literal == NULL) {
          return 1;
        }

        size_t out = 0;
        for (int j = tmp_idx; j < i; j++) {
          if (input[j] == '\n') {
            literal[out] = '\\';
            out++;
            literal[out] = 'n';
            out++;
          } else {
            literal[out] = input[j];
            out++;
          }
        }

        literal[out] = '\0';

        if (!add_token(list, TOKEN_STRING_LIT, literal, out)) {
          free(literal);
          return 1;
        }
        free(literal);

        i = i + 3;

        state = STATE_START;
      } else if (input[i] == '"') {
        i++;
        int tmp_idx = i;

        while (input[i] != '"') {
          if (input[i] == '\n' || input[i] == '\0') {
            return 1;
          }
          if (input[i] == '\\') {
            i++;
            if (input[i] == '\n' || input[i] == '\0') {
              return 1;
            }
            if (!(input[i] == '\\' || input[i] == '"' || input[i] == 'n' ||
                  input[i] == 'r' || input[i] == 't')) {
              return 1;
            }
          }
          i++;
        }

        if (!add_token(list, TOKEN_STRING_LIT, input + tmp_idx,
                       (i - tmp_idx))) {
          return 1;
        }

        // i++ to again skip a quotation mark
        i++;
        state = STATE_START;
      } else {
        return 1;
      }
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
        // check for comments
        if (input[i + 1] != '/' && input[i + 1] != '*') {
          if (!add_token(list, TOKEN_DIVIDE, input + i, 1)) {
            return 1;
          }
          i++;
        } else if (input[i + 1] == '/') {
          i = i + 2;
          while (input[i] != '\n' && input[i] != '\0') {
            i++;
          }
        } else if (input[i + 1] == '*') {
          int levels = 1;
          int newlns_found = 0;
          i = i + 2;
          while (!(input[i] == '*' && input[i + 1] == '/')) {
            if (input[i] == '\0') {
              return 1;
            }
            if ((input[i] == '/' && input[i + 1] == '*')) {
              levels++;
            }
            if (input[i] == '\n') {
              newlns_found++;
            }

            i++;
          }
          while (levels != 0 || input[i] == '\0') {
            if (input[i] == '\0') {
              return 1;
            }
            if ((input[i] == '*' && input[i + 1] == '/')) {
              levels--;
            }
            if (input[i] == '\n') {
              newlns_found++;
            }
            i++;
          }
          i = i + 2;

          if (newlns_found > 0) {
            if (!add_token(list, TOKEN_NEWLINE, input + i, 1)) {
              return 1;
            }
          }
        }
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
      } else if (input[i] == ';') {
        if (!add_token(list, TOKEN_SEMICOLON, input + i, 1)) {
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
      } else if (input[i] == '\n') {
        if (!add_token(list, TOKEN_NEWLINE, input + i, 1)) {
          return 1;
        }
        i++;

        // Offset change check is integrated into new line detection
        int spaces_count = 0;
        while (isspace(input[i]) && input[i] != '\n') {
          if (input[i] == ' ') {
            spaces_count++;
          } else if (input[i] == '\t') {
            return 1;
          }
          i++;
        }

        // if line is empty then we skip it not writing its offset
        if (input[i] != '\n' && input[i] != '\0') {

          if (spaces_count > offsets[offset_width]) {
            if (offset_width + 1 >= 100) {
              return 1;
            }

            offsets[offset_width + 1] = spaces_count;
            offset_width++;
            if (!add_token(list, TOKEN_OFFSET_INCREASE, NULL, 0)) {
              return 1;
            }
          } else {
            while (spaces_count < offsets[offset_width]) {
              offset_width--;

              if (!add_token(list, TOKEN_OFFSET_DECREASE, NULL, 0)) {
                return 1;
              }
            }

            if (spaces_count != offsets[offset_width]) {
              return 1;
            }
          }
        }

      } else {
        return 1;
      }
      state = STATE_START;
      break;
    }
    }
  }
  // puts needed offset tokens if last line had an offset
  while (offset_width > 0) {
    if (!add_token(list, TOKEN_OFFSET_DECREASE, NULL, 0)) {
      return 1;
    }
    offset_width--;
  }
  return 0;
}
