#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#define NONE   -1
#define NUM    256
#define ID     257
#define STRING 258
#define DONE   260

// Global variables for token information
int tokenval_int = NONE;
char tokenval_str[1024] = "";
int token_line = 1;
int token_column = 1;

// Current position tracking
int current_line = 1;
int current_column = 1;

void emit_error(const char *message, int line, int column) {
    fprintf(stderr, "Error at line %d, column %d: %s\n", line, column, message);
}

int lexan(FILE *f1, FILE *f2) {
    while (1) {
        int saved_line = current_line;
        int saved_column = current_column;
        int t = fgetc(f1);
        
        if (t == EOF) return DONE;

        // Update current position
        if (t == '\n') {
            current_line++;
            current_column = 1;
        } else {
            current_column++;
        }

        // Skip whitespace
        if (isspace(t)) {
            continue;
        }

        // Handle numbers
        if (isdigit(t)) {
            ungetc(t, f1);
            current_line = saved_line;
            current_column = saved_column;
            token_line = saved_line;
            token_column = saved_column;
            fscanf(f1, "%d", &tokenval_int);
            // Adjust current position after reading the number
            int num_len = 0;
            int num = tokenval_int;
            do {
                num_len++;
                num /= 10;
            } while (num > 0);
            current_column += num_len - 1;
            return NUM;
        }

        // Handle identifiers
        if (isalpha(t) || t == '_') {
            token_line = saved_line;
            token_column = saved_column;
            char buffer[1024];
            int index = 0;
            buffer[index++] = t;

            while (1) {
                int next_char = fgetc(f1);
                if (isalnum(next_char) || next_char == '_') {
                    buffer[index++] = next_char;
                    current_column++;
                } else {
                    ungetc(next_char, f1);
                    break;
                }
                if (index >= sizeof(buffer) - 1) break;
            }
            buffer[index] = '\0';
            strcpy(tokenval_str, buffer);
            return ID;
        }

        // Handle strings
        if (t == '"') {
            token_line = saved_line;
            token_column = saved_column;
            char buffer[1024];
            int index = 0;
            int escape = 0;

            while (1) {
                int c = fgetc(f1);
                if (c == EOF) {
                    emit_error("Unterminated string", token_line, token_column);
                    break;
                }

                if (c == '\n') {
                    current_line++;
                    current_column = 1;
                } else {
                    current_column++;
                }

                if (escape) {
                    switch (c) {
                        case 'n': buffer[index++] = '\n'; break;
                        case 't': buffer[index++] = '\t'; break;
                        case '"': buffer[index++] = '"'; break;
                        case '\\': buffer[index++] = '\\'; break;
                        default: buffer[index++] = c;
                    }
                    escape = 0;
                } else if (c == '\\') {
                    escape = 1;
                } else if (c == '"') {
                    break;
                } else {
                    buffer[index++] = c;
                }

                if (index >= sizeof(buffer) - 1) {
                    emit_error("String too long", token_line, token_column);
                    index = sizeof(buffer) - 1;
                    break;
                }
            }
            buffer[index] = '\0';
            strcpy(tokenval_str, buffer);
            return STRING;
        }

        // Handle comments
        if (t == '/') {
            int next_char = fgetc(f1);
            if (next_char == '/') {
                // Single-line comment
                while (1) {
                    int c = fgetc(f1);
                    if (c == '\n' || c == EOF) {
                        if (c == '\n') {
                            current_line++;
                            current_column = 1;
                        }
                        break;
                    }
                    current_column++;
                }
                continue;
            } else if (next_char == '*') {
                // Multi-line comment
                int last_char = 0;
                while (1) {
                    int c = fgetc(f1);
                    if (c == EOF) {
                        emit_error("Unterminated comment", saved_line, saved_column);
                        break;
                    }
                    if (c == '\n') {
                        current_line++;
                        current_column = 1;
                    } else {
                        current_column++;
                    }
                    if (last_char == '*' && c == '/') break;
                    last_char = c;
                }
                continue;
            } else {
                ungetc(next_char, f1);
                current_line = saved_line;
                current_column = saved_column;
                token_line = saved_line;
                token_column = saved_column;
                return '/';
            }
        }

        // Handle single-character tokens
        token_line = saved_line;
        token_column = saved_column;
        return t;
    }
}

int main() {
    FILE *f1 = fopen("C:/Users/ASUS/Desktop/compiler-project/testcase.b", "r");
    if (!f1) {
        perror("Error opening input file");
        return 1;
    }

    FILE *f2 = fopen("C:/Users/ASUS/Desktop/compiler-project/tokens.txt", "w");
    if (!f2) {
        perror("Error opening output file");
        fclose(f1);
        return 1;
    }

    int token;
    while ((token = lexan(f1, f2)) != DONE) {
        fprintf(f2, "Token type: ");
        switch (token) {
            case NUM:
                fprintf(f2, "NUM, Value: %d", tokenval_int);
                break;
            case ID:
                fprintf(f2, "ID, Value: %s", tokenval_str);
                break;
            case STRING:
                fprintf(f2, "STRING, Value: \"%s\"", tokenval_str);
                break;
            default:
                if (isprint(token)) {
                    fprintf(f2, "OPERATOR '%c'", token);
                } else {
                    fprintf(f2, "UNKNOWN (%d)", token);
                }
        }
        fprintf(f2, " at line %d, column %d\n", token_line, token_column);
    }

    fclose(f1);
    fclose(f2);
    return 0;
}