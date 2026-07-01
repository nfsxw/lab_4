#include <cassert>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <string>

#include "ArraySequence.hpp"
#include "LazySequence.hpp"
#include "ReadOnlyStream.hpp"
#include "WriteOnlyStream.hpp"

int testsPassed = 0;
int testsFailed = 0;

void printTestResult(const std::string &testName, bool passed) {
  const int width = 80;
  std::cout << std::left << " - " << std::setw(width) << testName;
  if (passed)
    std::cout << "\033[32m [PASSED] \033[0m" << std::endl;
  else
    std::cout << "\033[31m [FAILED] \033[0m" << std::endl;
}

template <typename T>
void assertEqual(const T &actual, const T &expected,
                 const std::string &testName) {
  if (actual == expected) {
    printTestResult(testName, true);
    ++testsPassed;
  } else {
    printTestResult(testName + " (expected: " + std::to_string(expected) +
                        ", actual: " + std::to_string(actual) + ")",
                    false);
    ++testsFailed;
  }
}

int evenNumberRule(int index) { return index * 2; }
int testFibRule(const ArraySequence<int> &prev) {
  if (prev.getSize() == 0)
    return 0;
  if (prev.getSize() == 1)
    return 1;
  return prev.get(prev.getSize() - 1) + prev.get(prev.getSize() - 2);
}
std::string testSerializer(int v) { return std::to_string(v); }
int testDeserializer(std::string s) { return std::stoi(s); }

namespace LazySequenceTests {
void testSimpleGeneration() {
  std::function<int(int)> rule = &evenNumberRule;
  auto seq = new LazySequence<int>(rule);
  assertEqual(seq->get(0), 0, "LazySeq: get(0) even numbers");
  assertEqual(seq->get(5), 10, "LazySeq: get(5) even numbers");
  assertEqual(seq->getMaterializedCount(), static_cast<size_t>(6),
              "LazySeq: materialized count");
  delete seq;
}

void testFibonacci() {
  std::function<int(const ArraySequence<int> &)> rule = &testFibRule;
  auto fib = new LazySequence<int>(rule, Cardinal(8));
  assertEqual(fib->get(7), 13, "Fib: F7");
  delete fib;
}
} // namespace LazySequenceTests

namespace StreamTests {
void testReadOnlyStreamFromSequence() {
  ArraySequence<int> seq;
  seq.append(10);
  seq.append(20);
  seq.append(30);
  ReadOnlyStream<int> stream(&seq);
  assertEqual(stream.Read(), 10, "Stream: read 1st");
  assertEqual(stream.GetPosition(), static_cast<size_t>(1), "Stream: position");
}

void testMillionElementsStream() {
  std::function<int(int)> rule = &evenNumberRule;
  auto seq = new LazySequence<int>(rule, Cardinal(1000000));
  ReadOnlyStream<int> stream(seq);

  size_t count = 0;
  while (!stream.IsEndOfStream()) {
    stream.Read();
    count++;
  }
  assertEqual(count, static_cast<size_t>(1000000),
              "Stream: read 1 million elements (Limit test)");
  delete seq;
}

void testFileSeek() {
  std::string filename = "test_seek.txt";
  {
    WriteOnlyStream<int> wStream(filename, &testSerializer);
    wStream.Write(10);
    wStream.Write(20);
    wStream.Write(30);
    wStream.Close();
  }

  ReadOnlyStream<int> rStream(filename, &testDeserializer);
  assertEqual(rStream.Read(), 10, "File Seek: read 1st");
  assertEqual(rStream.Read(), 20, "File Seek: read 2nd");

  rStream.Seek(0);
  assertEqual(rStream.GetPosition(), static_cast<size_t>(0),
              "File Seek: position after rewind");
  assertEqual(rStream.Read(), 10, "File Seek: read 1st again after rewind");

  rStream.Seek(2);
  assertEqual(rStream.Read(), 30, "File Seek: read 3rd after seek(2)");

  rStream.Close();
  std::remove(filename.c_str());
}
} // namespace StreamTests

void runAllTests() {
  std::cout << "\n========================================= TESTS "
               "============================================= "
            << std::endl;

  std::cout << "\nLazySequence:\n" << std::endl;
  {
    using namespace LazySequenceTests;
    testSimpleGeneration();
    testFibonacci();
  }

  std::cout << "\nStreams (including Limits & Seek):\n" << std::endl;
  {
    using namespace StreamTests;
    testReadOnlyStreamFromSequence();
    testFileSeek();
    std::cout << "  (Running 1,000,000 elements test, please wait...)\n";
    testMillionElementsStream();
  }

  std::cout << "\n========================================= RESULTS "
               "===========================================\n"
            << std::endl;
  std::cout << testsPassed << "/" << testsPassed + testsFailed
            << " tests passed." << std::endl;
}