#ifndef PARSETREE_H
#define PARSETREE_H

#include "MyString.h"
#include "Token.h"
#include <fstream>

struct ParseTreeNode {
    MyString label;           // Имя нетерминала или терминала
    MyString lexeme;          // Текст лексемы (для листьев)
    TokenType tokenType;      // Тип токена (для листьев)
    int line;
    int column;
    bool isTerminal;

    ParseTreeNode* firstChild;
    ParseTreeNode* nextSibling;

    ParseTreeNode(const char* lbl, int ln = 0, int col = 0)
        : label(lbl), lexeme(""), tokenType(TOK_EOF), line(ln), column(col),
          isTerminal(false), firstChild(nullptr), nextSibling(nullptr) {}

    ParseTreeNode(const Token& tok)
        : label(Token::typeToString(tok.getType())), lexeme(tok.getLexeme()),
          tokenType(tok.getType()), line(tok.getLine()), column(tok.getColumn()),
          isTerminal(true), firstChild(nullptr), nextSibling(nullptr) {}

    ~ParseTreeNode() {
        ParseTreeNode* child = firstChild;
        while (child) {
            ParseTreeNode* next = child->nextSibling;
            delete child;
            child = next;
        }
    }

    void addChild(ParseTreeNode* child) {
        if (!child) return;
        if (!firstChild) {
            firstChild = child;
        } else {
            ParseTreeNode* cur = firstChild;
            while (cur->nextSibling) {
                cur = cur->nextSibling;
            }
            cur->nextSibling = child;
        }
    }

    void print(std::ofstream& out, int depth = 0) const {
        for (int i = 0; i < depth; ++i) {
            out << "  ";
        }
        if (isTerminal) {
            out << "└─ " << label << ": \"" << lexeme << "\" ("
                << line << ":" << column << ")\n";
        } else {
            out << "<" << label << ">\n";
        }
        ParseTreeNode* child = firstChild;
        while (child) {
            child->print(out, depth + 1);
            child = child->nextSibling;
        }
    }
};

#endif