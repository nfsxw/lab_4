#include "ArraySequence.hpp"
#include "LazySequence.hpp"
#include "ListSequence.hpp"
#include "ReadOnlyStream.hpp"
#include "WriteOnlyStream.hpp"
#include "tests.h"
#include <cmath>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <string>

int squareRule(int index) { return index * index; }
int fibonacciRule(const ArraySequence<int> &prev) {
  if (prev.getSize() == 0)
    return 0;
  if (prev.getSize() == 1)
    return 1;
  return prev.get(prev.getSize() - 1) + prev.get(prev.getSize() - 2);
}

std::string intToStringSerializer(int val) { return std::to_string(val); }
int stringToIntDeserializer(const std::string &s) { return std::stoi(s); }

template <typename T> void printSequence(Sequence<T> *seq) {
  if (!seq) {
    std::cout << "(null)\n";
    return;
  }
  int size = seq->getSize();
  std::cout << "[ ";
  for (int i = 0; i < size; ++i) {
    std::cout << seq->get(i);
    if (i < size - 1)
      std::cout << ", ";
  }
  std::cout << "]\n";
}

int readInt(const std::string &prompt) {
  int val;
  while (true) {
    std::cout << prompt;
    if (std::cin >> val)
      return val;
    std::cin.clear();
    std::cin.ignore(10000, '\n');
    std::cout << "Invalid input, enter an integer.\n";
  }
}

void lazySequenceMenu() {
  std::cout << "\n--- Lazy Sequence Demo ---\n";
  std::cout << "1. Infinite Squares (0, 1, 4, 9...)\n";
  std::cout << "2. Finite Fibonacci (first N elements)\n";
  std::cout << "3. Back to main menu\n";

  int choice = readInt("Choice: ");

  if (choice == 1) {
    std::function<int(int)> rule = &squareRule;
    auto squares = new LazySequence<int>(rule);
    int count = readInt("How many elements to materialize? ");
    std::cout << "First " << count << " squares: ";
    for (int i = 0; i < count; ++i)
      std::cout << squares->get(i) << " ";
    std::cout << "\nMaterialized count in memory: "
              << squares->getMaterializedCount() << "\n";
    delete squares;
  } else if (choice == 2) {
    int n = readInt("Enter N for Fibonacci length: ");
    std::function<int(const ArraySequence<int> &)> rule = &fibonacciRule;
    auto fib = new LazySequence<int>(rule, Cardinal(n));
    std::cout << "Fibonacci sequence: ";
    for (int i = 0; i < n; ++i)
      std::cout << fib->get(i) << " ";
    std::cout << "\n";
    delete fib;
  }
}

void streamMenu() {
  std::cout << "\n--- Stream Demo ---\n";
  std::cout << "1. Write numbers to file via Stream\n";
  std::cout << "2. Read numbers from file via Stream\n";
  std::cout << "3. Back to main menu\n";

  int choice = readInt("Choice: ");
  std::string filename = "stream_test.txt";

  if (choice == 1) {
    WriteOnlyStream<int> fileStream(filename, &intToStringSerializer);
    int count = readInt("How many numbers to write? ");
    for (int i = 0; i < count; ++i) {
      int val = readInt("Value: ");
      fileStream.Write(val);
    }
    fileStream.Close();
    std::cout << "Data written to " << filename << "\n";
  } else if (choice == 2) {
    try {
      ReadOnlyStream<int> fileStream(filename, &stringToIntDeserializer);
      std::cout << "Reading from file: ";
      while (!fileStream.IsEndOfStream())
        std::cout << fileStream.Read() << " ";
      std::cout << "\n";
      fileStream.Close();
    } catch (const std::exception &e) {
      std::cout << "Error reading file: " << e.what() << "\n";
    }
  }
}

//Сбор статистики потока в режиме онлайн

void statisticsMenu() {
  std::cout << "\n--- Online Statistics (Variant 4) ---\n";
  std::cout << "Calculate Mean and Variance of a stream without loading it "
               "into memory.\n";
  std::cout << "1. From File\n";
  std::cout << "2. From LazySequence (Squares)\n";
  std::cout << "3. From LazySequence (Fibonacci)\n";
  std::cout << "4. Back to main menu\n";

  int choice = readInt("Choice: ");
  if (choice == 4)
    return;

  size_t limit = readInt("Enter max elements to process (e.g., 1000000): ");

  ReadOnlyStream<int> *stream = nullptr;
  std::string filename = "stream_test.txt";

  if (choice == 1) {
    stream = new ReadOnlyStream<int>(filename, &stringToIntDeserializer);
  } else if (choice == 2) {
    std::function<int(int)> rule = &squareRule;
    auto seq = new LazySequence<int>(rule);
    stream = new ReadOnlyStream<int>(seq);
  } else if (choice == 3) {
    std::function<int(const ArraySequence<int> &)> rule = &fibonacciRule;
    auto seq = new LazySequence<int>(rule); // Бесконечная
    stream = new ReadOnlyStream<int>(seq);
  } else {
    std::cout << "Invalid choice.\n";
    return;
  }

  // Алгоритм Велфорда для онлайн-вычисления среднего и дисперсии
  size_t count = 0;
  double mean = 0.0;
  double m2 = 0.0;

  std::cout << "\nProcessing stream...\n";
  size_t reportInterval = limit / 10;
  if (reportInterval == 0)
    reportInterval = 1;

  try {
    while (!stream->IsEndOfStream() && count < limit) {
      double x = stream->Read();
      count++;
      double delta = x - mean;
      mean += delta / count;
      double delta2 = x - mean;
      m2 += delta * delta2;

      if (count % reportInterval == 0) {
        double variance = (count > 1) ? (m2 / (count - 1)) : 0.0;
        std::cout << "Processed: " << count << " | Mean: " << mean
                  << " | Variance: " << variance << "\n";
      }
    }

    double finalVariance = (count > 1) ? (m2 / (count - 1)) : 0.0;
    std::cout << "\n--- Final Results ---\n";
    std::cout << "Total elements processed: " << count << "\n";
    std::cout << "Mean: " << mean << "\n";
    std::cout << "Variance: " << finalVariance << "\n";
    std::cout << "Std Dev: " << std::sqrt(finalVariance) << "\n";
  } catch (const std::exception &e) {
    std::cout << "Stream error: " << e.what() << "\n";
  }

  delete stream;
}

int main() {
  while (true) {
    std::cout << "\n=== Lab 4: Lazy Sequences & Streams ===\n";
    std::cout << "1. Lazy Sequence Demo\n";
    std::cout << "2. Stream Demo\n";
    std::cout << "3. Online Statistics (Thematic Task)\n";
    std::cout << "4. Run all tests\n";
    std::cout << "5. Exit\n";

    int choice = readInt("Choice: ");

    if (choice == 1)
      lazySequenceMenu();
    else if (choice == 2)
      streamMenu();
    else if (choice == 3)
      statisticsMenu();
    else if (choice == 4)
      runAllTests();
    else if (choice == 5)
      break;
    else
      std::cout << "Unknown command.\n";
  }
  return 0;
}