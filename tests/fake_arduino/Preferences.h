#pragma once
#include <Arduino.h>
class Preferences {
 public:
  bool begin(const char*, bool, const char* = nullptr) { return true; }
  bool isKey(const char* k) { return flash().count(k) > 0; }
  size_t putBytes(const char* k, const void* d, size_t n) { flash()[k] = std::string(static_cast<const char*>(d), n); return n; }
  size_t getBytes(const char* k, void* d, size_t n) {
    const std::string& v = flash()[k];
    if (v.size() > n) return 0;
    memcpy(d, v.data(), v.size());
    return v.size();
  }
  size_t putString(const char* k, const String& s) { flash()[k] = s; return s.length(); }
  String getString(const char* k) { return flash()[k]; }
  size_t putULong(const char* k, uint32_t v) { return putBytes(k, &v, 4); }
  uint32_t getULong(const char* k) { uint32_t v = 0; getBytes(k, &v, 4); return v; }
  bool remove(const char* k) { return flash().erase(k) > 0; }
  static std::map<std::string, std::string>& flash() { static std::map<std::string, std::string> f; return f; }
};
