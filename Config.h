#pragma once
#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>
#include <MPU6050_light.h>

// ---------- PIN LIMIT SWITCH ----------
extern const int limitPins[6];

// ---------- OBJEK GLOBAL ----------
extern Adafruit_PWMServoDriver pwm;
extern MPU6050 mpu;

// ---------- PARAMETER SERVO & PCA9685 ----------
#define SERVOMIN  102
#define SERVOMAX  512
#define SERVO_FREQ 50

extern float minAngle[18];
extern float maxAngle[18];
extern float servoOffset[18];

// ---------- GEOMETRI KAKI (mm) ----------
extern const float L_COXA;
extern const float L_FEMUR;
extern const float L_TIBIA;

extern float defaultX[6];
extern float defaultY[6];
extern float defaultZ[6];

// ---------- PARAMETER GAIT ----------
extern const float STEP_LENGTH;
extern const float STEP_HEIGHT;
extern const float CYCLE_TIME;
extern const float STEP_SIZE;
extern const int   UPDATE_INTERVAL;

// ---------- VARIABEL GAIT ----------
extern float gaitPhase;
extern float currentAngles[18];
extern float targetAngles[18];
extern float legTargetX[6];
extern float legTargetY[6];
extern float legTargetZ[6];

// ---------- TERRAIN ADAPTATION ----------
extern bool terrainAdaptEnabled;
extern float groundZ[6];
extern bool legGrounded[6];
extern int  debounceCnt[6];
extern const int DEBOUNCE_THRESH;
extern float desiredZ[6];
extern const float DESCENT_STEP;
extern bool lastStanceState[6];

// ---------- IMU ----------
extern float pitch, roll;
extern float pitchFiltered, rollFiltered;
extern float pitchOffset, rollOffset;
extern float alphaIMU;
extern bool  balanceEnabled;
extern float balanceGainPitch;
extern float balanceGainRoll;
extern const float maxBalanceCorrectionZ;

extern unsigned long lastIMUPrint;

// ---------- MODE OPERASI ----------
enum Mode {
  STOP, FORWARD, BACKWARD, ROTATE_LEFT, ROTATE_RIGHT,
  TURN_LEFT, TURN_RIGHT, DANCE, CALIBRATE, AUTO
};
extern Mode currentMode;

// ---------- TEST & KALIBRASI ----------
extern bool testLegActive;
extern int  testLegIndex;
extern int  testPhase;
extern unsigned long testWaitUntil;

extern bool autoCalibActive;
extern int  autoCalibServo;
extern int  autoCalibPhase;
extern unsigned long autoCalibWait;

extern unsigned long lastUpdate;

// ---------- DANCE TIMER (FIX: global agar bisa di-reset saat re-entry) ----------
extern unsigned long danceStartTime;

// ---------- FUNGSI GLOBAL ----------
extern void processCommand(char c);
extern void standPose();
extern void testLegSequence();
extern void autoCalibSequence();
extern void updateGait();
extern void danceSequence();
