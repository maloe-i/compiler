#ifndef TOKEN_H
#define TOKEN_H

#include "MyString.h"

enum TokenType {
    TOK_KW_INT,        // ключевое слово int
    TOK_KW_DOUBLE,     // ключевое слово double
    TOK_KW_RETURN,     // ключевое слово return
    TOK_KW_ITOD,       // встроенная функция itod
    TOK_KW_DTOI,       // встроенная функция dtoi
    TOK_ID,            // идентификатор (id_name)
    TOK_INT_CONST,     // целая константа (int_num)
    TOK_DOUBLE_CONST,  // вещественная константа (double_num)
    TOK_ASSIGN,        // оператор =
    TOK_PLUS,          // оператор +
    TOK_MINUS,         // оператор -
    TOK_LPAREN,        // разделитель (
    TOK_RPAREN,        // разделитель )
    TOK_LBRACE,        // разделитель {
    TOK_RBRACE,        // разделитель }
    TOK_SEMICOLON,     // разделитель ;
    TOK_COMMA,         // разделитель ,
    TOK_EOF,           // конец файла
    TOK_ERROR          // лексическая ошибка
};

class Token {
private:
    TokenType type;
    MyString lexeme;
    int line;
    int column;

public:
    Token() : type(TOK_EOF), lexeme(""), line(1), column(1) {}

    Token(TokenType t, const MyString& lex, int ln, int col)
        : type(t), lexeme(lex), line(ln), column(col) {}

    TokenType getType() const { return type; }
    const MyString& getLexeme() const { return lexeme; }
    int getLine() const { return line; }
    int getColumn() const { return column; }

    static const char* typeToString(TokenType t) {
        switch (t) {
            case TOK_KW_INT:       return "KEYWORD (int)";
            case TOK_KW_DOUBLE:    return "KEYWORD (double)";
            case TOK_KW_RETURN:    return "KEYWORD (return)";
            case TOK_KW_ITOD:      return "KEYWORD (itod)";
            case TOK_KW_DTOI:      return "KEYWORD (dtoi)";
            case TOK_ID:           return "IDENTIFIER";
            case TOK_INT_CONST:    return "INT_CONST";
            case TOK_DOUBLE_CONST: return "DOUBLE_CONST";
            case TOK_ASSIGN:       return "OPERATOR (=)";
            case TOK_PLUS:         return "OPERATOR (+)";
            case TOK_MINUS:        return "OPERATOR (-)";
            case TOK_LPAREN:       return "DELIMITER (()";
            case TOK_RPAREN:       return "DELIMITER ())";
            case TOK_LBRACE:       return "DELIMITER ({)";
            case TOK_RBRACE:       return "DELIMITER (})";
            case TOK_SEMICOLON:    return "DELIMITER (;)";
            case TOK_COMMA:        return "DELIMITER (,)";
            case TOK_EOF:          return "END_OF_FILE";
            case TOK_ERROR:        return "LEXICAL_ERROR";
            default:               return "UNKNOWN";
        }
    }
};

struct LexicalError {
    MyString errorType;
    MyString fragment;
    MyString message;
    int line;
    int column;

    LexicalError() : errorType(""), fragment(""), message(""), line(0), column(0) {}

    LexicalError(const char* type, const MyString& frag, const char* msg, int ln, int col)
        : errorType(type), fragment(frag), message(msg), line(ln), column(col) {}
};

#endif