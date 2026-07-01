#pragma once
#include "LazySequence.hpp"
#include "Sequence.hpp"
#include <fstream>
#include <functional>
#include <stdexcept>
#include <string>

template <class T> class ReadOnlyStream {
private:
  LazySequence<T> *lazySource;
  Sequence<T> *memorySource;
  std::ifstream *fileSource;
  std::function<T(std::string)> deserializer;

  enum class SourceType { Lazy, Memory, File };
  SourceType type;

  size_t position;
  bool isOpen;

public:
  ReadOnlyStream(LazySequence<T> *seq)
      : lazySource(seq), memorySource(nullptr), fileSource(nullptr),
        deserializer(nullptr), type(SourceType::Lazy), position(0),
        isOpen(true) {}

  ReadOnlyStream(Sequence<T> *seq)
      : lazySource(nullptr), memorySource(seq), fileSource(nullptr),
        deserializer(nullptr), type(SourceType::Memory), position(0),
        isOpen(true) {}

  ReadOnlyStream(const std::string &filename,
                 std::function<T(std::string)> deser)
      : lazySource(nullptr), memorySource(nullptr), fileSource(nullptr),
        deserializer(deser), type(SourceType::File), position(0),
        isOpen(false) {
    fileSource = new std::ifstream(filename);
    if (fileSource->is_open())
      isOpen = true;
  }

  bool IsEndOfStream() const {
    if (!isOpen)
      return true;
    if (type == SourceType::Lazy) {
      return !lazySource->getLengthCardinal().isInfinite &&
             position >= lazySource->getLengthCardinal().finiteValue;
    }
    if (type == SourceType::Memory) {
      return position >= static_cast<size_t>(memorySource->getSize());
    }
    if (type == SourceType::File) {
      return fileSource->peek() == std::ifstream::traits_type::eof();
    }
    return true;
  }

  T Read() {
    if (IsEndOfStream())
      throw std::runtime_error("EndOfStream");

    T val;
    if (type == SourceType::Lazy) {
      val = lazySource->get(position);
    } else if (type == SourceType::Memory) {
      val = memorySource->get(position);
    } else if (type == SourceType::File) {
      std::string line;
      if (!std::getline(*fileSource, line)) {
        if (fileSource->eof())
          throw std::runtime_error("EndOfStream");
        throw std::runtime_error("Read error");
      }
      val = deserializer(line);
    }
    position++;
    return val;
  }

  size_t GetPosition() const { return position; }

  bool IsCanSeek() const { return true; }

  void Seek(size_t index) {
    if (type == SourceType::File) {
      if (index < position) {
        fileSource->clear();
        fileSource->seekg(0, std::ios::beg);
        position = 0;
      }

      while (position < index) {
        std::string line;
        if (!std::getline(*fileSource, line)) {
          throw std::out_of_range("Seek: index out of file bounds");
        }
        position++;
      }
    } else if (type == SourceType::Memory) {
      if (index > static_cast<size_t>(memorySource->getSize())) {
        throw std::out_of_range("Seek: index out of memory bounds");
      }
      position = index;
    } else if (type == SourceType::Lazy) {
      if (!lazySource->getLengthCardinal().isInfinite &&
          index >= lazySource->getLengthCardinal().finiteValue) {
        throw std::out_of_range("Seek: index out of lazy bounds");
      }
      position = index;
    }
  }

  void Open() { isOpen = true; }

  void Close() {
    isOpen = false;
    if (fileSource) {
      fileSource->close();
    }
  }

  ~ReadOnlyStream() {
    Close();
    if (fileSource)
      delete fileSource;
  }
};