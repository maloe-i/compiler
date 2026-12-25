#ifndef MYSTRING_H
#define MYSTRING_H

#include <iostream>

class MyString {
private:
    char* data;
    int length;
    int capacity;

    void allocateAndCopy(const char* str, int len) {
        capacity = (len + 1 > 16) ? (len + 1) : 16;
        data = new char[capacity];
        for (int i = 0; i < len; ++i) {
            data[i] = str[i];
        }
        data[len] = '\0';
        length = len;
    }

    static int calcLength(const char* str) {
        if (!str) return 0;
        int len = 0;
        while (str[len] != '\0') {
            ++len;
        }
        return len;
    }

public:
    MyString() : data(nullptr), length(0), capacity(0) {
        allocateAndCopy("", 0);
    }

    MyString(const char* str) : data(nullptr), length(0), capacity(0) {
        int len = calcLength(str);
        allocateAndCopy(str ? str : "", len);
    }

    MyString(const MyString& other) : data(nullptr), length(0), capacity(0) {
        allocateAndCopy(other.data, other.length);
    }

    MyString& operator=(const MyString& other) {
        if (this != &other) {
            delete[] data;
            allocateAndCopy(other.data, other.length);
        }
        return *this;
    }

    ~MyString() {
        delete[] data;
    }

    void pushBack(char c) {
        if (length + 1 >= capacity) {
            int newCapacity = capacity * 2;
            char* newData = new char[newCapacity];
            for (int i = 0; i < length; ++i) {
                newData[i] = data[i];
            }
            delete[] data;
            data = newData;
            capacity = newCapacity;
        }
        data[length] = c;
        ++length;
        data[length] = '\0';
    }

    int size() const { return length; }
    const char* c_str() const { return data; }
    char operator[](int index) const { return data[index]; }

    bool operator==(const MyString& other) const {
        if (length != other.length) return false;
        for (int i = 0; i < length; ++i) {
            if (data[i] != other.data[i]) return false;
        }
        return true;
    }

    bool operator==(const char* other) const {
        int otherLen = calcLength(other);
        if (length != otherLen) return false;
        for (int i = 0; i < length; ++i) {
            if (data[i] != other[i]) return false;
        }
        return true;
    }

    friend std::ostream& operator<<(std::ostream& os, const MyString& str) {
        os << str.data;
        return os;
    }
};

#endif