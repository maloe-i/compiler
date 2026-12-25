#ifndef PARSER_H
#define PARSER_H

#include "Lexer.h"
#include "ParseTree.h"
#include <fstream>

class Parser {
private:
    Lexer& lexer;
    std::ofstream& out;
    Token currentToken;
    int errorCount;

    void advance() {
        do {
            currentToken = lexer.getNextToken();
        } while (currentToken.getType() == TOK_ERROR);
    }

    void reportError(const char* expected) {
        ++errorCount;
        out << "[Синтаксическая ошибка] Строка " << currentToken.getLine()
            << ", позиция " << currentToken.getColumn()
            << ": ожидалось " << expected
            << ", но встречено \"" << currentToken.getLexeme()
            << "\" (" << Token::typeToString(currentToken.getType()) << ")\n";
    }

    bool match(TokenType expected, const char* expectedDesc, ParseTreeNode* parent) {
        if (currentToken.getType() == expected) {
            if (parent) parent->addChild(new ParseTreeNode(currentToken));
            advance();
            return true;
        }
        reportError(expectedDesc);
        return false;
    }

    // Восстановление после ошибки (panic mode) до точки синхронизации
    void synchronizeToStmtEnd() {
        while (currentToken.getType() != TOK_EOF &&
               currentToken.getType() != TOK_SEMICOLON &&
               currentToken.getType() != TOK_RBRACE &&
               currentToken.getType() != TOK_KW_RETURN &&
               currentToken.getType() != TOK_KW_INT &&
               currentToken.getType() != TOK_KW_DOUBLE) {
            advance();
        }
        if (currentToken.getType() == TOK_SEMICOLON) {
            advance();
        }
    }

    // Type → int | double
    ParseTreeNode* parseType() {
        ParseTreeNode* node = new ParseTreeNode("Type");
        if (currentToken.getType() == TOK_KW_INT || currentToken.getType() == TOK_KW_DOUBLE) {
            node->addChild(new ParseTreeNode(currentToken));
            advance();
        } else {
            reportError("тип (int или double)");
        }
        return node;
    }

    // Begin → Type FunctionName() {
    ParseTreeNode* parseBegin() {
        ParseTreeNode* node = new ParseTreeNode("Begin");
        node->addChild(parseType());

        ParseTreeNode* fnNode = new ParseTreeNode("FunctionName");
        match(TOK_ID, "имя функции (идентификатор)", fnNode);
        node->addChild(fnNode);

        match(TOK_LPAREN, "'('", node);
        match(TOK_RPAREN, "')'", node);
        match(TOK_LBRACE, "'{'", node);
        return node;
    }

    // VarList → Id | Id, VarList
    ParseTreeNode* parseVarList() {
        ParseTreeNode* node = new ParseTreeNode("VarList");
        match(TOK_ID, "идентификатор переменной", node);
        if (currentToken.getType() == TOK_COMMA) {
            node->addChild(new ParseTreeNode(currentToken));
            advance();
            node->addChild(parseVarList());
        }
        return node;
    }

    // Descr → Type VarList ;
    ParseTreeNode* parseDescr() {
        ParseTreeNode* node = new ParseTreeNode("Descr");
        node->addChild(parseType());
        node->addChild(parseVarList());
        if (!match(TOK_SEMICOLON, "';'", node)) {
            synchronizeToStmtEnd();
        }
        return node;
    }

    // Descriptions → Descr | Descr Descriptions
    ParseTreeNode* parseDescriptions() {
        ParseTreeNode* node = new ParseTreeNode("Descriptions");
        if (currentToken.getType() != TOK_KW_INT && currentToken.getType() != TOK_KW_DOUBLE) {
            reportError("описание переменной (int или double)");
            return node;
        }
        node->addChild(parseDescr());
        while (currentToken.getType() == TOK_KW_INT || currentToken.getType() == TOK_KW_DOUBLE) {
            node->addChild(parseDescr());
        }
        return node;
    }

