#pragma once
#include <cstddef>
#include <stdexcept>
#include <string>

class Cardinal {
public:
  bool isInfinite;
  size_t finiteValue;

  Cardinal() : isInfinite(true), finiteValue(0) {}
  Cardinal(size_t val) : isInfinite(false), finiteValue(val) {}

  size_t getValue() const {
    if (isInfinite)
      throw std::logic_error("Cardinal is infinite");
    return finiteValue;
  }

  bool operator==(const Cardinal &other) const {
    if (isInfinite != other.isInfinite)
      return false;
    if (isInfinite)
      return true;
    return finiteValue == other.finiteValue;
  }

  std::string toString() const {
    if (isInfinite)
      return "Infinity";
    return std::to_string(finiteValue);
  }
};