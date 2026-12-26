// Passes readings on to Boodskap, each sensor as its own Thing, and brings the orders for motor units.
// It works in a task of its own: a slow internet connection must not keep the receiver from
// answering a sensor, which waits for less than a second.
#pragma once
#include <Arduino.h>
#define BOODSKAP_COMMANDS_REMEMBERED 1  // see SpaceThing: the library's own memory of commands is not used
#include <Boodskap.h>
#include <memory>

#include "cloud_orders.h"
#include "config.h"

// The one connection that all Things share. The library's own class keeps one for each Thing, and with
// many sensors that would take most of the receiver's memory.
class SpaceLink : public BoodskapTls {
 public:
  // The HTTP status, or 0 or less when the network is away. body null: only asks.
  int call(const String& url, const String& token, const String* body, const char* messageKey, String* good, String* bad) {
    if (WiFi.status() != WL_CONNECTED) return 0;
    HTTPClient http;
    http.setTimeout(10000);
    if (!http.begin(secure(), url)) return 0;
    http.addHeader("Authorization", "Bearer " + token);
    if (body) http.addHeader("Content-Type", "application/json");
    if (messageKey) http.addHeader("Idempotency-Key", messageKey);
    const int status = body ? http.POST(*body) : http.GET();
    if (good && status >= 200 && status < 300) *good = http.getString();
    if (bad && status >= 400) *bad = http.getString();
    http.end();
    return status;
  }
};

// One sensor in Boodskap. Its commands are looked at here and not in the library, which does not say
// how old they are.
class SpaceThing : public BoodskapCore {
 public:
  struct Command {
    String id;
    CloudWish wish;
    bool ageKnown;
    uint32_t sinceMs;  // it was given after this moment, if ageKnown
  };
  // Both texts have to outlive it: they are not copied, to spare the memory.
  SpaceThing(SpaceLink& link, const String& address, const String& token, bool orders)
      : link_(link), address_(address), token_(token), watch_(orders ? new CommandWatch : nullptr) {}

  // Asks if it is time to, and calls each(command) for every new command that means something.
  template <typename Each>
  void ask(Each each) {
    if (!watch_) return;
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
    watch_->answered(now, count);
    struct Round {
      SpaceThing* self;
      Each* each;
    } round{this, &each};
    readCommands(answer.c_str(), [](const String& id, const String& name, const String& value, void* r) {
      SpaceThing* self = static_cast<Round*>(r)->self;
      self->last_ = id;
      if (!self->watch_->isNew(id.c_str())) return;
      const Command c{id, CloudWish::read(name.c_str(), value.c_str()), self->watch_->ageKnown(), self->watch_->sinceMs()};
      if (c.wish.what != CloudWish::kNothing) (*static_cast<Round*>(r)->each)(c);
    }, &round);
  }

  // The motor unit took this order, so the Board may say so.
  void done(const String& id) {
    done_ = id;
    doneTries_ = 5;
    tellDone();
  }

 protected:
  int post(const String& key, const String& body, String& answer) override { return link_.call(address_ + "/messages", token_, &body, key.c_str(), nullptr, &answer); }
  int askCommands(const String& after, String& answer) override {
    return link_.call(address_ + "/commands" + (after.isEmpty() ? String() : "?after=" + after), token_, nullptr, nullptr, &answer, nullptr);
  }
  int answerCommand(const String& id) override {
    const String nothing = "{}";
    return link_.call(address_ + "/commands/" + id + "/ack", token_, &nothing, nullptr, nullptr, nullptr);
  }
  unsigned long random32() override { return esp_random(); }

 private:
  static constexpr uint32_t ASK_EVERY_MS = 2000, LONGEST_WAIT_MS = 60 * 1000;
  void tellDone() {
    if (!doneTries_) return;
    doneTries_--;
    const int status = answerCommand(done_);
    if ((status >= 200 && status < 300) || status == 404 || status == 409) doneTries_ = 0;  // heard, gone, or too late
  }
  SpaceLink& link_;
  const String& address_;
  const String& token_;
  const std::unique_ptr<CommandWatch> watch_;  // only for a motor that takes orders from there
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
    SpaceThing::Command command;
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
    SpaceThing* thing = nullptr;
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
        SpaceThing* thing = senders_[i].thing;
        if (thing && senders_[i].orders) thing->ask([&](const SpaceThing::Command& c) { bring(i, c); });
        if (!thing || thing->pending() == 0) continue;
        thing->deliver();
        note(i);
      }
    }
  }

  void bring(size_t place, const SpaceThing::Command& command) {
    CloudOrder* order = new CloudOrder{place, senders_[place].token, command};
    if (xQueueSend(orders_, &order, pdMS_TO_TICKS(5000)) != pdTRUE) delete order;
  }

  void take(const Job& job) {
    Sender& s = senders_[job.place];
    // Also when orders are switched on: what was asked before that must not count as new
    const bool other = job.address != s.address || job.token != s.token || job.orders != s.orders;
    if (other) {
      drop(s);
      s.address = job.address;
      s.token = job.token;
      s.orders = job.orders;
      Status& now = status_[job.place];
      now.code = 0;
      now.waiting = 0;
      now.tried = false;
      now.planLimit = false;
      if (!s.address.isEmpty() && !s.token.isEmpty()) makeThing(s);
    }
    if (s.thing && !job.done.isEmpty()) s.thing->done(job.done);
    if (!s.thing || job.message.isEmpty()) return;
    // While the internet is away, up to 8 reports of each sensor wait. With many sensors the memory may not
    // be enough for that, and then only the newest one of each does.
    if (s.thing->pending() && !s.orders && ESP.getFreeHeap() < LEAST_FREE) {
      drop(s);
      makeThing(s);
    }
    s.thing->sendJson(job.message);
    note(job.place);
  }

  void makeThing(Sender& s) { s.thing = new SpaceThing(link_, s.address, s.token, s.orders); }
  void drop(Sender& s) {
    delete s.thing;
    s.thing = nullptr;
  }

  void note(size_t place) {
    const SpaceThing& thing = *senders_[place].thing;
    Status& now = status_[place];
    now.code = thing.lastStatus();
    now.waiting = thing.pending();
    now.planLimit = thing.overQuota();
    now.tried = true;
  }

  static constexpr uint32_t LEAST_FREE = 80 * 1024;  // a safe connection needs about half of it
  SpaceLink link_;
  QueueHandle_t jobs_ = nullptr, orders_ = nullptr;
  Sender senders_[MAX_SENSORS];
  Status status_[MAX_SENSORS];
};
