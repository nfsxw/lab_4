#pragma once
#include "LazySequence.hpp"

template <class T> class Generator {
private:
  LazySequence<T> *source;
  int currentIndex;

public:
  Generator(LazySequence<T> *seq) : source(seq), currentIndex(0) {}

  T GetNext() {
    try {
      T val = source->get(currentIndex);
      currentIndex++;
      return val;
    } catch (const std::out_of_range &) {
      throw std::out_of_range("End of stream/sequence reached");
    }
  }

  bool HasNext() const {
    if (source->getLengthCardinal().isInfinite)
      return true;
    return currentIndex <
           static_cast<int>(source->getLengthCardinal().finiteValue);
  }
};