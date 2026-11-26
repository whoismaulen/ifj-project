/*
    Project name: Implementation of a compiler for the imperative language IFJ26
    File: lexer.c
    Description: Lexical analyzer
    Author: Dmytro Yefimets (xyefimd00)
*/

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"

typedef enum {
  STATE_START,
  STATE_DIVIDE,
  STATE_LCOMMENT,
  STATE_MLCOMMENT,
  STATE_MLCOMMENT_SLASH,
  STATE_MLCOMMENT_END,
  STATE_ASSIGN,
  STATE_GREATER,
  STATE_LESS,
  STATE_EXCLAMATION,
  STATE_WORD,

  STATE_ZERO,
  STATE_INT,
  STATE_INT_UL,
  STATE_DOT,
  STATE_FRAC,
  STATE_FRAC_UL,
  STATE_E,
  STATE_ESIGN,
  STATE_E_DIGITS,
  STATE_E_DIGITS_UL,

  STATE_QUOTE,
  STATE_STRING,
  STATE_ESCAPE,
  STATE_TWO_QUOTES,
  STATE_MLSTRING,
  STATE_MLSTRING_QUOTE,
  STATE_MLSTRING_TWO_QUOTES,

  STATE_OFFSET,
  STATE_OFFSET_CHECK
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
  int i = 0;             // main idx
  int tmp_idx = 0;       // used to remember starting idx of words and numbers
  int comment_depth = 0; // counts nested comments
  int mlcomment_newline_found = 0;

  int offsets[200] = {0};
  int offset_width = 0;
  int spaces_count = 0;
  int offset_decreasing = 0;

  while (i < 14) {
    if (input[i] == '\0') {
      return 1;
    }
    i++;
  }
  if (memcmp(input, "import ifj26.*", 14) != 0) {
    return 1;
  }

  while (1) {
    switch (state) {
    case STATE_START:
      switch (input[i]) {

      case '+':
        if (!add_token(list, TOKEN_PLUS, input + i, 1)) {
          return 99;
        }
        i++;
        break;

      case '-':
        if (!add_token(list, TOKEN_MINUS, input + i, 1)) {
          return 99;
        }
        i++;
        break;

      case '*':
        if (!add_token(list, TOKEN_MULTIPLY, input + i, 1)) {
          return 99;
        }
        i++;
        break;

      case ')':
        if (!add_token(list, TOKEN_RNDBRKT_R, input + i, 1)) {
          return 99;
        }
        i++;
        break;

      case '(':
        if (!add_token(list, TOKEN_RNDBRKT_L, input + i, 1)) {
          return 99;
        }
        i++;
        break;

      case ':':
        if (!add_token(list, TOKEN_COLON, input + i, 1)) {
          return 99;
        }
        i++;
        break;

      case ';':
        if (!add_token(list, TOKEN_SEMICOLON, input + i, 1)) {
          return 99;
        }
        i++;
        break;

      case ',':
        if (!add_token(list, TOKEN_COMMA, input + i, 1)) {
          return 99;
        }
        i++;
        break;

      case '@':
        if (!add_token(list, TOKEN_AT, input + i, 1)) {
          return 99;
        }
        i++;
        break;

      case '\n':
        if (!add_token(list, TOKEN_NEWLINE, input + i, 1)) {
          return 99;
        }
        i++;
        spaces_count = 0;
        offset_decreasing = 0;
        state = STATE_OFFSET; // indentation control right after a new line
        break;

      case '!':
        state = STATE_EXCLAMATION;
        i++;
        break;

      case '/':
        state = STATE_DIVIDE;
        i++;
        break;

      case '=':
        state = STATE_ASSIGN;
        i++;
        break;

      case '>':
        state = STATE_GREATER;
        i++;
        break;

      case '<':
        state = STATE_LESS;
        i++;
        break;

      case '"':
        state = STATE_QUOTE;
        i++;
        tmp_idx = i;
        break;

      case '.':
        state = STATE_DOT;
        tmp_idx = i;
        i++;
        break;

      case '0':
        state = STATE_ZERO;
        tmp_idx = i;
        i++;
        break;

      case ' ':
        i++;
        break;

      case '\0':
        while (offset_width > 0) {
          offset_width--;
          if (!add_token(list, TOKEN_OFFSET_DECREASE, "", 0)) {
            return 99;
          }
        }
        return 0;
        break;

      default:
        if (input[i] == '_' || isalpha(input[i])) {
          state = STATE_WORD;
          tmp_idx = i;

        } else if (isdigit(input[i])) { // but not zero since we checked it
          state = STATE_INT;
          tmp_idx = i;
        } else {
          return 1;
        }
        break;
      }
      break;

    // counts spaces
    case STATE_OFFSET:
      if (isspace(input[i]) && input[i] != '\n' && input[i] != '\0') {
        if (input[i] == '\t') {
          return 1;
        }
        if (input[i] == ' ') {
          spaces_count++;
        }

        i++;
      } else if (input[i] == '\n' || input[i] == '\0') {
        state = STATE_START;
      } else {
        state = STATE_OFFSET_CHECK;
      }
      break;

    // put tokens
    case STATE_OFFSET_CHECK:
      if (offset_decreasing) {
        if (spaces_count < offsets[offset_width]) {
          offset_width--;
          if (!add_token(list, TOKEN_OFFSET_DECREASE, "", 0)) {
            return 99;
          }

        } else if (spaces_count == offsets[offset_width]) {
          state = STATE_START;
        } else {
          return 1;
        }
      } else if (spaces_count > offsets[offset_width]) {
        offsets[++offset_width] = spaces_count;
        if (!add_token(list, TOKEN_OFFSET_INCREASE, "", 0)) {
          return 99;
        }
        state = STATE_START;

      } else if (spaces_count < offsets[offset_width]) {
        offset_decreasing = 1;
        offset_width--;
        if (!add_token(list, TOKEN_OFFSET_DECREASE, "", 0)) {
          return 99;
        }
      } else {
        state = STATE_START;
      }
      break;

    case STATE_EXCLAMATION:
      switch (input[i]) {
      case '=':
        if (!add_token(list, TOKEN_NOT_EQUALS, input + i - 1, 2)) {
          return 99;
        }
        state = STATE_START;
        i++;
        break;

      default:
        return 1;
        break;
      }
      break;

    case STATE_DIVIDE:
      switch (input[i]) {
      case '/':
        state = STATE_LCOMMENT;
        i++;
        break;

      case '*':
        state = STATE_MLCOMMENT;
        comment_depth = 1;
        mlcomment_newline_found = 0;
        i++;
        break;

      default:
        if (!add_token(list, TOKEN_DIVIDE, input + i - 1, 1)) {
          return 99;
        }
        state = STATE_START;
        break;
      }
      break;

    case STATE_LCOMMENT:
      switch (input[i]) {
      case '\n':
      case '\0':
        state = STATE_START;
        break;

      default:
        i++;
        break;
      }
      break;

    case STATE_MLCOMMENT:
      switch (input[i]) {
      case '*':
        state = STATE_MLCOMMENT_END;
        i++;
        break;

      case '/':
        state = STATE_MLCOMMENT_SLASH;
        i++;
        break;

      case '\n':
        if (mlcomment_newline_found == 0) {
          mlcomment_newline_found = 1;
        }
        i++;
        break;

      case '\0':
        return 1;

      default:
        i++;
        break;
      }
      break;

    case STATE_MLCOMMENT_SLASH:
      switch (input[i]) {
      case '\0':
        return 1;

      case '*':
        // nested comments
        comment_depth++;
        state = STATE_MLCOMMENT;
        i++;
        break;

      case '\n':
        if (mlcomment_newline_found == 0) {
          mlcomment_newline_found = 1;
        }
        state = STATE_MLCOMMENT;
        i++;
        break;

      case '/':
        state = STATE_MLCOMMENT_SLASH;
        i++;
        break;

      default:
        state = STATE_MLCOMMENT;
        i++;
        break;
      }
      break;

    case STATE_MLCOMMENT_END:
      switch (input[i]) {
      case '\0':
        return 1;

      case '/':
        comment_depth--;
        i++;
        if (comment_depth == 0) {
          if (mlcomment_newline_found != 0) {
            // nl token if one or more nls in a comment
            if (!add_token(list, TOKEN_NEWLINE, "\n", 1)) {
              return 99;
            }
          }
          mlcomment_newline_found = 0;
          state = STATE_START;

        } else {
          state = STATE_MLCOMMENT;
        }
        break;

      case '\n':
        if (mlcomment_newline_found == 0) {
          mlcomment_newline_found = 1;
        }
        state = STATE_MLCOMMENT;
        i++;
        break;

      case '*':
        state = STATE_MLCOMMENT_END;
        i++;
        break;

      default:
        state = STATE_MLCOMMENT;
        i++;
        break;
      }
      break;

    case STATE_ASSIGN:
      switch (input[i]) {
      case '=':
        if (!add_token(list, TOKEN_EQUALS, input + i - 1, 2)) {
          return 99;
        }
        state = STATE_START;
        i++;
        break;

      default:
        if (!add_token(list, TOKEN_ASSIGN, input + i - 1, 1)) {
          return 99;
        }
        state = STATE_START;
        break;
      }
      break;

    case STATE_GREATER:
      switch (input[i]) {
      case '=':
        if (!add_token(list, TOKEN_MORE_OR_EQUALS, input + i - 1, 2)) {
          return 99;
        }
        state = STATE_START;
        i++;
        break;

      default:
        if (!add_token(list, TOKEN_MORE_THAN, input + i - 1, 1)) {
          return 99;
        }
        state = STATE_START;
        break;
      }
      break;

    case STATE_LESS:
      switch (input[i]) {
      case '=':
        if (!add_token(list, TOKEN_LESS_OR_EQUALS, input + i - 1, 2)) {
          return 99;
        }
        state = STATE_START;
        i++;
        break;

      default:
        if (!add_token(list, TOKEN_LESS_THAN, input + i - 1, 1)) {
          return 99;
        }
        state = STATE_START;
        break;
      }
      break;

    // reserved words and ids
    case STATE_WORD:
      if (input[i] == '_' || isalpha(input[i]) || isdigit(input[i])) {
        i++;
      } else {
        if ((i - tmp_idx) == 3 && memcmp(input + tmp_idx, "var", 3) == 0) {
          if (!add_token(list, TOKEN_VAR, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 3 &&
                   memcmp(input + tmp_idx, "val", 3) == 0) {
          if (!add_token(list, TOKEN_VAL, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 3 &&
                   memcmp(input + tmp_idx, "Int", 3) == 0) {
          if (!add_token(list, TOKEN_INT, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 6 &&
                   memcmp(input + tmp_idx, "Double", 6) == 0) {
          if (!add_token(list, TOKEN_DOUBLE, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 6 &&
                   memcmp(input + tmp_idx, "String", 6) == 0) {
          if (!add_token(list, TOKEN_STRING, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 4 &&
                   memcmp(input + tmp_idx, "Unit", 4) == 0) {
          if (!add_token(list, TOKEN_UNIT, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 5 &&
                   memcmp(input + tmp_idx, "while", 5) == 0) {
          if (!add_token(list, TOKEN_WHILE, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 2 &&
                   memcmp(input + tmp_idx, "do", 2) == 0) {
          if (!add_token(list, TOKEN_DO, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 2 &&
                   memcmp(input + tmp_idx, "if", 2) == 0) {
          if (!add_token(list, TOKEN_IF, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 4 &&
                   memcmp(input + tmp_idx, "then", 4) == 0) {
          if (!add_token(list, TOKEN_THEN, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 4 &&
                   memcmp(input + tmp_idx, "else", 4) == 0) {
          if (!add_token(list, TOKEN_ELSE, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 3 &&
                   memcmp(input + tmp_idx, "def", 3) == 0) {
          if (!add_token(list, TOKEN_DEF, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else if ((i - tmp_idx) == 6 &&
                   memcmp(input + tmp_idx, "return", 6) == 0) {
          if (!add_token(list, TOKEN_RETURN, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        } else {
          if (!add_token(list, TOKEN_ID, input + tmp_idx, (i - tmp_idx))) {
            return 99;
          }
        }

        state = STATE_START;
      }
      break;

    case STATE_QUOTE:
      switch (input[i]) {
      case '"':
        state = STATE_TWO_QUOTES;
        i++;
        break;

      default:
        state = STATE_STRING;
        break;
      }
      break;

    case STATE_STRING:
      switch (input[i]) {
      case '"':
        if (!add_token(list, TOKEN_STRING_LIT, input + tmp_idx, i - tmp_idx)) {
          return 99;
        }
        state = STATE_START;
        i++;
        break;

      case '\\':
        state = STATE_ESCAPE;
        i++;
        break;

      case '\n':
      case '\0':
        return 1;

      default:
        i++;
        break;
      }
      break;

    // escape sequences in a string
    case STATE_ESCAPE:
      if (input[i] == '\\' || input[i] == '"' || input[i] == 'n' ||
          input[i] == 'r' || input[i] == 't') {
        state = STATE_STRING;
        i++;
      } else {
        return 1;
      }
      break;

    case STATE_TWO_QUOTES:
      switch (input[i]) {
      case '"':
        state = STATE_MLSTRING;
        i++;
        break;

      default:
        if (!add_token(list, TOKEN_STRING_LIT, input + tmp_idx + 1, 0)) {
          return 99;
        }
        state = STATE_START;
        break;
      }
      break;

    case STATE_MLSTRING:
      switch (input[i]) {
      case '"':
        state = STATE_MLSTRING_QUOTE;
        i++;
        break;

      case '\0':
        return 1;

      default:
        i++;
        break;
      }
      break;

    // quote inside of a multiple lines string
    case STATE_MLSTRING_QUOTE:
      switch (input[i]) {
      case '"':
        state = STATE_MLSTRING_TWO_QUOTES;
        i++;
        break;
      default:
        state = STATE_MLSTRING;
        break;
      }
      break;

    case STATE_MLSTRING_TWO_QUOTES:
      switch (input[i]) {
      case '"': {
        int start = tmp_idx + 2;
        int end = i - 3;

        char *literal = malloc(2 * (end - start) + 1);
        if (literal == NULL) {
          return 99;
        }

        size_t length = 0;
        for (int j = start; j <= end; j++) {
          if (input[j] == '\n') {
            literal[length++] = '\\';
            literal[length++] = 'n';

          } else {
            literal[length++] = input[j];
          }
        }

        if (!(add_token(list, TOKEN_STRING_LIT, literal, length))) {
          return 99;
        }
        free(literal);

        state = STATE_START;
        i++;
        break;
      }
      default:
        state = STATE_MLSTRING;
        break;
      }
      break;

    case STATE_ZERO:
      if (input[i] == '.') {
        state = STATE_DOT;
        i++;
      } else if (input[i] == 'e' || input[i] == 'E') {
        state = STATE_E;
        i++;
      } else {
        if (!add_token(list, TOKEN_INT_LIT, input + tmp_idx, i - tmp_idx)) {
          return 99;
        }
        state = STATE_START;
      }
      break;

    case STATE_INT:
      if (isdigit(input[i])) {
        i++;
      } else if (input[i] == '_') {
        state = STATE_INT_UL;
        i++;
      } else if (input[i] == '.') {
        state = STATE_DOT;
        i++;
      } else if (input[i] == 'e' || input[i] == 'E') {
        state = STATE_E;
        i++;
      } else {
        if (!add_token(list, TOKEN_INT_LIT, input + tmp_idx, i - tmp_idx)) {
          return 99;
        }
        state = STATE_START;
      }
      break;

    // underlines after digits
    case STATE_INT_UL:
      if (isdigit(input[i])) {
        state = STATE_INT;
        i++;
      } else {
        return 1;
      }
      break;

    case STATE_DOT:
      if (isdigit(input[i])) {
        state = STATE_FRAC;
        i++;
      } else {
        return 1;
      }
      break;

    // digits afer a dot
    case STATE_FRAC:
      if (isdigit(input[i])) {
        i++;
      } else if (input[i] == '_') {
        state = STATE_FRAC_UL;
        i++;
      } else if (input[i] == 'e' || input[i] == 'E') {
        state = STATE_E;
        i++;
      } else if (input[i] == 'd' || input[i] == 'D') {
        i++;
        if (!add_token(list, TOKEN_DOUBLE_LIT, input + tmp_idx, i - tmp_idx)) {
          return 99;
        }
        state = STATE_START;

      } else {
        if (!add_token(list, TOKEN_DOUBLE_LIT, input + tmp_idx, i - tmp_idx)) {
          return 99;
        }
        state = STATE_START;
      }
      break;

    case STATE_FRAC_UL:
      if (isdigit(input[i])) {
        state = STATE_FRAC;
        i++;
      } else {
        return 1;
      }
      break;

    // exponent
    case STATE_E:
      if (isdigit(input[i])) {
        state = STATE_E_DIGITS;
        i++;
      } else if (input[i] == '+' || input[i] == '-') {
        state = STATE_ESIGN;
        i++;
      } else {
        return 1;
      }
      break;

    // + or - after exponent
    case STATE_ESIGN:
      if (isdigit(input[i])) {
        state = STATE_E_DIGITS;
        i++;
      } else {
        return 1;
      }
      break;

    case STATE_E_DIGITS:
      if (isdigit(input[i])) {
        i++;
      } else if (input[i] == '_') {
        state = STATE_E_DIGITS_UL;
        i++;
      } else if (input[i] == 'd' || input[i] == 'D') {
        i++;
        if (!add_token(list, TOKEN_DOUBLE_LIT, input + tmp_idx, i - tmp_idx)) {
          return 99;
        }
        state = STATE_START;
      } else {
        if (!add_token(list, TOKEN_DOUBLE_LIT, input + tmp_idx, i - tmp_idx)) {
          return 99;
        }
        state = STATE_START;
      }
      break;

    case STATE_E_DIGITS_UL:
      if (isdigit(input[i])) {
        state = STATE_E_DIGITS;
        i++;
      } else {
        return 1;
      }
      break;

    default:
      break;
    }
  }
  return 0;
}
