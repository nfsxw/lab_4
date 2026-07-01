#pragma once
#include "ArraySequence.hpp"
#include "Cardinal.hpp"
#include "Sequence.hpp"
#include <functional>
#include <stdexcept>

template <class T> class LazySequence : public Sequence<T> {
private:
  std::function<T(int)> simpleRule;
  std::function<T(const ArraySequence<T> &)> complexRule;

  ArraySequence<T> cache;
  Cardinal length;
  bool isComplex;

  void ensureMaterialized(int index) const {
    while (cache.getSize() <= index) {
      int currentIndex = cache.getSize();
      T nextVal;

      if (isComplex) {
        nextVal = complexRule(cache);
      } else {
        nextVal = simpleRule(currentIndex);
      }

      const_cast<LazySequence<T> *>(this)->cache.append(nextVal);
    }
  }

public:
  LazySequence(std::function<T(int)> rule, Cardinal len = Cardinal())
      : simpleRule(rule), length(len), isComplex(false) {}

  LazySequence(std::function<T(const ArraySequence<T> &)> rule,
               Cardinal len = Cardinal())
      : complexRule(rule), length(len), isComplex(true) {}

  LazySequence(const T *items, int count) : length(count), isComplex(false) {
    for (int i = 0; i < count; ++i) {
      cache.append(items[i]);
    }
    simpleRule = [](int) -> T {
      throw std::logic_error("No generator defined");
    };
  }

  const T &get(int index) const override {
    if (index < 0)
      throw std::out_of_range("Index out of range (negative)");
    if (!length.isInfinite && index >= static_cast<int>(length.finiteValue)) {
      throw std::out_of_range("Index exceeds finite length of LazySequence");
    }
    ensureMaterialized(index);
    return cache.get(index);
  }

  int getSize() const override {
    if (length.isInfinite)
      throw std::logic_error("Size is infinite");
    return static_cast<int>(length.finiteValue);
  }

  Cardinal getLengthCardinal() const { return length; }

  size_t getMaterializedCount() const { return cache.getSize(); }

  const T &getFirst() const override { return get(0); }

  const T &getLast() const override {
    if (length.isInfinite)
      throw std::logic_error("No last element in infinite sequence");
    return get(static_cast<int>(length.finiteValue) - 1);
  }

  void set(const T &value, int index) override {
    ensureMaterialized(index);
    const_cast<ArraySequence<T> &>(cache).set(value, index);
  }

  void append(const T &value) override {
    if (!length.isInfinite) {
      cache.append(value);
      length.finiteValue++;
    } else {
      throw std::logic_error(
          "Cannot append to infinite generated sequence directly");
    }
  }

  void prepend(const T &) override {
    throw std::logic_error(
        "Prepend not supported for generated lazy sequences directly.");
  }

  void insertAt(const T &, int) override {
    throw std::logic_error(
        "InsertAt not supported directly for generated sequences.");
  }

  void removeAt(int) override {
    throw std::logic_error(
        "RemoveAt not supported directly for generated sequences.");
  }

  Sequence<T> *getSubsequence(int start, int end) const override {
    if (start < 0 || end < start)
      throw std::out_of_range("Invalid indices");
    if (!length.isInfinite && end >= static_cast<int>(length.finiteValue))
      throw std::out_of_range("End index out of range");

    auto *res = new ArraySequence<T>();
    for (int i = start; i <= end; ++i) {
      res->append(get(i));
    }
    return res;
  }

  Sequence<T> *concat(const Sequence<T> &other) const override {
    if (length.isInfinite) {
      throw std::logic_error("Cannot concat after infinite sequence");
    }

    auto *res = new ArraySequence<T>();
    for (int i = 0; i < getSize(); ++i) {
      res->append(get(i));
    }
    for (int i = 0; i < other.getSize(); ++i) {
      res->append(other.get(i));
    }
    return res;
  }

  ~LazySequence() override {}
};