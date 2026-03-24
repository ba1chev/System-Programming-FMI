#pragma once

#include <iostream>


template <class T>
class HeterogeneousContainer {
private:
    T** data = nullptr;
    size_t size = 0;
    size_t capacity = 0;

    void setSize(size_t size);
    void setCapacity(size_t capacity);

    size_t neededCapacity(size_t currentSize);
    void resize(size_t newCapacity);
    void copyFrom(const HeterogeneousContainer& other);
    void moveTo(HeterogeneousContainer&& other) noexcept;
    void free();

public:
    HeterogeneousContainer();
    HeterogeneousContainer(size_t capacity);
    HeterogeneousContainer(const T* const* data, size_t size);
    HeterogeneousContainer(const HeterogeneousContainer& other);
    HeterogeneousContainer(HeterogeneousContainer&& other) noexcept;
    HeterogeneousContainer& operator = (const HeterogeneousContainer& other);
    HeterogeneousContainer& operator = (HeterogeneousContainer&& other) noexcept;
    ~HeterogeneousContainer();

    void push_back(const T* element);
    void pop_back();
    size_t getSize() const;
    size_t getCapacity() const;

    const T* operator [] (size_t index) const;
    T* operator [] (size_t index);

    template <class U>
    friend std::istream& operator >> (std::istream& is, HeterogeneousContainer<U>& vector);
    template <class U>
    friend std::ostream& operator << (std::ostream& os, const HeterogeneousContainer<U>& vector);
};

template <class T>
HeterogeneousContainer<T>::HeterogeneousContainer() {
    this->setCapacity(8);
    this->setSize(0);
    this->data = new T* [this->capacity] {nullptr};
}

template <class T>
HeterogeneousContainer<T>::HeterogeneousContainer(size_t capacity) {
    this->setCapacity(capacity);
    this->setSize(0);
    this->data = new T* [this->capacity] {nullptr};
}

template <class T>
HeterogeneousContainer<T>::HeterogeneousContainer(const T* const* data, size_t size) {
    if (!data) {
        throw std::runtime_error("Nullptr detected");
    }

    this->setCapacity(this->neededCapacity(size));
    this->setSize(size);

    for (size_t i = 0; i < this->size; i++) {
        if (data[i] == nullptr) {
            throw std::runtime_error("Nullptr detected");
        }
    }

    this->data = new T* [this->capacity] {nullptr};

    for (size_t i = 0; i < this->size; i++) {
        if (data[i] != nullptr) {
            this->data[i] = data[i]->clone();
        }
    }
}

template <class T>
HeterogeneousContainer<T>::HeterogeneousContainer(const HeterogeneousContainer& other) {
    this->copyFrom(other);
}

template <class T>
HeterogeneousContainer<T>::HeterogeneousContainer(HeterogeneousContainer&& other) noexcept {
    this->moveTo(std::move(other));
}

template <class T>
HeterogeneousContainer<T>& HeterogeneousContainer<T>::operator = (const HeterogeneousContainer& other) {
    if (this != &other) {
        this->free();
        this->copyFrom(other);
    }
    return *this;
}

template <class T>
HeterogeneousContainer<T>& HeterogeneousContainer<T>::operator = (HeterogeneousContainer&& other) noexcept {
    if (this != &other) {
        this->free();
        this->moveTo(std::move(other));
    }
    return *this;
}

template <class T>
HeterogeneousContainer<T>::~HeterogeneousContainer() {
    this->free();
}

template <class T>
void HeterogeneousContainer<T>::push_back(const T* element) {
    if (!element) {
        throw std::runtime_error("Nullptr detected");
    }
    if (this->size == this->capacity) {
        this->resize(this->neededCapacity(this->size));
    }

    this->data[this->size] = element->clone();
    this->size += 1;
}

template <class T>
void HeterogeneousContainer<T>::pop_back() {
    if (this->size == 0) {
        throw std::out_of_range("Vector is empty");
    }

    delete this->data[this->size - 1];
    this->data[this->size - 1] = nullptr;
    this->size -= 1;
}

template <class T>
size_t HeterogeneousContainer<T>::getSize() const {
    return this->size;
}

template <class T>
size_t HeterogeneousContainer<T>::getCapacity() const {
    return this->capacity;
}

template <class T>
const T* HeterogeneousContainer<T>::operator [] (size_t index) const {
    if (index >= this->size) {
        throw std::out_of_range("Index is out of range");
    }
    return this->data[index];
}

template <class T>
T* HeterogeneousContainer<T>::operator [] (size_t index) {
    if (index >= this->size) {
        throw std::out_of_range("Index is out of range");
    }
    return this->data[index];
}

template <class T>
std::istream& operator >> (std::istream& is, HeterogeneousContainer<T>& hContainer) {
    size_t size = 0;
    is >> size;

    T** data = new T* [size] {nullptr};
    for (size_t i = 0; i < size; i++) {
        is >> data[i];
    }
    
    hContainer = HeterogeneousContainer<T>(data, size);
    delete[] data;
    data = nullptr;

    return is;
}

template <class T>
std::ostream& operator << (std::ostream& os, const HeterogeneousContainer<T>& hContainer) {
    for (size_t i = 0; i < hContainer.getSize(); i++) {
        if (i != hContainer.getSize() - 1) {
            os << *hContainer[i] << " ";
        } else {
            os << *hContainer[i];
        }
    }
    
    return os;
}

template <class T>
void HeterogeneousContainer<T>::setSize(size_t size) {
    this->size = size;
}

template <class T>
void HeterogeneousContainer<T>::setCapacity(size_t capacity) {
    if (capacity == 0) {
        throw std::runtime_error("Capacity must be greater than zero");
    }
    this->capacity = capacity;
}

template <class T>
size_t HeterogeneousContainer<T>::neededCapacity(size_t currentSize) {
    size_t capacity = 1;
    while (capacity <= currentSize) {
        capacity <<= 1;
    }
    return capacity;
}

template <class T>
void HeterogeneousContainer<T>::resize(size_t newCapacity) {
    if (newCapacity <= this->capacity) {
        throw std::runtime_error("Newcapacity must be greater than old capacity");
    }

    T** newData = new T* [newCapacity] {nullptr};
    for (size_t i = 0; i < this->size; i++) {
        newData[i] = this->data[i];
        this->data[i] = nullptr;
    }
    
    delete[] this->data;
    this->data = newData;
    this->capacity = newCapacity;
}

template <class T>
void HeterogeneousContainer<T>::copyFrom(const HeterogeneousContainer& other) {
    this->data = new T* [other.getCapacity()] {nullptr};
    this->setSize(other.getSize());
    this->setCapacity(other.getCapacity());

    for (size_t i = 0; i < this->size; i++) {
        this->data[i] = other.data[i]->clone();
    }
}

template <class T>
void HeterogeneousContainer<T>::moveTo(HeterogeneousContainer&& other) noexcept {
    this->data = other.data;
    this->size = other.size;
    this->capacity = other.capacity;

    other.data = nullptr;
    other.size = 0;
    other.capacity = 0;
}

template <class T>
void HeterogeneousContainer<T>::free() {
    if (this->data) {
        for (size_t i = 0; i < this->size; i++) {
            if (this->data[i] != nullptr) {
                delete this->data[i];
                this->data[i] = nullptr;
            }
        }
    }
    
    delete[] this->data;
    this->data = nullptr;
    this->size = 0;
    this->capacity = 0;
}