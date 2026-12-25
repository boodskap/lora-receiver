// Passes readings on to Boodskap, each sensor as its own Thing.
// It works in a task of its own: a slow internet connection must not keep the receiver from
// answering a sensor, which waits for less than a second.
#pragma once
#include <Arduino.h>
#include <Boodskap.h>

#include "config.h"

class BoodskapSender {
 public:
  struct Job {
    size_t place;     // which sensor, 0 to MAX_SENSORS - 1
    String address;   // empty: stop sending for this sensor
    String token;
    String message;   // JSON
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
    xTaskCreatePinnedToCore([](void* self) { static_cast<BoodskapSender*>(self)->run(); }, "boodskap", 12288, this, 1, nullptr, 0);
  }

  void send(const Job& job) {
    Job* copy = new Job(job);
    if (xQueueSend(jobs_, &copy, 0) != pdTRUE) delete copy;
  }

  const Status& status(size_t place) const { return status_[place]; }

 private:
  struct Sender {
    Boodskap* thing = nullptr;
    String address, token;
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
        Boodskap* thing = senders_[i].thing;
        if (!thing || thing->pending() == 0) continue;
        thing->deliver();
        note(i);
      }
    }
  }

  void take(const Job& job) {
    Sender& s = senders_[job.place];
    if (job.address != s.address || job.token != s.token) {
      delete s.thing;
      s.thing = nullptr;
      s.address = job.address;
      s.token = job.token;
      Status& now = status_[job.place];
      now.code = 0;
      now.waiting = 0;
      now.tried = false;
      now.planLimit = false;
      if (!s.address.isEmpty() && !s.token.isEmpty()) s.thing = new Boodskap(s.address.c_str(), s.token.c_str());
    }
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

  QueueHandle_t jobs_ = nullptr;
  Sender senders_[MAX_SENSORS];
  Status status_[MAX_SENSORS];
};
