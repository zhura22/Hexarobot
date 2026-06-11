#pragma once
#include "Config.h"
#include "Kinematics.h"

void updateGroundContact() {
  for (int leg = 0; leg < 6; leg++) {
    if (digitalRead(limitPins[leg]) == LOW) {
      debounceCnt[leg]++;
      if (debounceCnt[leg] >= DEBOUNCE_THRESH && !legGrounded[leg]) {
        legGrounded[leg] = true;
        groundZ[leg] = desiredZ[leg];
        desiredZ[leg] = groundZ[leg];
      }
    } else {
      // Pin HIGH = kaki tidak menyentuh tanah
      // legGrounded di-reset saat swing phase di updateGait()
      debounceCnt[leg] = 0;
    }
  }
}

void applyTerrainDescent() {
  for (int leg = 0; leg < 6; leg++) {
    if (terrainAdaptEnabled && !legGrounded[leg] && lastStanceState[leg]) {
      desiredZ[leg] -= DESCENT_STEP;
      if (desiredZ[leg] < -100.0f) desiredZ[leg] = -100.0f;
    }
  }
}

void standPose() {
  for (int leg = 0; leg < 6; leg++) {
    legTargetX[leg] = defaultX[leg];
    legTargetY[leg] = defaultY[leg];
    desiredZ[leg]   = defaultZ[leg];
    legGrounded[leg]    = false;
    debounceCnt[leg]    = 0;
    lastStanceState[leg] = false;
  }
  // Reset gait phase saat berdiri agar gerakan berikutnya mulai dari awal
  gaitPhase = 0.0f;

  for (int leg = 0; leg < 6; leg++) {
    legTargetZ[leg] = desiredZ[leg];
    computeIK(leg, legTargetX[leg], legTargetY[leg], legTargetZ[leg],
              targetAngles[leg*3], targetAngles[leg*3+1], targetAngles[leg*3+2]);
  }
}

void testLegSequence() {
  if (testLegIndex < 0 || testLegIndex > 5) return;

  for (int i = 0; i < 18; i++) targetAngles[i] = 90.0f;

  int base = testLegIndex * 3;
  static float jointTargets[3] = {90.0f, 90.0f, 90.0f};
  static int   lastLegIndex    = -1;
  static bool  init            = true;
  unsigned long now = millis();

  // Reset joint targets jika pindah ke kaki lain
  if (testLegIndex != lastLegIndex) {
    jointTargets[0] = 90.0f;
    jointTargets[1] = 90.0f;
    jointTargets[2] = 90.0f;
    lastLegIndex    = testLegIndex;
    init            = true;
  }

  if (init || (testPhase == 0 && now >= testWaitUntil)) {
    init = false;
    switch (testPhase) {
      case 0: jointTargets[0] = minAngle[base];   break; // coxa min
      case 1: jointTargets[0] = maxAngle[base];   break; // coxa max
      case 2: jointTargets[0] = 90.0f;            break; // coxa center
      case 3: jointTargets[1] = minAngle[base+1]; break; // femur min
      case 4: jointTargets[1] = maxAngle[base+1]; break; // femur max
      case 5: jointTargets[1] = 90.0f;            break; // femur center
      case 6: jointTargets[2] = minAngle[base+2]; break; // tibia min
      case 7: jointTargets[2] = maxAngle[base+2]; break; // tibia max
      case 8: jointTargets[2] = 90.0f;            break; // tibia center
    }
    targetAngles[base]   = jointTargets[0];
    targetAngles[base+1] = jointTargets[1];
    targetAngles[base+2] = jointTargets[2];
    testWaitUntil = now + 800;
    testPhase++;
    if (testPhase > 8) {
      testPhase = 0;
      testLegActive = false;
      Serial.println("Test selesai.");
    }
  }
}

void autoCalibSequence() {
  unsigned long now = millis();
  if (now < autoCalibWait) return;

  switch (autoCalibPhase) {
    case 0:
      autoCalibServo++;
      if (autoCalibServo >= 18) {
        autoCalibActive = false;
        Serial.println("Auto-sweep selesai.");
        return;
      }
      for (int i = 0; i < 18; i++) targetAngles[i] = 90.0f;
      autoCalibWait = now + 500;
      autoCalibPhase = 1;
      break;
    case 1:
      targetAngles[autoCalibServo] = minAngle[autoCalibServo];
      autoCalibWait = now + 1000;
      autoCalibPhase = 2;
      break;
    case 2:
      // Tunggu servo mencapai posisi min
      autoCalibWait = now + 1000;
      autoCalibPhase = 3;
      break;
    case 3:
      targetAngles[autoCalibServo] = maxAngle[autoCalibServo];
      autoCalibWait = now + 1000;
      autoCalibPhase = 4;
      break;
    case 4:
      // Tunggu servo mencapai posisi max
      autoCalibWait = now + 1000;
      autoCalibPhase = 5;
      break;
    case 5:
      targetAngles[autoCalibServo] = 90.0f;
      autoCalibWait = now + 800;
      autoCalibPhase = 0;
      break;
  }
}

