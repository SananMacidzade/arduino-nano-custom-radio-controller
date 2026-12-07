#pragma once
#include <stdint.h>
#ifdef __AVR__
#include <avr/pgmspace.h>
#endif

struct BuzzerNote {
  uint16_t frequency;  // 0 means silence
  uint16_t durationMs;
};

// Fixed storage: no heap allocation and no waits. Lower-priority UI sounds
// cannot interrupt an arming/disarming warning. Equal priority replaces.
class BuzzerSequence {
 public:
  bool start(const BuzzerNote *notes, uint8_t count, uint8_t priority, uint32_t now,
             bool programMemory = false) {
    if (count == 0 || count > 5 || (active_ && priority < priority_)) return false;
    for (uint8_t i = 0; i < count; ++i) {
#ifdef __AVR__
      if (programMemory) memcpy_P(&notes_[i], &notes[i], sizeof(BuzzerNote));
      else notes_[i] = notes[i];
#else
      (void)programMemory;
      notes_[i] = notes[i];
#endif
    }
    count_ = count;
    index_ = 0;
    priority_ = priority;
    startedAt_ = now;
    active_ = true;
    dirty_ = true;
    return true;
  }

  // Unsigned elapsed time remains valid across millis() rollover.
  bool update(uint32_t now) {
    if (active_ && uint32_t(now - startedAt_) >= notes_[index_].durationMs) {
      startedAt_ = now;  // never compress an overdue sound into a busy loop
      if (++index_ >= count_) active_ = false;
      dirty_ = true;
    }
    bool changed = dirty_;
    dirty_ = false;
    return changed;
  }

  uint16_t frequency() const { return active_ ? notes_[index_].frequency : 0; }
  bool active() const { return active_; }

 private:
  BuzzerNote notes_[5]{};
  uint32_t startedAt_ = 0;
  uint8_t count_ = 0, index_ = 0, priority_ = 0;
  bool active_ = false, dirty_ = false;
};
