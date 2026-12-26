// Checks when the receiver board beeps and lights up.
#include <cstdio>
#include <cstdlib>

#include "../firmware/receiver/warner.h"

int failures = 0;
#define CHECK(ok) do { if (!(ok)) { std::printf("Line %d failed: %s\n", __LINE__, #ok); failures++; } } while (0)

// Beeps that start within a time
int beeps(Warner& w, Warner::Bits troubled, uint32_t from, uint32_t ms, bool lightOnly = false) {
  int n = 0;
  bool was = w.buzzer;
  for (uint32_t t = 0; t < ms; t += 5) {
    w.update(troubled, lightOnly, from + t);
    n += w.buzzer && !was;
    was = w.buzzer;
  }
  return n;
}

int main() {
  Warner w;
  CHECK(beeps(w, {}, 0, 60000) == 0 && !w.light);
  CHECK(beeps(w, {1}, 60000, 10000) == 3 && w.light);
  CHECK(beeps(w, {1}, 70000, 10000) == 3);
  w.silence();
  CHECK(beeps(w, {1}, 80000, 60000) == 0 && w.light);  // quiet, but still lit
  CHECK(beeps(w, {3}, 140000, 10000) == 3);             // another sensor
  w.silence();
  CHECK(beeps(w, {2}, 150000, 10000) == 0);
  CHECK(beeps(w, {3}, 160000, 10000) == 3);             // the first one is in trouble again
  CHECK(beeps(w, {}, 170000, 10000) == 0 && !w.light);

  // Silence is kept apart from trouble, also for the last of 64 sensors
  Warner s;
  const Warner::Bits leak = {1ULL << 63}, both = {1ULL << 63, 1ULL << 63};
  beeps(s, leak, 0, 10000);
  s.silence();
  CHECK(beeps(s, leak, 10000, 10000) == 0);
  CHECK(beeps(s, both, 20000, 10000) == 3);
  s.silence();
  CHECK(beeps(s, both, 30000, 10000) == 0 && s.light);
  CHECK(beeps(s, {}, 40000, 10000, true) == 0 && s.light);  // the light alone
  CHECK(beeps(s, {}, 50000, 10000) == 0 && !s.light);

  // Calmer after five minutes, also while the clock starts again after 49 days
  const uint32_t late = 0xFFFFFFFFu - 100000;
  CHECK(beeps(w, {1u << 31}, late, 300000) == 90);
  CHECK(beeps(w, {1u << 31}, late + 300000, 600000) >= 30 && !(w.buzzer));
  Warner x;
  beeps(x, {1}, 0, 300005);
  CHECK(beeps(x, {1}, 300005, 601000) <= 32);
  CHECK(beeps(x, {5}, 901005, 10000) == 3);             // and loud again for a new one

  std::printf(failures ? "%d checks failed\n" : "Receiver warnings: all checks passed\n", failures);
  return failures ? EXIT_FAILURE : EXIT_SUCCESS;
}