// [FIX #4] danceSequence: gunakan danceStartTime (global) agar bisa di-reset
// dari processCommand saat mode DANCE diaktifkan ulang.
// Sebelumnya: static unsigned long danceStart = 0 — hanya di-cek saat bernilai 0,
// sehingga re-entry dance mode tidak mereset timer.
void danceSequence() {
  unsigned long now     = millis();
  unsigned long elapsed = now - danceStartTime;

  // Reset semua kaki ke posisi default
  for (int leg = 0; leg < 6; leg++) {
    legTargetX[leg]     = defaultX[leg];
    legTargetY[leg]     = defaultY[leg];
    desiredZ[leg]       = defaultZ[leg];
    legGrounded[leg]    = false;
    lastStanceState[leg] = false;
  }

  // Gerakan tari: angkat depan, tengah, belakang bergantian
  if (elapsed < 1000) {
    desiredZ[0] = -30.0f; desiredZ[3] = -30.0f; // depan angkat
  } else if (elapsed < 2000) {
    desiredZ[1] = -30.0f; desiredZ[4] = -30.0f; // tengah
  } else if (elapsed < 3000) {
    desiredZ[2] = -30.0f; desiredZ[5] = -30.0f; // belakang
  } else {
    danceStartTime = now; // ulang siklus
  }

  for (int leg = 0; leg < 6; leg++) {
    legTargetZ[leg] = desiredZ[leg];
    computeIK(leg, legTargetX[leg], legTargetY[leg], legTargetZ[leg],
              targetAngles[leg*3], targetAngles[leg*3+1], targetAngles[leg*3+2]);
  }
}

