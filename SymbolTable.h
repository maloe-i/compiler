#ifndef SYMBOLTABLE_H
#define SYMBOLTABLE_H

#include "MyString.h"

enum DataType {
    TYPE_INT,
    TYPE_DOUBLE,
    TYPE_UNKNOWN
};

inline const char* dataTypeToString(DataType t) {
    switch (t) {
        case TYPE_INT:    return "int";
        case TYPE_DOUBLE: return "double";
        default:          return "unknown";
    }
}

struct SymbolNode {
    MyString name;
    DataType type;
    int line;
    int column;
    SymbolNode* next;

    SymbolNode(const MyString& n, DataType t, int ln, int col)
        : name(n), type(t), line(ln), column(col), next(nullptr) {}
};

class SymbolTable {
private:
    SymbolNode* head;

public:
    SymbolTable() : head(nullptr) {}

    ~SymbolTable() {
        SymbolNode* cur = head;
        while (cur) {
            SymbolNode* next = cur->next;
            delete cur;
            cur = next;
        }
    }

    // Возвращает false, если переменная уже была объявлена
    bool add(const MyString& name, DataType type, int line, int col) {
        if (exists(name)) return false;
        SymbolNode* node = new SymbolNode(name, type, line, col);
        node->next = head;
        head = node;
        return true;
    }

    bool exists(const MyString& name) const {
        SymbolNode* cur = head;
        while (cur) {
            if (cur->name == name) return true;
            cur = cur->next;
        }
        return false;
    }

    DataType getType(const MyString& name) const {
        SymbolNode* cur = head;
        while (cur) {
            if (cur->name == name) return cur->type;
            cur = cur->next;
        }
        return TYPE_UNKNOWN;
    }
};

#endif