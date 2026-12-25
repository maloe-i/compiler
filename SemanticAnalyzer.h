#ifndef SEMANTICANALYZER_H
#define SEMANTICANALYZER_H

#include "ParseTree.h"
#include "SymbolTable.h"
#include <fstream>

class SemanticAnalyzer {
private:
    SymbolTable symTable;
    std::ofstream& out;
    DataType functionReturnType;
    int errorCount;

    void reportError(int line, int col, const char* msg, const MyString& lexeme = "") {
        ++errorCount;
        out << "[Семантическая ошибка] Строка " << line << ", позиция " << col;
        if (lexeme.size() > 0) {
            out << " (\"" << lexeme << "\")";
        }
        out << ": " << msg << "\n";
    }

    static DataType getTypeFromNode(ParseTreeNode* typeNode) {
        if (!typeNode || !typeNode->firstChild) return TYPE_UNKNOWN;
        if (typeNode->firstChild->tokenType == TOK_KW_INT)    return TYPE_INT;
        if (typeNode->firstChild->tokenType == TOK_KW_DOUBLE) return TYPE_DOUBLE;
        return TYPE_UNKNOWN;
    }

    static void appendWord(MyString& dest, const MyString& word) {
        if (dest.size() > 0 && dest[dest.size() - 1] != '\n') {
            dest.pushBack(' ');
        }
        for (int i = 0; i < word.size(); ++i) {
            dest.pushBack(word[i]);
        }
    }

    // 2
    void emitDeclFromVarList(ParseTreeNode* varListNode, DataType varType, MyString& postfixOut) {
        if (!varListNode) return;
        const char* typeName = dataTypeToString(varType);
        ParseTreeNode* child = varListNode->firstChild;
        while (child) {
            if (child->isTerminal && child->tokenType == TOK_ID) {
                appendWord(postfixOut, child->lexeme);
                appendWord(postfixOut, MyString(typeName));
                appendWord(postfixOut, MyString("DECL"));
                postfixOut.pushBack('\n');
            } else if (!child->isTerminal && child->label == "VarList") {
                emitDeclFromVarList(child, varType, postfixOut);
            }
            child = child->nextSibling;
        }
    }

    void processVarList(ParseTreeNode* varListNode, DataType varType) {
        if (!varListNode) return;
        ParseTreeNode* child = varListNode->firstChild;
        while (child) {
            if (child->isTerminal && child->tokenType == TOK_ID) {
                if (!symTable.add(child->lexeme, varType, child->line, child->column)) {
                    reportError(child->line, child->column,
                                "повторное объявление переменной", child->lexeme);
                }
            } else if (!child->isTerminal && child->label == "VarList") {
                processVarList(child, varType);
            }
            child = child->nextSibling;
        }
    }

    // a1 2 b2 - 3 + =
    void processDescriptions(ParseTreeNode* descrsNode, MyString& postfixOut) {
        if (!descrsNode) return;
        ParseTreeNode* descr = descrsNode->firstChild;
        while (descr) {
            ParseTreeNode* typeNode = descr->firstChild;
            if (typeNode && typeNode->nextSibling) {
                DataType dt = getTypeFromNode(typeNode);
                processVarList(typeNode->nextSibling, dt);
                emitDeclFromVarList(typeNode->nextSibling, dt, postfixOut);
            }
            descr = descr->nextSibling;
        }
    }

    // 5 Проверка типа + генерация постфиксной записи (ОПН) в поток postfix
    DataType analyzeSimpleExpr(ParseTreeNode* node, MyString& postfix) {
        if (!node || !node->firstChild) return TYPE_UNKNOWN;
        ParseTreeNode* first = node->firstChild;

        if (first->isTerminal && first->tokenType == TOK_ID) {
            appendWord(postfix, first->lexeme);
            if (!symTable.exists(first->lexeme)) {
                reportError(first->line, first->column,
                            "использование необъявленной переменной", first->lexeme);
                return TYPE_UNKNOWN;
            }
            return symTable.getType(first->lexeme);
        }

        if (first->isTerminal && first->tokenType == TOK_INT_CONST) {
            appendWord(postfix, first->lexeme);
            return TYPE_INT;
        }

        if (first->isTerminal && first->tokenType == TOK_DOUBLE_CONST) {
            appendWord(postfix, first->lexeme);
            return TYPE_DOUBLE;
        }

        if (first->isTerminal && first->tokenType == TOK_LPAREN) {
            if (first->nextSibling && !first->nextSibling->isTerminal) {
                return analyzeExpr(first->nextSibling, postfix);
            }
            return TYPE_UNKNOWN;
        }

        if (first->isTerminal && (first->tokenType == TOK_KW_ITOD || first->tokenType == TOK_KW_DTOI)) {
            bool isItod = (first->tokenType == TOK_KW_ITOD);
            DataType argType = TYPE_UNKNOWN;
            ParseTreeNode* exprNode = first->nextSibling;
            while (exprNode && exprNode->label != "Expr") {
                exprNode = exprNode->nextSibling;
            }
            if (exprNode) {
                argType = analyzeExpr(exprNode, postfix);
            }
            appendWord(postfix, first->lexeme);

            if (isItod) {
                if (argType != TYPE_UNKNOWN && argType != TYPE_INT) {
                    reportError(first->line, first->column,
                                "аргумент функции itod() должен иметь тип int", first->lexeme);
                }
                return TYPE_DOUBLE;
            } else {
                if (argType != TYPE_UNKNOWN && argType != TYPE_DOUBLE) {
                    reportError(first->line, first->column,
                                "аргумент функции dtoi() должен иметь тип double", first->lexeme);
                }
                return TYPE_INT;
            }
        }
        return TYPE_UNKNOWN;
    }


