#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "Token.h"
#include <fstream>

struct HashEntry {
    MyString lexeme;
    TokenType type;
    int index;
    bool isOccupied;

    HashEntry() : lexeme(""), type(TOK_EOF), index(-1), isOccupied(false) {}
};

class HashTable {
private:
    HashEntry* table;
    int capacity;
    int count;

    int computeHash(const MyString& key, int mod) const {
        unsigned int h = 0;
        for (int i = 0; i < key.size(); ++i) {
            h = h * 31u + static_cast<unsigned char>(key[i]);
        }
        return static_cast<int>(h % static_cast<unsigned int>(mod));
    }

    void rehash() {
        int oldCapacity = capacity;
        HashEntry* oldTable = table;

        capacity = oldCapacity * 2 + 1;
        table = new HashEntry[capacity];
        count = 0;

        for (int i = 0; i < oldCapacity; ++i) {
            if (oldTable[i].isOccupied) {
                insert(oldTable[i].lexeme, oldTable[i].type);
            }
        }
        delete[] oldTable;
    }

public:
    HashTable(int initialCapacity = 101) : capacity(initialCapacity), count(0) {
        table = new HashEntry[capacity];
    }

    ~HashTable() {
        delete[] table;
    }

    int insert(const MyString& lexeme, TokenType type) {
        if (count * 10 >= capacity * 7) {
            rehash();
        }

        int hashVal = computeHash(lexeme, capacity);
        for (int step = 0; step < capacity; ++step) {
            int pos = (hashVal + step) % capacity;

            if (!table[pos].isOccupied) {
                table[pos].lexeme = lexeme;
                table[pos].type = type;
                table[pos].index = pos;
                table[pos].isOccupied = true;
                ++count;
                return pos;
            }

            if (table[pos].lexeme == lexeme) {
                return pos;
            }
        }

        rehash();
        return insert(lexeme, type);
    }

    int findIndex(const MyString& lexeme) const {
        int hashVal = computeHash(lexeme, capacity);
        for (int step = 0; step < capacity; ++step) {
            int pos = (hashVal + step) % capacity;
            if (!table[pos].isOccupied) {
                return -1;
            }
            if (table[pos].lexeme == lexeme) {
                return pos;
            }
        }
        return -1;
    }

    void printToFile(std::ofstream& out) const {
        out << "ХЕШ ТАБЛИЦА ЛЕКСЕМ\n";
        out << "Тип лексемы | Лексема | Индекс в хеш-таблице\n" << '\n';
        for (int i = 0; i < capacity; ++i) {
            if (table[i].isOccupied) {
                out << Token::typeToString(table[i].type) << " | "
                    << table[i].lexeme << " | "
                    << table[i].index << "\n";
            }
        }
        out << "\n";
    }
};

#endif