// Orders to a unit that switches something, such as a motor, and the unit's reply to them.
// Only for units that have a supply of their own and listen all the time. The same file is in the
// receiver, in each unit, and in the wireless buttons that ask the receiver to give an order. It needs
// sensor_link.h and, like that, no Arduino code.
// PROTOCOL.md explains it, in "Orders to motor units".
#pragma once
#include "sensor_link.h"

namespace sensorlink {

constexpr uint8_t kOrderMagic = 0x4F;
constexpr uint8_t kReplyMagic = 0x52;
constexpr uint8_t kOrderVersion = 1;
constexpr size_t kMaxOrderItems = 3;
constexpr size_t kLongTagSize = 8;
constexpr size_t kKeySize = 16;

enum Action : uint8_t { kTell = 0, kStop = 1, kStart = 2 };  // kTell only asks for the state
enum Asker : uint8_t { kByPerson = 0, kByButton = 1, kByRule = 2, kByBoodskap = 3 };

// The unit gives out a ticket, a random number that is good for one order. A start needs one that
// is at most this old, so that a start which somebody caught and sends on later does nothing.
constexpr uint32_t kStartTicketMs = 5000;

struct UnitOrder {
  uint16_t nodeId = 0;
  uint32_t ticket = 0;  // from the unit's last reply. A wrong one is answered with a new one
  uint32_t nonce = 0;   // the receiver's own random number. It comes back in the reply
  uint8_t action = kTell;
  uint8_t asker = kByPerson;
  Items<kMaxOrderItems> with;  // for a start: speed_set, direction_set. From a button: motor_number
};

enum Result : uint8_t {
  kTold = 0,         // only the state was asked for
  kUseNewTicket = 1, // nothing was done. Send the order again with the ticket in this reply
  kOrderTaken = 2,   // it is being done. Whether the motor obeyed is in the next reports
  kOrderRefused = 3, // nothing was done, and why says the reason
};

// Why a start was refused. Also sent as the reading "refused". Never change a number in use.
enum Why : uint8_t {
  kNoReason = 0, kNotOnRemote, kResting, kTooManyStarts, kIsTripped, kNoSupply, kAlreadyRunning,
  kStillStopping, kRanDry, kUnitFault, kStoppedHere, kBeforeReversing, kLimitReached, kCannotDoThat, kPlantSaysNo,
  kNoMotorChosen, kMotorSilent, kMotorNoAnswer, kRuleSaysEnough,  // these come from the receiver
};
inline const char* whyText(uint8_t why) {
  static const char* const kTexts[] = {
      "", "The selector at the motor is not on Remote", "The motor has to rest first", "Too many starts in 24 hours",
      "The motor's protection has tripped", "The supply is missing or faulty", "The motor is already running",
      "The motor is still stopping", "It ran dry", "The unit found a fault in itself",
      "It was stopped at the motor, or its protection tripped. Turn its selector away from Remote and back",
      "It has to wait before it turns the other way",
      "It has reached the end of its way", "This unit cannot do that", "The plant's own control does not allow it",
      "The receiver knows no such motor. Set the motor's number on the receiver's page", "The motor unit has not been heard lately",
      "The motor unit did not answer, so nobody knows what it did",
      "The automatic rule has reached the point where the motor stops. Switch it off first"};
  return why < sizeof(kTexts) / sizeof(kTexts[0]) ? kTexts[why] : "The unit refused, for a reason this receiver does not know";
}

enum StateFlag : uint8_t {
  kStateRunning = 1, kStateRemote = 2, kStateTripped = 4,
  // Only from the receiver, to a button
  kStateKnown = 8,       // the motor unit has been heard lately, so the flags above are true
  kStateHeard = 16,      // the motor unit has been heard since this order
  kStateNotObeyed = 32,  // the motor did not do what the order said
  kStateOnItsWay = 64,   // the order is still on its way to the motor unit
};

struct UnitReply {
  uint16_t nodeId = 0;
  uint32_t nonce = 0;       // of the order
  uint32_t ticket = 0;      // for the next order
  uint8_t result = kTold;
  uint8_t why = kNoReason;
  uint8_t state = 0;        // StateFlags. Running as measured, not as ordered
  uint16_t waitS = 0;       // how long until a start would be possible, 0 if not known
};

constexpr size_t kMaxOrderSize = 15 + kMaxOrderItems * kMaxItemSize + kLongTagSize;
constexpr size_t kReplySize = 17 + kLongTagSize;

// Orders carry the whole 8 bytes of the tag, reports only 4.
inline size_t sealLong(uint8_t* data, size_t size, const uint8_t key[16]) {
  const uint64_t tag = siphash24(key, data, size);
  for (size_t i = 0; i < kLongTagSize; i++) data[size + i] = static_cast<uint8_t>(tag >> (8 * i));
  return size + kLongTagSize;
}
inline size_t unsealLong(const uint8_t* data, size_t size, const uint8_t key[16]) {
  if (size <= kLongTagSize) return 0;
  size -= kLongTagSize;
  const uint64_t tag = siphash24(key, data, size);
  uint8_t wrong = 0;
  for (size_t i = 0; i < kLongTagSize; i++) wrong |= data[size + i] ^ static_cast<uint8_t>(tag >> (8 * i));
  return wrong ? 0 : size;
}

inline size_t encode(const UnitOrder& o, const uint8_t key[16], uint8_t out[kMaxOrderSize]) {
  Writer w(out, kMaxOrderSize - kLongTagSize);
  w.u8(kOrderMagic);
  w.u8(kOrderVersion);
  w.number(o.nodeId, 2);
  w.number(o.ticket, 4);
  w.number(o.nonce, 4);
  w.u8(o.action);
  w.u8(o.asker);
  w.u8(o.with.count);
  w.items(o.with);
  return w.size() ? sealLong(out, w.size(), key) : 0;
}
inline bool decode(const uint8_t* data, size_t size, const uint8_t key[16], UnitOrder& out) {
  size = unsealLong(data, size, key);
  Reader in(data, size);
  if (!size || in.u8() != kOrderMagic || in.u8() != kOrderVersion) return false;
  UnitOrder o;
  o.nodeId = in.number(2);
  o.ticket = in.number(4);
  o.nonce = in.number(4);
  o.action = in.u8();
  o.asker = in.u8();
  const uint8_t count = in.u8();
  in.items(o.with, count);
  if (!in.atEnd() || o.nodeId == 0 || o.action > kStart) return false;
  out = o;
  return true;
}

inline size_t encode(const UnitReply& r, const uint8_t key[16], uint8_t out[kReplySize]) {
  Writer w(out, kReplySize - kLongTagSize);
  w.u8(kReplyMagic);
  w.u8(kOrderVersion);
  w.number(r.nodeId, 2);
  w.number(r.nonce, 4);
  w.number(r.ticket, 4);
  w.u8(r.result);
  w.u8(r.why);
  w.u8(r.state);
  w.number(r.waitS, 2);
  return w.size() ? sealLong(out, w.size(), key) : 0;
}
inline bool decode(const uint8_t* data, size_t size, const uint8_t key[16], UnitReply& out) {
  size = unsealLong(data, size, key);
  Reader in(data, size);
  if (!size || in.u8() != kReplyMagic || in.u8() != kOrderVersion) return false;
  UnitReply r;
  r.nodeId = in.number(2);
  r.nonce = in.number(4);
  r.ticket = in.number(4);
  r.result = in.u8();
  r.why = in.u8();
  r.state = in.u8();
  r.waitS = in.number(2);
  if (!in.atEnd()) return false;
  out = r;
  return true;
}

// The number of the unit that a message is from or for, before its key is known. All four kinds of
// message have it in the same place. 0: too short.
inline uint16_t claimedNode(const uint8_t* data, size_t size) {
  return size < 4 ? 0 : static_cast<uint16_t>(data[2] | data[3] << 8);
}

// The unit's side: decides whether a genuine order may be obeyed now, and keeps the tickets.
class OrderDesk {
 public:
  // True: do it, and then call done(). False: only send the reply.
  // random: 32 bits that nobody can guess, new at each call.
  bool take(const UnitOrder& order, uint32_t nowMs, uint32_t random, UnitReply& reply) {
    // The reply to the last order got lost: say the same again, and do nothing twice.
    if (haveLast_ && order.ticket == lastTicket_ && order.nonce == last_.nonce) {
      reply = last_;
      return false;
    }
    const uint32_t age = nowMs - ticketAt_;
    const bool right = haveTicket_ && order.ticket == ticket_ && (order.action != kStart || age <= kStartTicketMs);
    reply = UnitReply();
    reply.nodeId = order.nodeId;
    reply.nonce = order.nonce;
    if (!right) {
      // A ticket that was just given out stays good, so that old orders sent again and again by
      // somebody else cannot keep the receiver from using it.
      if (!haveTicket_ || age > kStartTicketMs / 2) renew(nowMs, random);
      reply.result = order.action == kTell ? kTold : kUseNewTicket;
      reply.ticket = ticket_;
      return false;
    }
    lastTicket_ = order.ticket;
    renew(nowMs, random);
    reply.ticket = ticket_;
    reply.result = kTold;
    haveLast_ = false;
    if (order.action == kTell) return false;
    return true;
  }
  // What became of the order that take() let through. Remembers the reply.
  void done(const UnitReply& reply) {
    last_ = reply;
    haveLast_ = true;
  }

 private:
  void renew(uint32_t nowMs, uint32_t random) {
    ticket_ = haveTicket_ && random == ticket_ ? ~random : random;
    ticketAt_ = nowMs;
    haveTicket_ = true;
  }
  uint32_t ticket_ = 0, ticketAt_ = 0, lastTicket_ = 0;
  bool haveTicket_ = false, haveLast_ = false;
  UnitReply last_;
};

}  // namespace sensorlink
