// Passes readings on to Boodskap, each sensor as its own Thing, and brings the orders for motor units.
// It works in a task of its own: a slow internet connection must not keep the receiver from
// answering a sensor, which waits for less than a second.
#pragma once
#include <Arduino.h>
#include <Boodskap.h>

#include "cloud_orders.h"
#include "config.h"

// A Thing whose commands are looked at here and not in the library, which does not say how old they are.
class MotorThing : public Boodskap {
 public:
  struct Command {
    String id;
    CloudWish wish;
    bool ageKnown;
    uint32_t sinceMs;  // it was given after this moment, if ageKnown
  };
  using Boodskap::Boodskap;

  // Asks if it is time to, and calls each(command) for every new command that means something.
  template <typename Each>
  void ask(Each each) {
    const uint32_t now = millis();
    if (now - askedAt_ < wait_) return;
    askedAt_ = now;
    tellDone();
    String answer;
    const int status = askCommands(last_, answer);
    size_t count = 0;
    const auto add = [](const String&, const String&, const String&, void* n) { ++*static_cast<size_t*>(n); };
    if (status < 200 || status >= 300 || !readCommands(answer.c_str(), add, &count)) {
      wait_ = wait_ * 2 > LONGEST_WAIT_MS ? LONGEST_WAIT_MS : wait_ * 2;  // away, or refused
      return;
    }
    wait_ = ASK_EVERY_MS;
    watch_.answered(now, count);
    struct Round {
      MotorThing* self;
      Each* each;
    } round{this, &each};
    readCommands(answer.c_str(), [](const String& id, const String& name, const String& value, void* r) {
      MotorThing* self = static_cast<Round*>(r)->self;
      self->last_ = id;
      if (!self->watch_.isNew(id.c_str())) return;
      const Command c{id, CloudWish::read(name.c_str(), value.c_str()), self->watch_.ageKnown(), self->watch_.sinceMs()};
      if (c.wish.what != CloudWish::kNothing) (*static_cast<Round*>(r)->each)(c);
    }, &round);
  }

  // The motor unit took this order, so the Board may say so.
  void done(const String& id) {
    done_ = id;
    doneTries_ = 5;
    tellDone();
  }

 private:
  static constexpr uint32_t ASK_EVERY_MS = 2000, LONGEST_WAIT_MS = 60 * 1000;
  void tellDone() {
    if (!doneTries_) return;
    doneTries_--;
    const int status = answerCommand(done_);
    if ((status >= 200 && status < 300) || status == 404 || status == 409) doneTries_ = 0;  // heard, gone, or too late
  }
  CommandWatch watch_;
  String last_, done_;
  uint8_t doneTries_ = 0;
  uint32_t askedAt_ = 0, wait_ = ASK_EVERY_MS;
};

class BoodskapSender {
 public:
  struct Job {
    size_t place;     // which sensor, 0 to MAX_SENSORS - 1
    String address;   // empty: stop sending for this sensor
    String token;
    String message;   // JSON
    bool orders;      // also ask for commands
    String done;      // the command that was carried out, or empty
  };
  struct CloudOrder {
    size_t place;
    String token;     // of the Thing it came for
    MotorThing::Command command;
  };
  // How it went last, for the web page. Written by the task, read by the main loop.
  struct Status {
    volatile int code = 0;          // HTTP status; 202 is accepted, 0 or less means no connection
    volatile int waiting = 0;       // readings kept until the connection is back
    volatile bool tried = false;
    volatile bool planLimit = false;
  };

  void begin() {
    jobs_ = xQueueCreate(MAX_SENSORS * 2, sizeof(Job*));
    orders_ = xQueueCreate(8, sizeof(CloudOrder*));
    xTaskCreatePinnedToCore([](void* self) { static_cast<BoodskapSender*>(self)->run(); }, "boodskap", 12288, this, 1, nullptr, 0);
  }

  void send(const Job& job) {
    Job* copy = new Job(job);
    if (xQueueSend(jobs_, &copy, 0) != pdTRUE) delete copy;
  }

  // For the main loop: the next command from Boodskap. False: there is none.
  bool nextOrder(CloudOrder& out) {
    CloudOrder* order;
    if (xQueueReceive(orders_, &order, 0) != pdTRUE) return false;
    out = *order;
    delete order;
    return true;
  }

  const Status& status(size_t place) const { return status_[place]; }

 private:
  struct Sender {
    MotorThing* thing = nullptr;
    String address, token;
    bool orders = false;
  };

  void run() {
    while (true) {
      Job* job = nullptr;
      if (xQueueReceive(jobs_, &job, pdMS_TO_TICKS(1000)) == pdTRUE) {
        take(*job);
        delete job;
      }
      if (WiFi.status() != WL_CONNECTED || time(nullptr) < 1700000000) continue;  // the date is needed to check the server
      for (size_t i = 0; i < MAX_SENSORS; i++) {
        MotorThing* thing = senders_[i].thing;
        if (thing && senders_[i].orders) thing->ask([&](const MotorThing::Command& c) { bring(i, c); });
        if (!thing || thing->pending() == 0) continue;
        thing->deliver();
        note(i);
      }
    }
  }

  void bring(size_t place, const MotorThing::Command& command) {
    CloudOrder* order = new CloudOrder{place, senders_[place].token, command};
    if (xQueueSend(orders_, &order, pdMS_TO_TICKS(5000)) != pdTRUE) delete order;
  }

  void take(const Job& job) {
    Sender& s = senders_[job.place];
    // Also when orders are switched on: what was asked before that must not count as new
    if (job.address != s.address || job.token != s.token || job.orders != s.orders) {
      delete s.thing;
      s.thing = nullptr;
      s.address = job.address;
      s.token = job.token;
      s.orders = job.orders;
      Status& now = status_[job.place];
      now.code = 0;
      now.waiting = 0;
      now.tried = false;
      now.planLimit = false;
      if (!s.address.isEmpty() && !s.token.isEmpty()) s.thing = new MotorThing(s.address.c_str(), s.token.c_str());
    }
    if (s.thing && !job.done.isEmpty()) s.thing->done(job.done);
    if (!s.thing || job.message.isEmpty()) return;
    s.thing->sendJson(job.message);
    note(job.place);
  }

  void note(size_t place) {
    const Boodskap& thing = *senders_[place].thing;
    Status& now = status_[place];
    now.code = thing.lastStatus();
    now.waiting = thing.pending();
    now.planLimit = thing.overQuota();
    now.tried = true;
  }

  QueueHandle_t jobs_ = nullptr, orders_ = nullptr;
  Sender senders_[MAX_SENSORS];
  Status status_[MAX_SENSORS];
};
