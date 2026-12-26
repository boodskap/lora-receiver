// Tests the rules that run a motor by a sensor's reading: sh tests/run.sh
#include <stdio.h>
#include "../firmware/receiver/rules.h"

static int failed = 0;
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); failed++; } } while (0)

using R = RuleKeeper;
constexpr uint32_t MIN = 60 * 1000, PERIOD = 10 * MIN;
const SavedRule FILL{SAVED_RULE_VERSION, true, false, 1, 7, 30, 90};

struct Bench {
  SavedRule rule = FILL;
  R keeper;
  R::Motor motor{true, false, false, false};
  uint32_t now;
  explicit Bench(uint32_t start = 1000) : now(start) {}
  R::Do level(float v) { keeper.report(true, v, PERIOD, now); return look(); }
  R::Do look() { return keeper.look(rule, motor, now); }
  // Looks every second, and tells after how many seconds the first order came
  int waitFor(R::Do what, int seconds) {
    for (int i = 1; i <= seconds; i++) {
      now += 1000;
      if (look() == what) return i;
    }
    return 0;
  }
};

int main() {
  {  // Fills a tank between the two limits
    Bench b;
    CHECK(b.level(50) == R::kNothing);
    CHECK(b.level(31) == R::kNothing);
    CHECK(b.level(30) == R::kDoStart);
    CHECK(b.look() == R::kNothing);  // one start for one report
    b.motor.running = true;
    b.now += PERIOD;
    CHECK(b.level(20) == R::kNothing);
    CHECK(b.level(89.9f) == R::kNothing);
    CHECK(b.level(90) == R::kDoStop);
    CHECK(b.look() == R::kNothing);
    CHECK(b.waitFor(R::kDoStop, 120) == 60);  // still running: stop again after a minute
    b.motor.running = false;
    CHECK(b.waitFor(R::kDoStop, 120) == 0);
  }
  {  // Empties a pit: the other way round
    Bench b;
    b.rule.startAt = 80;
    b.rule.stopAt = 20;
    CHECK(b.level(50) == R::kNothing);
    CHECK(b.level(80) == R::kDoStart);
    b.motor.running = true;
    CHECK(b.level(21) == R::kNothing);
    CHECK(b.level(20) == R::kDoStop);
  }
  {  // Reasons not to start
    Bench b;
    b.rule.held = true;
    CHECK(b.level(10) == R::kNothing);
    b.rule.held = false;
    CHECK(b.look() == R::kNothing);  // only at a new report
    b.motor.fresh = false;
    CHECK(b.level(10) == R::kNothing);
    b.motor.fresh = true;
    b.motor.trouble = true;
    CHECK(b.level(10) == R::kNothing);
    b.motor.trouble = false;
    b.motor.ordering = true;
    CHECK(b.level(10) == R::kNothing);
    b.motor.ordering = false;
    b.rule.on = false;
    CHECK(b.level(10) == R::kNothing);
    b.rule.on = true;
    CHECK(b.level(NAN) == R::kNothing);
    CHECK(b.level(10) == R::kDoStart);
    b.now += 10 * 1000;
    CHECK(b.level(10) == R::kNothing);  // not twice in a row
    b.now += R::START_AGAIN_MS;
    CHECK(b.level(10) == R::kDoStart);
  }
  {  // A rule that is held still stops the motor
    Bench b;
    b.motor.running = b.rule.held = true;
    CHECK(b.level(95) == R::kDoStop);
  }
  {  // A silent sensor stops the motor, unless a person started it
    Bench b;
    CHECK(b.level(10) == R::kDoStart);
    b.motor.running = true;
    CHECK(b.waitFor(R::kDoStop, 3600) == 21 * 60 + 2);  // two periods and a minute
    Bench p;
    CHECK(p.level(50) == R::kNothing);
    p.keeper.startedByPerson(p.now);
    p.motor.running = true;
    CHECK(p.waitFor(R::kDoStop, 3600) == 0);
    CHECK(p.level(95) == R::kDoStop);  // a full tank stops that one too
  }
  {  // A person's start counts for that run only
    Bench b;
    b.level(50);
    b.keeper.startedByPerson(b.now);
    b.motor.running = true;
    b.waitFor(R::kDoStop, 300);
    b.motor.running = false;
    b.look();
    CHECK(b.level(10) == R::kDoStart);
    b.motor.running = true;
    CHECK(b.waitFor(R::kDoStop, 3600) > 0);
  }
  {  // A sensor that reports without the reading counts as silent
    Bench b;
    b.level(10);
    b.motor.running = true;
    int at = 0;
    for (int i = 1; i < 60 && !at; i++) {
      b.now += MIN;
      b.keeper.report(false, 0, PERIOD, b.now);
      if (b.look() == R::kDoStop) at = i;
    }
    CHECK(at > 20 && at < 24);
  }
  {  // After a restart of the receiver the sensor gets time to report first
    Bench b;
    b.motor.running = true;
    const int s = b.waitFor(R::kDoStop, 3600);
    CHECK(s > 29 * 60 && s < 31 * 60);
  }
  {  // A motor unit that has gone silent is told to stop ten times, no more
    Bench b;
    b.motor.running = true;
    b.motor.fresh = false;
    b.level(95);
    int stops = 1;
    for (int i = 0; i < 1200; i++) {
      b.now += 1000;
      stops += b.look() == R::kDoStop;
    }
    CHECK(stops == R::STOPS_TO_A_SILENT_ONE);
  }
  {  // The receiver's clock starts again at 0 after 49 days
    Bench b(0xFFFFFFFFu - 5 * MIN);
    CHECK(b.level(10) == R::kDoStart);
    b.motor.running = true;
    CHECK(b.waitFor(R::kDoStop, 3600) == 21 * 60 + 2);
  }
  CHECK(ruleMakesSense(30, 90) && !ruleMakesSense(30, 30) && !ruleMakesSense(NAN, 90));
  if (failed) return 1;
  printf("Rules: all checks passed\n");
}
