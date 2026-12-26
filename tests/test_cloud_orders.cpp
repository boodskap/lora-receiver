// Tests how commands from Boodskap are read and told apart: sh tests/run.sh
#include <stdio.h>
#include <string>
#include "../firmware/receiver/cloud_orders.h"

static int failed = 0;
#define CHECK(x) do { if (!(x)) { printf("line %d: %s\n", __LINE__, #x); failed++; } } while (0)

using W = CloudWish;

int main() {
  CHECK(W::read("start", "").what == W::kStart);
  CHECK(W::read("start", "true").what == W::kStart);
  CHECK(W::read("start", "false").what == W::kNothing);
  CHECK(W::read("stop", "").what == W::kStop);
  CHECK(W::read("stop", "true").what == W::kStop);
  CHECK(W::read("stop", "anything").what == W::kStop);
  CHECK(W::read("stop", "false").what == W::kNothing);
  CHECK(W::read("motor", "true").what == W::kStart);
  CHECK(W::read("motor", "false").what == W::kStop);
  CHECK(W::read("motor", "").what == W::kNothing);
  CHECK(W::read("Start", "").what == W::kNothing);
  CHECK(W::read("update", "x").what == W::kNothing);
  CHECK(W::read("", "").what == W::kNothing);
  const W fast = W::read("start", "45.5");
  CHECK(fast.what == W::kStart && fast.hasSpeed && fast.speed == 455 && !fast.hasDirection);
  const W back = W::read("start", "backward");
  CHECK(back.what == W::kStart && back.hasDirection && back.direction == -1 && !back.hasSpeed);
  CHECK(W::read("start", "forward").direction == 1);
  for (const char* bad : {"101", "-1", "nan", "inf", "12x", "fast", " "}) CHECK(W::read("start", bad).what == W::kNothing);

  {  // The first answer: nobody knows how long its commands have waited
    CommandWatch w;
    w.answered(5000, 1);
    CHECK(!w.ageKnown() && w.isNew("a") && !w.isNew("a"));
    w.answered(7000, 1);  // the backlog may come in parts, so this one may be old as well
    CHECK(!w.ageKnown() && w.isNew("b"));
    w.answered(9000, 1);
    CHECK(!w.ageKnown() && !w.isNew("b"));  // nothing new: all have come
    w.answered(11000, 1);
    CHECK(w.ageKnown() && w.sinceMs() == 9000 && w.isNew("c"));
    w.answered(13000, 1);
    CHECK(w.ageKnown() && w.sinceMs() == 9000 && w.isNew("d"));
    w.answered(15000, 0);
    // Then the internet is away for five minutes
    w.answered(315000, 1);
    CHECK(w.ageKnown() && w.sinceMs() == 15000);
  }
  {  // Many presses during a gap must not come back as new ones, however often they are handed out
    CommandWatch w;
    w.answered(0, 0);
    int fresh = 0;
    for (int round = 1; round <= 20; round++) {
      w.answered(round * 2000, 30);
      for (int i = 0; i < 30; i++) fresh += w.isNew(("old" + std::to_string(i)).c_str());
    }
    CHECK(fresh == 30);
  }
  {  // A refused start that is handed out for an hour beside many others
    CommandWatch w;
    w.answered(0, 0);
    int again = 0;
    w.isNew("refused");
    for (int i = 0; i < 1000; i++) {
      w.answered(i * 2000, 2);
      again += w.isNew("refused");
      CHECK(w.isNew(std::to_string(i).c_str()));
    }
    CHECK(again == 0);
  }
  {  // A long answer: the age of none is known, also in the answer after it
    CommandWatch w;
    w.answered(0, 0);
    for (int round = 1; round <= 5; round++) {
      w.answered(round * 2000, 100);
      CHECK(!w.ageKnown());
      for (int i = 0; i < 100; i++) w.isNew(std::to_string(i).c_str());
    }
    w.answered(20000, 0);
    CHECK(!w.ageKnown());
    w.answered(22000, 0);
    CHECK(w.ageKnown() && w.sinceMs() == 20000);
  }
  if (failed) return 1;
  printf("Orders from Boodskap: all checks passed\n");
}
