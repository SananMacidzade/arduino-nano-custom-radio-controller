#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "../firmware/transmitter/arm_guard.h"
#include "../firmware/transmitter/buzzer_sequence.h"

int main() {
  assert(receiverHealthyForArming(1 << 4, 0));
  assert(receiverHealthyForArming((1 << 4) | (1 << 2), 3));
  assert(!receiverHealthyForArming(0, 0));
  assert(!receiverHealthyForArming((1 << 4) | (1 << 3), 0));
  assert(!receiverHealthyForArming((1 << 4) | (1 << 5), 0));
  for (uint8_t fault = 1; fault <= 6; ++fault)
    if (fault != 3) assert(!receiverHealthyForArming(1 << 4, fault));
  assert(!receiverHealthyForArming(1 << 4, 255));
  ArmGuard guard;
  // A held gesture at boot/link return cannot arm. Release then hold 2 s.
  assert(!guard.update(false, true, false, 0));
  assert(!guard.update(true, true, false, 100));
  assert(!guard.update(true, true, false, 4000));
  assert(!guard.update(true, false, false, 4001));
  assert(!guard.update(true, true, false, 4002));
  assert(!guard.update(true, true, false, 6001));
  assert(guard.update(true, true, false, 6002));
  // Link interruption disarms immediately and invalidates the held gesture.
  assert(!guard.update(false, true, false, 6003));
  assert(!guard.update(true, true, false, 9000));
  assert(!guard.update(true, false, false, 9001));
  assert(!guard.update(true, true, false, 9002));
  assert(guard.update(true, true, false, 11002));
  // Deliberate disarm retains the 2-second gesture.
  assert(guard.update(true, false, true, 11003));
  assert(guard.update(true, false, true, 13002));
  assert(!guard.update(true, false, true, 13003));

  ArmGuard rollover;
  assert(!rollover.update(true, false, false, UINT32_MAX - 1100));
  assert(!rollover.update(true, true, false, UINT32_MAX - 1000));
  assert(rollover.update(true, true, false, 999));

  BuzzerSequence buzzer;
  const BuzzerNote arm[] = {{2300,180},{0,120},{2300,180}};
  const BuzzerNote ui[] = {{2600,35}};
  assert(buzzer.start(arm, 3, 3, UINT32_MAX - 100));
  assert(buzzer.update(UINT32_MAX - 100));
  assert(buzzer.frequency() == 2300);
  assert(!buzzer.start(ui, 1, 1, UINT32_MAX - 99));
  assert(!buzzer.update(78));  // elapsed 179 ms
  assert(buzzer.update(79));  // elapsed 180 ms, silence
  assert(buzzer.frequency() == 0 && buzzer.active());
  assert(!buzzer.update(198));
  assert(buzzer.update(199));
  assert(buzzer.frequency() == 2300);
  assert(buzzer.update(379));
  assert(!buzzer.active() && buzzer.frequency() == 0);
  assert(!buzzer.update(380));
  // Delayed service consumes one step and returns; it never busy-waits.
  assert(buzzer.start(arm, 3, 3, 400));
  assert(buzzer.update(5000));
  assert(buzzer.frequency() == 0 && buzzer.active());
  assert(buzzer.start(ui, 1, 3, 5001));
  assert(buzzer.update(5001) && buzzer.frequency() == 2600);
  assert(buzzer.update(5036) && !buzzer.active());
  assert(!buzzer.start(ui, 0, 1, 5100));
  puts("PASS: arming interruption/recovery, rollover, buzzer timing/priority");
}
