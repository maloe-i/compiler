#include <iostream>
#include <fstream>
#include "MyString.h"
#include "DynamicArray.h"
#include "Token.h"
#include "HashTable.h"
#include "Lexer.h"
#include "ParseTree.h"
#include "Parser.h"
#include "SemanticAnalyzer.h"

int main() {
    const char* inputFileName = "input.txt";
    const char* outputFileName = "output.txt";

    std::ifstream inputFile(inputFileName);
    std::ofstream outputFile(outputFileName);

    if (!inputFile.is_open()) {
        std::cerr << "Ошибка: не удалось открыть " << inputFileName << "\n";
        return 1;
    }
    if (!outputFile.is_open()) {
        std::cerr << "Ошибка: не удалось открыть " << outputFileName << "\n";
        return 1;
    }

    HashTable hashTable(101);
    DynamicArray<LexicalError> lexErrors;

    // Потоковый запуск: Parser сам тянет токены из Lexer по одному
    Lexer lexer(inputFile, hashTable, lexErrors);
    Parser parser(lexer, outputFile);
    ParseTreeNode* parseTree = parser.parse();

    inputFile.close();

    // Вывод лексических ошибок и хеш-таблицы
    outputFile << "ЛЕКСИЧЕСКИЕ ОШИБКИ\n";
    if (lexErrors.size() == 0) {
        outputFile << "Лексических ошибок не обнаружено.\n";
    } else {
        for (int i = 0; i < lexErrors.size(); ++i) {
            const LexicalError& e = lexErrors[i];
            outputFile << "[" << e.errorType << "] Строка " << e.line
                       << ", позиция " << e.column
                       << " (\"" << e.fragment << "\"): " << e.message << "\n";
        }
    }
    outputFile << "\n";

    hashTable.printToFile(outputFile);

    // Вывод дерева разбора
    outputFile << "ДЕРЕВО РАЗБОРА\n";
    parseTree->print(outputFile);
    outputFile << "\n";

    // Семантический анализ + постфиксная запись (ОПН)
    SemanticAnalyzer semantic(outputFile);
    semantic.analyze(parseTree);

    delete parseTree;
    outputFile.close();

    std::cout << "Анализ завершен. Результаты записаны в " << outputFileName << "\n";
    return 0;
}