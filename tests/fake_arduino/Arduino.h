// Just enough of Arduino to run sensors.h on a computer.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
class String : public std::string {
 public:
  String(const char* s = "") : std::string(s) {}
  String(const std::string& s) : std::string(s) {}
  String operator+(size_t n) const { return std::string(*this) + std::to_string(n); }
  bool isEmpty() const { return empty(); }
};
inline uint32_t& fakeMillis() { static uint32_t now = 0; return now; }
inline uint32_t millis() { return fakeMillis(); }
