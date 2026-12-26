// The words for settings and readings, checked against what every product has. Runs on a computer: tests/run.sh
#include <cstdio>
#include <cstdlib>
#include <string>

#include "../firmware/receiver/product_guide.h"
#include "product_settings.h"

using namespace sensorlink;
static int failures = 0;
#define CHECK(x, what) do { if (!(x)) { std::printf("FAILED line %d: %s (%s)\n", __LINE__, #x, std::string(what).c_str()); failures++; } } while (0)

// "0=Off|1=On" has 0 and 1
static bool isChoice(const char* choices, int32_t value) {
  const std::string all = std::string("|") + choices + "|", v = std::to_string(value);
  return all.find("|" + v + "=") != std::string::npos || all.find("|" + v + "|") != std::string::npos;
}

int main() {
  // Every product has a page to go to, and is in the list once
  for (const ProductKind& p : kProducts) {
    int n = 0;
    for (const guide::Product& g : guide::kGuides) n += g.code == p.code && g.repository;
    CHECK(n == (p.code == kStarDeltaProduct || p.code == kDriveProduct ? 0 : 1), p.name);  // those have no public repository yet
  }

  for (const guide::Setting& s : guide::kSettings) {
    const SettingKind* k = settingKind(s.code);
    CHECK(k, std::to_string(s.code));
    if (!k) continue;
    const std::string at = std::string(k->name) + " of product " + std::to_string(s.product);
    CHECK(s.product == 0 || guide::product(s.product) || s.product >= kStarDeltaProduct, at);
    CHECK(s.per >= 1, at);
    CHECK(s.per == 1 || (s.label && s.unit), at);
    CHECK(s.per == 1 || !k->sameAsValue, at);  // "Use the reading of now" puts in the reading as it is
    CHECK((s.lowest == 0 && s.highest == 0) || (s.lowest < s.highest && s.lowest >= k->lowest && s.highest <= k->highest), at);
    int n = 0;
    for (const guide::Setting& other : guide::kSettings) n += other.product == s.product && other.code == s.code;
    CHECK(n == 1, at);
  }

  for (const guide::Reading& r : guide::kReadings) {
    const ValueKind* k = valueKind(r.code);
    CHECK(k && guide::product(r.product), r.label);
    CHECK(std::string(r.label).size() <= (k && k->alarm ? 21u : 24u), r.label);  // an alarm has to fit on the display
    int n = 0;
    for (const guide::Reading& other : guide::kReadings) n += other.product == r.product && other.code == r.code && other.which == r.which;
    CHECK(n == 1, r.label);
  }

  // What the products really have
  for (const Has& p : kProductSettings) {
    for (const Item& item : p.settings) {
      if (!item.code) continue;
      const SettingKind* k = settingKind(item.code);
      const std::string at = std::string(k ? k->name : "?") + " of " + productName(p.product);
      const guide::Setting s = guide::setting(p.product, item.code);
      CHECK(k && s.label && s.unit, at);
      CHECK(item.value >= s.lowest && item.value <= s.highest, at);
      CHECK(!s.choices || isChoice(s.choices, item.value), at);
      // These mean something else in each product, so each needs its own words
      bool own = false;
      for (const guide::Setting& g : guide::kSettings) own |= g.product == p.product && g.code == item.code;
      const bool vague = item.code == kThreshold || item.code == kOffset || item.code == kProbeType || item.code == kHoldMin || item.code == kSwitchOn;
      CHECK(own || !vague || p.product == kPlugProduct || p.product == kSwitchProduct, at);
    }
  }

  // A few by hand
  CHECK(guide::setting(kGasProduct, kEmptyWeightG).per == 1000, "kg");
  CHECK(guide::setting(kSoilProduct, kThreshold).highest == 100, "soil");
  CHECK(guide::setting(999, kThreshold).highest == 1000000 && std::string(guide::setting(999, kThreshold).label) == "Threshold", "unknown product");
  CHECK(std::string(guide::setting(1, 250).label) == "Setting", "unknown setting");
  Report r;
  r.values.add(kCooling, 80);
  r.values.add(kTemperature, 260);
  r.values.add(kTemperature, 180);
  CHECK(std::string(guide::reading(kAcProduct, r, 1)) == "Air going in" && std::string(guide::reading(kAcProduct, r, 2)) == "Air coming out", "AC");
  CHECK(std::string(guide::reading(999, r, 1)) == "Temperature", "unknown product");

  CHECK(!guide::said({kTemperature, 5}) && std::string(guide::said({kDirection, -1})) == "Backward" && std::string(guide::said({kRefusedWhy, kResting})) == whyText(kResting), "said");

  std::printf(failures ? "%d checks failed\n" : "Words for every product: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
