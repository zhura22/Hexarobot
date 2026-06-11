#pragma once
#include "Config.h"

// [FIX #1] angleToPulse: gunakan floating point agar presisi servo tidak hilang.
// map() Arduino pakai integer arithmetic — float angle terpotong ke int sebelum dihitung.
int angleToPulse(float angle) {
  angle = constrain(angle, 0.0f, 180.0f);
  // Formula float: interpolasi linear SERVOMIN..SERVOMAX sesuai 0..180 derajat
  return (int)(SERVOMIN + (angle / 180.0f) * (float)(SERVOMAX - SERVOMIN));
}

void sendServoPositions() {
  for (int i = 0; i < 18; i++) {
    float finalAngle = constrain(currentAngles[i] + servoOffset[i], 0.0f, 180.0f);
    pwm.setPWM(i, 0, angleToPulse(finalAngle));
  }
}

void updateServos() {
  for (int i = 0; i < 18; i++) {
    float diff = targetAngles[i] - currentAngles[i];
    if (fabs(diff) <= STEP_SIZE) {
      currentAngles[i] = targetAngles[i];
    } else {
      currentAngles[i] += (diff > 0 ? STEP_SIZE : -STEP_SIZE);
    }
  }
}
