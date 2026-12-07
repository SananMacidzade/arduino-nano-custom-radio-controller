#pragma once
#include <stdint.h>

// V5 status bits: IMU OK=4, battery critical=3, RF failsafe=5.
// V5 error codes: 0=OK, 3=LOW_BAT warning; all other codes inhibit arming.
inline bool receiverHealthyForArming(uint8_t statusFlags, uint8_t errorCode) {
  return (statusFlags & (1 << 4)) && !(statusFlags & ((1 << 3) | (1 << 5))) &&
         (errorCode == 0 || errorCode == 3);
}

// A safety interruption must be followed by gesture release and a complete
// new hold. An uninterrupted held gesture cannot arm after link recovery.
class ArmGuard {
 public:
  bool update(bool linkSafe, bool armCombo, bool disarmCombo, uint32_t now) {
    if (!linkSafe) {
      armed_ = false;
      gestureReleased_ = false;
      armHolding_ = disarmHolding_ = false;
      return armed_;
    }
    if (!armCombo) gestureReleased_ = true;
    if (armCombo && !armed_ && gestureReleased_) {
      if (!armHolding_) { armStartedAt_ = now; armHolding_ = true; }
      if (uint32_t(now - armStartedAt_) >= 2000) {
        armed_ = true;
        armHolding_ = false;
        gestureReleased_ = false;
      }
    } else armHolding_ = false;
    if (disarmCombo && armed_) {
      if (!disarmHolding_) { disarmStartedAt_ = now; disarmHolding_ = true; }
      if (uint32_t(now - disarmStartedAt_) >= 2000) {
        armed_ = false;
        disarmHolding_ = false;
        gestureReleased_ = false;
      }
    } else disarmHolding_ = false;
    return armed_;
  }
  bool armHolding() const { return armHolding_; }
  bool disarmHolding() const { return disarmHolding_; }
 private:
  uint32_t armStartedAt_ = 0, disarmStartedAt_ = 0;
  bool armed_ = false, gestureReleased_ = false;
  bool armHolding_ = false, disarmHolding_ = false;
};
