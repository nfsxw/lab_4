#pragma once
#include "Sequence.hpp"
#include <fstream>
#include <functional>
#include <string>

template <class T> class WriteOnlyStream {
private:
  Sequence<T> *targetSeq;
  std::ofstream *fileTarget;
  std::function<std::string(T)> serializer;

  enum class TargetType { Sequence, File };
  TargetType type;

  size_t position;
  bool isOpen;

public:
  WriteOnlyStream(Sequence<T> *seq)
      : targetSeq(seq), fileTarget(nullptr), serializer(nullptr),
        type(TargetType::Sequence), position(0), isOpen(true) {}

  WriteOnlyStream(const std::string &filename,
                  std::function<std::string(T)> ser)
      : targetSeq(nullptr), fileTarget(nullptr), serializer(ser),
        type(TargetType::File), position(0), isOpen(false) {
    fileTarget = new std::ofstream(filename);
    if (fileTarget->is_open())
      isOpen = true;
  }

  size_t GetPosition() const { return position; }

  void Write(T item) {
    if (!isOpen)
      throw std::runtime_error("Stream is closed");

    if (type == TargetType::Sequence) {
      targetSeq->append(item);
    } else if (type == TargetType::File) {
      *fileTarget << serializer(item) << std::endl;
    }
    position++;
  }

  void Open() { isOpen = true; }

  void Close() {
    isOpen = false;
    if (fileTarget) {
      fileTarget->flush();
      fileTarget->close();
    }
  }

  ~WriteOnlyStream() {
    Close();
    if (fileTarget)
      delete fileTarget;
  }
};