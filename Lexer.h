#ifndef LEXER_H
#define LEXER_H

#include "Token.h"
#include "HashTable.h"
#include "DynamicArray.h"
#include <fstream>

class Lexer {
private:
    enum State {
        STATE_START,
        STATE_ID_LETTERS,
        STATE_ID_DIGITS,
        STATE_ZERO,
        STATE_INT,
        STATE_DOT,
        STATE_DOUBLE,
        STATE_ERROR
    };

    std::ifstream& input;
    HashTable& hashTable;
    DynamicArray<LexicalError>& errors;
    int currentLine;
    int currentColumn;

    static bool isLetter(char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    }

    static bool isDigit(char c) {
        return (c >= '0' && c <= '9');
    }

    static bool isNonZeroDigit(char c) {
        return (c >= '1' && c <= '9');
    }

    static bool isWhitespace(char c) {
        return c == ' ' || c == '\t' || c == '\n' || c == '\r';
    }

    static bool isDelimiterOrOperator(char c) {
        return c == '(' || c == ')' || c == '{' || c == '}' ||
               c == ';' || c == ',' || c == '=' || c == '+' || c == '-';
    }

    char getChar() {
        int c = input.get();
        if (c == EOF) return '\0';
        char ch = static_cast<char>(c);
        if (ch == '\n') {
            ++currentLine;
            currentColumn = 1;
        } else {
            ++currentColumn;
        }
        return ch;
    }

    char peekChar() {
        int c = input.peek();
        if (c == EOF) return '\0';
        return static_cast<char>(c);
    }

    TokenType classifyWord(const MyString& word) const {
        if (word == "int")    return TOK_KW_INT;
        if (word == "double") return TOK_KW_DOUBLE;
        if (word == "return") return TOK_KW_RETURN;
        if (word == "itod")   return TOK_KW_ITOD;
        if (word == "dtoi")   return TOK_KW_DTOI;
        return TOK_ID;
    }

public:
    Lexer(std::ifstream& inStream, HashTable& ht, DynamicArray<LexicalError>& errList)
        : input(inStream), hashTable(ht), errors(errList), currentLine(1), currentColumn(1) {}