    // 4
    DataType analyzeExpr(ParseTreeNode* node, MyString& postfix) {
        if (!node || !node->firstChild) return TYPE_UNKNOWN;
        ParseTreeNode* leftNode = node->firstChild;
        DataType leftType = analyzeSimpleExpr(leftNode, postfix);

        ParseTreeNode* opNode = leftNode->nextSibling;
        if (opNode && opNode->isTerminal &&
            (opNode->tokenType == TOK_PLUS || opNode->tokenType == TOK_MINUS)) {
            ParseTreeNode* rightNode = opNode->nextSibling;
            DataType rightType = analyzeExpr(rightNode, postfix);
            appendWord(postfix, opNode->lexeme);

            if (leftType != TYPE_UNKNOWN && rightType != TYPE_UNKNOWN && leftType != rightType) {
                reportError(opNode->line, opNode->column,
                            "несовместимые типы операндов в арифметической операции",
                            opNode->lexeme);
                return TYPE_UNKNOWN;
            }
            return (leftType != TYPE_UNKNOWN) ? leftType : rightType;
        }
        return leftType;
    }

    // 3
    void processOperators(ParseTreeNode* opsNode, MyString& postfixOut) {
        if (!opsNode) return;
        ParseTreeNode* op = opsNode->firstChild;
        while (op) {
            ParseTreeNode* lhs = op->firstChild;
            if (lhs && lhs->isTerminal && lhs->tokenType == TOK_ID) {
                DataType lhsType = TYPE_UNKNOWN;
                if (!symTable.exists(lhs->lexeme)) {
                    reportError(lhs->line, lhs->column,
                                "присваивание необъявленной переменной", lhs->lexeme);
                } else {
                    lhsType = symTable.getType(lhs->lexeme);
                }

                MyString exprPostfix;
                ParseTreeNode* exprNode = lhs->nextSibling;
                while (exprNode && exprNode->label != "Expr") {
                    exprNode = exprNode->nextSibling;
                }
                DataType rhsType = analyzeExpr(exprNode, exprPostfix);

                if (lhsType != TYPE_UNKNOWN && rhsType != TYPE_UNKNOWN && lhsType != rhsType) {
                    reportError(lhs->line, lhs->column,
                                "несовместимость типов при присваивании (неявное преобразование запрещено)",
                                lhs->lexeme);
                }

                // ОПН для присваивания: <lhs> <expr_postfix> =
                appendWord(postfixOut, lhs->lexeme);
                if (exprPostfix.size() > 0) appendWord(postfixOut, exprPostfix);
                appendWord(postfixOut, "=");
                postfixOut.pushBack('\n');
            }
            op = op->nextSibling;
        }
    }

    void processEnd(ParseTreeNode* endNode, MyString& postfixOut) {
        if (!endNode) return;
        ParseTreeNode* child = endNode->firstChild;
        while (child) {
            if (child->isTerminal && child->tokenType == TOK_ID) {
                if (!symTable.exists(child->lexeme)) {
                    reportError(child->line, child->column,
                                "в операторе return использована необъявленная переменная",
                                child->lexeme);
                } else {
                    DataType retVarType = symTable.getType(child->lexeme);
                    if (functionReturnType != TYPE_UNKNOWN && retVarType != functionReturnType) {
                        reportError(child->line, child->column,
                                    "тип возвращаемого значения не совпадает с типом функции",
                                    child->lexeme);
                    }
                }
                appendWord(postfixOut, child->lexeme);
                appendWord(postfixOut, "return");
                postfixOut.pushBack('\n');
                break;
            }
            child = child->nextSibling;
        }
    }

public:
    SemanticAnalyzer(std::ofstream& outputStream)
        : out(outputStream), functionReturnType(TYPE_UNKNOWN), errorCount(0) {}

    // 1
    void analyze(ParseTreeNode* root) {
        out << "СЕМАНТИЧЕСКИЕ ОШИБКИ\n";
        MyString postfix;

        if (root) {
            ParseTreeNode* beginNode = root->firstChild;
            if (beginNode && beginNode->label == "Begin") {
                functionReturnType = getTypeFromNode(beginNode->firstChild);
            }

            ParseTreeNode* child = beginNode ? beginNode->nextSibling : nullptr;
            while (child) {
                if (child->label == "Descriptions") {
                    processDescriptions(child, postfix);
                } else if (child->label == "Operators") {
                    processOperators(child, postfix);
                } else if (child->label == "End") {
                    processEnd(child, postfix);
                }
                child = child->nextSibling;
            }
        }

        if (errorCount == 0) {
            out << "Семантических ошибок не обнаружено.\n";
        }
        out << "\nПОСТФИКСНАЯ ЗАПИСЬ\n";
        out << postfix << "\n";
    }

    int getErrorCount() const { return errorCount; }
};

#endif