    // SimpleExpr → Id | Const | ( Expr ) | itod ( Expr ) | dtoi ( Expr )
    ParseTreeNode* parseSimpleExpr() {
        ParseTreeNode* node = new ParseTreeNode("SimpleExpr");
        TokenType t = currentToken.getType();

        if (t == TOK_ID || t == TOK_INT_CONST || t == TOK_DOUBLE_CONST) {
            node->addChild(new ParseTreeNode(currentToken));
            advance();
        } else if (t == TOK_LPAREN) {
            node->addChild(new ParseTreeNode(currentToken));
            advance();
            node->addChild(parseExpr());
            match(TOK_RPAREN, "')'", node);
        } else if (t == TOK_KW_ITOD || t == TOK_KW_DTOI) {
            node->addChild(new ParseTreeNode(currentToken));
            advance();
            match(TOK_LPAREN, "'(' после функции преобразования", node);
            node->addChild(parseExpr());
            match(TOK_RPAREN, "')'", node);
        } else {
            reportError("выражение (идентификатор, константа, '(', itod или dtoi)");
            // Гарантируем продвижение, чтобы не зациклиться
            if (t != TOK_EOF && t != TOK_SEMICOLON && t != TOK_RPAREN &&
                t != TOK_PLUS && t != TOK_MINUS && t != TOK_RBRACE) {
                advance();
            }
        }
        return node;
    }

    // Expr → SimpleExpr | SimpleExpr + Expr | SimpleExpr - Expr
    ParseTreeNode* parseExpr() {
        ParseTreeNode* node = new ParseTreeNode("Expr");
        node->addChild(parseSimpleExpr());
        if (currentToken.getType() == TOK_PLUS || currentToken.getType() == TOK_MINUS) {
            node->addChild(new ParseTreeNode(currentToken));
            advance();
            node->addChild(parseExpr());
        }
        return node;
    }

    // Op → Id = Expr ;
    ParseTreeNode* parseOp() {
        ParseTreeNode* node = new ParseTreeNode("Op");
        if (!match(TOK_ID, "идентификатор в левой части присваивания", node)) {
            synchronizeToStmtEnd();
            return node;
        }
        match(TOK_ASSIGN, "'='", node);
        node->addChild(parseExpr());
        if (!match(TOK_SEMICOLON, "';'", node)) {
            synchronizeToStmtEnd();
        }
        return node;
    }

    // Operators → Op | Op Operators
    ParseTreeNode* parseOperators() {
        ParseTreeNode* node = new ParseTreeNode("Operators");
        if (currentToken.getType() != TOK_ID) {
            reportError("оператор присваивания (идентификатор)");
            if (currentToken.getType() == TOK_KW_RETURN ||
                currentToken.getType() == TOK_RBRACE ||
                currentToken.getType() == TOK_EOF) {
                return node;
                }
            synchronizeToStmtEnd();
        }
        while (currentToken.getType() != TOK_KW_RETURN &&
               currentToken.getType() != TOK_RBRACE &&
               currentToken.getType() != TOK_EOF) {
            if (currentToken.getType() == TOK_ID) {
                node->addChild(parseOp());
            } else {
                reportError("оператор присваивания (идентификатор)");
                synchronizeToStmtEnd();
            }
               }
        return node;
    }

    // End → return Id ; }
    ParseTreeNode* parseEnd() {
        ParseTreeNode* node = new ParseTreeNode("End");
        match(TOK_KW_RETURN, "ключевое слово 'return'", node);
        match(TOK_ID, "идентификатор после 'return'", node);
        match(TOK_SEMICOLON, "';'", node);
        match(TOK_RBRACE, "'}'", node);
        return node;
    }

public:
    Parser(Lexer& lex, std::ofstream& outputStream)
        : lexer(lex), out(outputStream), errorCount(0) {
        advance(); // Читаем первый токен из потока
    }

    // Function → Begin Descriptions Operators End
    ParseTreeNode* parse() {
        out << "СИНТАКСИЧЕСКИЕ ОШИБКИ\n";
        ParseTreeNode* root = new ParseTreeNode("Function");

        root->addChild(parseBegin());
        root->addChild(parseDescriptions());
        root->addChild(parseOperators());
        root->addChild(parseEnd());

        if (currentToken.getType() != TOK_EOF) {
            reportError("конец файла");
            while (currentToken.getType() != TOK_EOF) {
                advance();
            }
        }

        if (errorCount == 0) {
            out << "Синтаксических ошибок не обнаружено.\n";
        }
        out << "\n";
        return root;
    }

    int getErrorCount() const { return errorCount; }
};

#endif