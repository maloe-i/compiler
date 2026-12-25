#ifndef DYNAMICARRAY_H
#define DYNAMICARRAY_H

template <typename T>
class DynamicArray {
private:
    T* items;
    int count;
    int capacity;

    void resize(int newCapacity) {
        T* newItems = new T[newCapacity];
        for (int i = 0; i < count; ++i) {
            newItems[i] = items[i];
        }
        delete[] items;
        items = newItems;
        capacity = newCapacity;
    }

public:
    DynamicArray() : count(0), capacity(16) {
        items = new T[capacity];
    }

    DynamicArray(const DynamicArray& other) : count(other.count), capacity(other.capacity) {
        items = new T[capacity];
        for (int i = 0; i < count; ++i) {
            items[i] = other.items[i];
        }
    }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            delete[] items;
            count = other.count;
            capacity = other.capacity;
            items = new T[capacity];
            for (int i = 0; i < count; ++i) {
                items[i] = other.items[i];
            }
        }
        return *this;
    }

    ~DynamicArray() {
        delete[] items;
    }

    void pushBack(const T& item) {
        if (count >= capacity) {
            resize(capacity * 2);
        }
        items[count++] = item;
    }

    int size() const {
        return count;
    }
    const T& operator[](int index) const {
        return items[index];
    }
    T& operator[](int index) {
        return items[index];
    }
};

#endif