void updateGait() {
  if (currentMode == STOP || currentMode == CALIBRATE) return;
  if (currentMode == DANCE) { danceSequence(); return; }

  // Update fase gait (0.0 -> 1.0)
  float delta = (float)UPDATE_INTERVAL / CYCLE_TIME;
  gaitPhase += delta;
  if (gaitPhase >= 1.0f) gaitPhase -= 1.0f;

  float offsets[6]  = {0.0f, 0.5f, 0.0f, 0.5f, 0.0f, 0.5f}; // tripod gait A/B
  float stepLen     = STEP_LENGTH;
  float turnFactor  = 0.0f;
  float rotateRadius = 60.0f;

  // Atur parameter sesuai mode
  switch (currentMode) {
    case FORWARD:  break;
    case BACKWARD: stepLen = -STEP_LENGTH; break;
    case TURN_LEFT:  turnFactor =  0.5f; break;
    case TURN_RIGHT: turnFactor = -0.5f; break;
    case ROTATE_LEFT:  break; // ditangani di bawah
    case ROTATE_RIGHT: break; // ditangani di bawah
    case AUTO: {
      static unsigned long lastAutoSwitch = 0;
      if (millis() - lastAutoSwitch > 5000) {
        lastAutoSwitch = millis();
        static int autoStep = 0;
        Mode modes[] = {FORWARD, BACKWARD, ROTATE_LEFT, ROTATE_RIGHT,
                        TURN_RIGHT, TURN_LEFT, DANCE};
        currentMode = modes[autoStep % 7];
        autoStep++;
        Serial.print("Auto mode: ");
        Serial.println(currentMode);

        // [FIX #6] Jika AUTO beralih ke DANCE, reset timer dan jalankan langsung
        // Sebelumnya: DANCE check di atas sudah terlewat, dance baru jalan di tick berikutnya
        if (currentMode == DANCE) {
          danceStartTime = millis();
          danceSequence();
          return;
        }
      }
      break;
    }
    default: break;
  }

  // ---------------------------------------------------------------
  // [FIX #2] ROTATE: gunakan tripod gait (phase offset per kaki)
  // Sebelumnya: semua kaki pakai gaitPhase yang sama tanpa offset
  // → semua kaki terangkat bersamaan → robot jatuh
  // ---------------------------------------------------------------
  if (currentMode == ROTATE_LEFT || currentMode == ROTATE_RIGHT) {
    float dir = (currentMode == ROTATE_LEFT) ? 1.0f : -1.0f;

    for (int leg = 0; leg < 6; leg++) {
      // Tripod phase offset: kaki 0,2,4 vs kaki 1,3,5
      float phase    = fmod(gaitPhase + offsets[leg], 1.0f);
      bool isStance  = (phase < 0.5f);
      float t        = phase / 0.5f; // 0..1 dalam setengah siklus

      if (isStance) {
        // Stance: kaki mendorong mundur secara tangensial (badan berputar)
        legTargetX[leg]      = defaultX[leg] + dir * rotateRadius * (0.5f - t);
        legTargetY[leg]      = defaultY[leg];
        desiredZ[leg]        = defaultZ[leg];
        legGrounded[leg]     = false;
        lastStanceState[leg] = true;
      } else {
        // Swing: kaki terangkat dan maju ke posisi berikutnya
        float tSwing         = (phase - 0.5f) / 0.5f; // 0..1 dalam swing
        legTargetX[leg]      = defaultX[leg] + dir * rotateRadius * (tSwing - 0.5f);
        legTargetY[leg]      = defaultY[leg];
        // Profil naik-turun
        if (tSwing < 0.5f)
          desiredZ[leg] = defaultZ[leg] + STEP_HEIGHT * (tSwing * 2.0f);
        else
          desiredZ[leg] = defaultZ[leg] + STEP_HEIGHT * (2.0f - tSwing * 2.0f);
        legGrounded[leg]     = false;
        debounceCnt[leg]     = 0;
        lastStanceState[leg] = false;
      }
    }
  } else {
    // Jalan / belok
    for (int leg = 0; leg < 6; leg++) {
      float phase    = fmod(gaitPhase + offsets[leg], 1.0f);
      bool isStance  = (phase < 0.5f);
      float t        = phase / 0.5f;
      float xNeutral = defaultX[leg];
      float yNeutral = defaultY[leg];

      bool prevStance      = lastStanceState[leg];
      lastStanceState[leg] = isStance;

      if (isStance) {
        // --- STANCE PHASE ---
        float x       = xNeutral + stepLen * (0.5f - t) + turnFactor * yNeutral * (0.5f - t);
        legTargetX[leg] = x;
        legTargetY[leg] = yNeutral;

        if (!prevStance) {
          desiredZ[leg]    = legGrounded[leg] ? groundZ[leg] : defaultZ[leg];
          legGrounded[leg] = false;
          debounceCnt[leg] = 0;
        }
        if (!terrainAdaptEnabled) {
          desiredZ[leg]    = defaultZ[leg];
          legGrounded[leg] = false;
        }
      } else {
        // --- SWING PHASE ---
        float x       = xNeutral + stepLen * (t - 0.5f) + turnFactor * yNeutral * (t - 0.5f);
        legTargetX[leg] = x;
        legTargetY[leg] = yNeutral;

        float baseZ = legGrounded[leg] ? groundZ[leg] : defaultZ[leg];
        if (t < 0.5f)
          desiredZ[leg] = baseZ + STEP_HEIGHT * (t * 2.0f);
        else
          desiredZ[leg] = baseZ + STEP_HEIGHT * (2.0f - t * 2.0f);

        legGrounded[leg] = false;
        debounceCnt[leg] = 0;
      }
    }
  }

  // --- Adaptasi tanah ---
  applyTerrainDescent();

  // --- Koreksi IMU (balance) ---
  // [FIX #7] Konversi ke radian sebelum dikalikan posisi (mm)
  // agar satuan konsisten: [rad] × [mm] → koreksi Z dalam mm
  // Gain perlu disesuaikan: gunakan nilai ~0.5 seperti semula (sudah disesuaikan ke radian)
  for (int leg = 0; leg < 6; leg++) {
    float z = desiredZ[leg];
    if (balanceEnabled) {
      float pitchRad = pitchFiltered * (PI / 180.0f);
      float rollRad  = rollFiltered  * (PI / 180.0f);
      float corrPitch = -balanceGainPitch * pitchRad * legTargetX[leg];
      float corrRoll  = -balanceGainRoll  * rollRad  * legTargetY[leg];
      float correction = constrain(corrPitch + corrRoll,
                                   -maxBalanceCorrectionZ, maxBalanceCorrectionZ);
      z += correction;
    }
    legTargetZ[leg] = constrain(z, -100.0f, -20.0f);
  }

  // --- Hitung IK untuk semua kaki ---
  for (int leg = 0; leg < 6; leg++) {
    computeIK(leg, legTargetX[leg], legTargetY[leg], legTargetZ[leg],
              targetAngles[leg*3], targetAngles[leg*3+1], targetAngles[leg*3+2]);
  }
}