    Token getNextToken() {
        State state = STATE_START;
        MyString buffer;
        int tokenLine = currentLine;
        int tokenColumn = currentColumn;
        const char* errorReason = "Недопустимый символ или некорректная лексема";

        while (true) {
            char next = peekChar();

            switch (state) {
                case STATE_START: {
                    if (next == '\0') {
                        return Token(TOK_EOF, "EOF", currentLine, currentColumn);
                    }
                    if (isWhitespace(next)) {
                        getChar();
                        break;
                    }

                    tokenLine = currentLine;
                    tokenColumn = currentColumn;

                    if (isDelimiterOrOperator(next)) {
                        char ch = getChar();
                        buffer.pushBack(ch);
                        TokenType type = TOK_ERROR;
                        switch (ch) {
                            case '=': type = TOK_ASSIGN;    break;
                            case '+': type = TOK_PLUS;      break;
                            case '-': type = TOK_MINUS;     break;
                            case '(': type = TOK_LPAREN;    break;
                            case ')': type = TOK_RPAREN;    break;
                            case '{': type = TOK_LBRACE;    break;
                            case '}': type = TOK_RBRACE;    break;
                            case ';': type = TOK_SEMICOLON; break;
                            case ',': type = TOK_COMMA;     break;
                        }
                        hashTable.insert(buffer, type);
                        return Token(type, buffer, tokenLine, tokenColumn);
                    }

                    if (isLetter(next)) {
                        buffer.pushBack(getChar());
                        state = STATE_ID_LETTERS;
                    } else if (next == '0') {
                        buffer.pushBack(getChar());
                        state = STATE_ZERO;
                    } else if (isNonZeroDigit(next)) {
                        buffer.pushBack(getChar());
                        state = STATE_INT;
                    }
                    else {
                        buffer.pushBack(getChar());
                        errorReason = "Недопустимый символ во входном алфавите языка";
                        state = STATE_ERROR;
                    }
                    break;
                }

                case STATE_ID_LETTERS: {
                    if (isLetter(next)) {
                        buffer.pushBack(getChar());
                    } else if (isDigit(next)) {
                        buffer.pushBack(getChar());
                        state = STATE_ID_DIGITS;
                    } else if (next == '\0' || isWhitespace(next) || isDelimiterOrOperator(next)) {
                        TokenType type = classifyWord(buffer);
                        hashTable.insert(buffer, type);
                        return Token(type, buffer, tokenLine, tokenColumn);
                    } else {
                        buffer.pushBack(getChar());
                        errorReason = "Недопустимый символ в идентификаторе";
                        state = STATE_ERROR;
                    }
                    break;
                }

                case STATE_ID_DIGITS: {
                    if (isDigit(next)) {
                        buffer.pushBack(getChar());
                    } else if (isLetter(next)) {
                        buffer.pushBack(getChar());
                        errorReason = "Некорректный идентификатор: буквы не могут идти после цифр";
                        state = STATE_ERROR;
                    } else if (next == '\0' || isWhitespace(next) || isDelimiterOrOperator(next)) {
                        hashTable.insert(buffer, TOK_ID);
                        return Token(TOK_ID, buffer, tokenLine, tokenColumn);
                    } else {
                        buffer.pushBack(getChar());
                        errorReason = "Недопустимый символ в идентификаторе после цифр";
                        state = STATE_ERROR;
                    }
                    break;
                }

                case STATE_ZERO: {
                    if (next == '.') {
                        buffer.pushBack(getChar());
                        state = STATE_DOT;
                    } else if (next == '\0' || isWhitespace(next) || isDelimiterOrOperator(next)) {
                        hashTable.insert(buffer, TOK_INT_CONST);
                        return Token(TOK_INT_CONST, buffer, tokenLine, tokenColumn);
                    } else if (isDigit(next)) {
                        buffer.pushBack(getChar());
                        errorReason = "Некорректная числовая константа: число не может начинаться с незначащего нуля";
                        state = STATE_ERROR;
                    } else {
                        buffer.pushBack(getChar());
                        errorReason = "Некорректная запись числовой константы";
                        state = STATE_ERROR;
                    }
                    break;
                }

                case STATE_INT: {
                    if (isDigit(next)) {
                        buffer.pushBack(getChar());
                    } else if (next == '.') {
                        buffer.pushBack(getChar());
                        state = STATE_DOT;
                    } else if (next == '\0' || isWhitespace(next) || isDelimiterOrOperator(next)) {
                        hashTable.insert(buffer, TOK_INT_CONST);
                        return Token(TOK_INT_CONST, buffer, tokenLine, tokenColumn);
                    } else {
                        buffer.pushBack(getChar());
                        errorReason = "Некорректная запись числовой константы (буквы или посторонние символы в числе)";
                        state = STATE_ERROR;
                    }
                    break;
                }

                case STATE_DOT: {
                    if (isDigit(next)) {
                        buffer.pushBack(getChar());
                        state = STATE_DOUBLE;
                    } else {
                        if (next != '\0' && !isWhitespace(next) && !isDelimiterOrOperator(next)) {
                            buffer.pushBack(getChar());
                        }
                        errorReason = "Некорректная вещественная константа: отсутствует дробная часть после точки";
                        state = STATE_ERROR;
                    }
                    break;
                }

                case STATE_DOUBLE: {
                    if (isDigit(next)) {
                        buffer.pushBack(getChar());
                    } else if (next == '\0' || isWhitespace(next) || isDelimiterOrOperator(next)) {
                        hashTable.insert(buffer, TOK_DOUBLE_CONST);
                        return Token(TOK_DOUBLE_CONST, buffer, tokenLine, tokenColumn);
                    } else {
                        buffer.pushBack(getChar());
                        errorReason = "Некорректная запись вещественной константы (лишняя точка или буква)";
                        state = STATE_ERROR;
                    }
                    break;
                }

                case STATE_ERROR: {
                    while (next != '\0' && !isWhitespace(next) && !isDelimiterOrOperator(next)) {
                        buffer.pushBack(getChar());
                        next = peekChar();
                    }
                    errors.pushBack(LexicalError(
                        "Лексическая ошибка",
                        buffer,
                        errorReason,
                        tokenLine,
                        tokenColumn
                    ));
                    return Token(TOK_ERROR, buffer, tokenLine, tokenColumn);
                }
            }
        }
    }
};

#endif