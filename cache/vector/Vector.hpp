#pragma once

#include <iostream>


template <class T>
class Vector {
private:
    T* data = nullptr;
    size_t size = 0;
    size_t capacity = 0;

    void setSize(size_t size);
    void setCapacity(size_t capacity);

    size_t neededCapacity(size_t currentSize);
    void resize(size_t newCapacity);
    void copyFrom(const Vector& other);
    void moveTo(Vector&& other) noexcept;
    void free();

public:
    Vector();
    Vector(size_t capacity);
    Vector(const T* data, size_t size);
    Vector(const Vector& other);
    Vector(Vector&& other) noexcept;
    Vector& operator = (const Vector& other);
    Vector& operator = (Vector&& other) noexcept;
    ~Vector();

    void push_back(const T& element);
    void push_back(T&& element) noexcept;
    void pop_back();
    size_t getSize() const;
    size_t getCapacity() const;

    const T& operator [] (size_t index) const;
    T& operator [] (size_t index);

    template <class U>
    friend std::istream& operator >> (std::istream& is, Vector<U>& vector);
    template <class U>
    friend std::ostream& operator << (std::ostream& os, const Vector<U>& vector);
};

template <class T>
Vector<T>::Vector() {
    this->setSize(0);
    this->setCapacity(8);
    this->data = new T[this->capacity] {};
}

template <class T>
Vector<T>::Vector(size_t capacity) {
    this->setSize(0);
    this->setCapacity(capacity);
    this->data = new T[this->capacity] {};
}

template <class T>
Vector<T>::Vector(const T* data, size_t size) {
    if (!data) {
        throw std::runtime_error("Nullptr detected");
    }

    this->setSize(size);
    this->setCapacity(this->neededCapacity(this->size));
    this->data = new T[this->capacity] {};

    for (size_t i = 0; i < this->size; i++) {
        this->data[i] = data[i];
    }
}

template <class T>
Vector<T>::Vector(const Vector& other) {
    this->copyFrom(other);
}

template <class T>
Vector<T>::Vector(Vector&& other) noexcept {
    this->moveTo(std::move(other));
}

template <class T>
Vector<T>& Vector<T>::operator = (const Vector& other) {
    if (this != &other) {
        this->free();
        this->copyFrom(other);
    }
    return *this;
}

template <class T>
Vector<T>& Vector<T>::operator = (Vector&& other) noexcept {
    if (this != &other) {
        this->free();
        this->moveTo(std::move(other));
    }
    return *this;   
}

template <class T>
Vector<T>::~Vector() {
    this->free();
}

template <class T>
void Vector<T>::push_back(const T& element) {
    if (this->size == this->capacity) {
        this->resize(this->neededCapacity(this->size));
    }

    this->data[this->size] = element;
    this->size += 1;
}

template <class T>
void Vector<T>::push_back(T&& element) noexcept {
    if (this->size == this->capacity) {
        this->resize(this->neededCapacity(this->size));
    }

    this->data[this->size] = std::move(element);
    this->size += 1;    
}

template <class T>
void Vector<T>::pop_back() {
    if (this->size == 0) {
        throw std::out_of_range("Vector is empty");
    }
    this->size -= 1;
}

template <class T>
size_t Vector<T>::getSize() const {
    return this->size;
}

template <class T>
size_t Vector<T>::getCapacity() const {
    return this->capacity;
}

template <class T>
const T& Vector<T>::operator [] (size_t index) const {
    if (index >= this->size) {
        throw std::out_of_range("Index is out of range");
    }
    return this->data[index];
}

template <class T>
T& Vector<T>::operator [] (size_t index) {
    if (index >= this->size) {
        throw std::out_of_range("Index is out of range");
    }
    return this->data[index];
}

template <class T>
std::istream& operator >> (std::istream& is, Vector<T>& vector) {
    size_t size = 0;
    is >> size;

    T* data = new T[size] {};
    for (size_t i = 0; i < size; i++) {
        is >> data[i];
    }
    
    vector = Vector<T>(data, size);
    delete[] data;
    data = nullptr;

    return is;
}

template <class T>
std::ostream& operator << (std::ostream& os, const Vector<T>& vector) {
    for (size_t i = 0; i < vector.getSize(); i++) {
        if (i != vector.getSize() - 1) {
            os << vector[i] << " ";
        } else {
            os << vector[i];
        }
    }
    
    return os;
}

template <class T>
void Vector<T>::setSize(size_t size) {
    this->size = size;
}

template <class T>
void Vector<T>::setCapacity(size_t capacity) {
    if (capacity == 0) {
        throw std::runtime_error("Capacity must be greater than zero");
    }
    this->capacity = capacity;
}

template <class T>
size_t Vector<T>::neededCapacity(size_t currentSize) {
    size_t capacity = 1;
    while (capacity <= currentSize) {
        capacity <<= 1;
    }
    return capacity;
}

template <class T>
void Vector<T>::resize(size_t newCapacity) {
    if (newCapacity <= this->capacity) {
        throw std::runtime_error("Newcapacity must be greater than old capacity");
    }

    T* newData = new T[newCapacity] {};
    for (size_t i = 0; i < this->size; i++) {
        newData[i] = this->data[i];
    }
    
    delete[] this->data;
    this->data = newData;
    this->capacity = newCapacity;
}

template <class T>
void Vector<T>::copyFrom(const Vector& other) {
    this->setSize(other.getSize());
    this->setCapacity(other.getCapacity());
    this->data = new T[this->capacity] {};

    for (size_t i = 0; i < this->size; i++) {
        this->data[i] = other.data[i];
    }
}

template <class T>
void Vector<T>::moveTo(Vector&& other) noexcept {
    this->data = other.data;
    this->size = other.size;
    this->capacity = other.capacity;

    other.data = nullptr;
    other.size = 0;
    other.capacity = 0;
}

template <class T>
void Vector<T>::free() {
    delete[] this->data;
    this->data = nullptr;
    this->size = 0;
    this->capacity = 0;
}