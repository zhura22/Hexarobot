/*
 * RobotHexapod — ESP32
 * 6 kaki | 18 servo via PCA9685 | IMU MPU6050 | Web Controller (WiFi)
 *
 * Changelog fix:
 *  [FIX #1] angleToPulse: ganti map() → floating point (Servos.h)
 *  [FIX #2] ROTATE gait: tripod phase offset per kaki (Gait.h)
 *  [FIX #3] IMU init: reset pitchFiltered/rollFiltered ke 0 (IMU.h)
 *  [FIX #4] danceSequence: timer global + reset saat re-entry (Gait.h & processCommand)
 *  [FIX #5] WebServer.h → WebController.h (hindari konflik nama library)
 *  [FIX #6] handleWebServer() dipanggil setiap loop(), bukan dalam timer 20ms
 *  [FIX #7] Balance koreksi: konversi derajat → radian sebelum × posisi (mm)
 */

#include <WiFi.h>
#include "Config.h"
#include "Servos.h"
#include "IMU.h"
#include "Gait.h"
#include "WebController.h"   // [FIX #5] ganti dari "WebServer.h"

// ---------- WiFi ----------
const char* WIFI_SSID = "NamaWiFi";     // ← ganti sesuai jaringan
const char* WIFI_PASS = "PasswordWiFi"; // ← ganti sesuai jaringan

// ============================================================
// DEFINISI VARIABEL GLOBAL (deklarasi extern ada di Config.h)
// ============================================================

// PIN limit switch
const int limitPins[6] = {34, 35, 32, 33, 25, 26};

// Hardware
Adafruit_PWMServoDriver pwm;
MPU6050 mpu(Wire);

// Servo range & offset
float minAngle[18];
float maxAngle[18];
float servoOffset[18];

// Geometri (mm)
const float L_COXA  = 27.0f;
const float L_FEMUR = 55.0f;
const float L_TIBIA = 70.0f;

// Posisi default kaki
float defaultX[6] = { 80.0f,  80.0f,  0.0f, -80.0f, -80.0f,  0.0f};
float defaultY[6] = {-60.0f,  60.0f, 80.0f, -60.0f,  60.0f, 80.0f};
float defaultZ[6] = {-60.0f, -60.0f,-60.0f, -60.0f, -60.0f,-60.0f};

// Parameter gait
const float STEP_LENGTH   = 30.0f;
const float STEP_HEIGHT   = 25.0f;
const float CYCLE_TIME    = 800.0f;  // ms per siklus penuh
const float STEP_SIZE     = 2.0f;    // derajat per tick
const int   UPDATE_INTERVAL = 20;    // ms

// State gait
float gaitPhase       = 0.0f;
float currentAngles[18];
float targetAngles[18];
float legTargetX[6];
float legTargetY[6];
float legTargetZ[6];

// Terrain adaptation
bool  terrainAdaptEnabled = false;
float groundZ[6];
bool  legGrounded[6];
int   debounceCnt[6];
const int DEBOUNCE_THRESH = 3;
float desiredZ[6];
const float DESCENT_STEP  = 1.0f;
bool  lastStanceState[6];

// IMU
float pitch          = 0.0f;
float roll           = 0.0f;
float pitchFiltered  = 0.0f;
float rollFiltered   = 0.0f;
float pitchOffset    = 0.0f;
float rollOffset     = 0.0f;
float alphaIMU       = 0.15f;
bool  balanceEnabled = false;
float balanceGainPitch = 0.5f;
float balanceGainRoll  = 0.5f;
const float maxBalanceCorrectionZ = 15.0f;
unsigned long lastIMUPrint = 0;

// Mode
Mode currentMode = STOP;

// Test kaki
bool  testLegActive  = false;
int   testLegIndex   = 0;
int   testPhase      = 0;
unsigned long testWaitUntil = 0;

// Auto kalibrasi servo
bool  autoCalibActive = false;
int   autoCalibServo  = -1;
int   autoCalibPhase  = 0;
unsigned long autoCalibWait = 0;

// Timer loop
unsigned long lastUpdate = 0;

// [FIX #4] Timer dance global agar bisa di-reset dari processCommand
unsigned long danceStartTime = 0;

// ============================================================
// PROSES PERINTAH
// ============================================================
void processCommand(char c) {
  switch (c) {
    case 'F': currentMode = FORWARD;      break;
    case 'B': currentMode = BACKWARD;     break;
    case 'Q': currentMode = ROTATE_LEFT;  break;
    case 'E': currentMode = ROTATE_RIGHT; break;
    case 'L': currentMode = TURN_LEFT;    break;
    case 'R': currentMode = TURN_RIGHT;   break;
    case 'S': currentMode = STOP; standPose(); break;
    case 'A': currentMode = AUTO;         break;

    case 'D':
      // [FIX #4] Reset timer setiap kali DANCE diaktifkan, bukan hanya pertama kali
      danceStartTime = millis();
      currentMode = DANCE;
      break;

    case 'V': balanceEnabled = true;  Serial.println("Balance ON");  break;
    case 'v': balanceEnabled = false; Serial.println("Balance OFF"); break;
    case 'T': terrainAdaptEnabled = true;  Serial.println("Terrain ON");  break;
    case 't': terrainAdaptEnabled = false; Serial.println("Terrain OFF"); break;

    case 'C':
      currentMode      = CALIBRATE;
      autoCalibActive  = true;
      autoCalibServo   = -1;
      autoCalibPhase   = 0;
      Serial.println("Auto-sweep kalibrasi dimulai...");
      break;

    // Pilih kaki untuk test (1-6)
    case '1': case '2': case '3':
    case '4': case '5': case '6':
      testLegIndex  = c - '1';
      testLegActive = true;
      testPhase     = 0;
      Serial.print("Test kaki: "); Serial.println(testLegIndex);
      break;

    default:
      Serial.print("Perintah tidak dikenal: "); Serial.println(c);
      break;
  }
}

// ============================================================
// SETUP
// ============================================================
void setup() {
  Serial.begin(115200);
  Serial.println("\n=== RobotHexapod Boot ===");

  // Limit switch (input pull-up internal)
  for (int i = 0; i < 6; i++) {
    pinMode(limitPins[i], INPUT_PULLUP);
  }

  // PCA9685
  pwm.begin();
  pwm.setPWMFreq(SERVO_FREQ);
  delay(100);

  // Init sudut default servo
  for (int i = 0; i < 18; i++) {
    minAngle[i]    = 20.0f;
    maxAngle[i]    = 160.0f;
    servoOffset[i] = 0.0f;
    currentAngles[i] = 90.0f;
    targetAngles[i]  = 90.0f;
  }
  sendServoPositions();
  delay(500);

  // IMU
  initIMU();

  // Pose berdiri
  standPose();

  // WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Menghubungkan WiFi");
  unsigned long wStart = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - wStart < 10000) {
    delay(250); Serial.print(".");
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi terhubung! IP: " + WiFi.localIP().toString());
    initWebServer();
  } else {
    Serial.println("\nWiFi gagal — mode Serial saja.");
  }

  lastUpdate = millis();
  Serial.println("=== Siap ===");
}

// ============================================================
// LOOP
// ============================================================
void loop() {
  // [FIX #6] handleWebServer() dipanggil SETIAP iterasi loop,
  // bukan di dalam blok timer 20ms — agar web UI tetap responsif
  handleWebServer();

  // Perintah via Serial
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n' && c != '\r') {
      processCommand(c);
    }
  }

  unsigned long now = millis();
  if (now - lastUpdate >= UPDATE_INTERVAL) {
    lastUpdate = now;

    // Baca IMU
    readIMU();

    // Log IMU setiap 2 detik
    if (now - lastIMUPrint >= 2000) {
      lastIMUPrint = now;
      Serial.printf("IMU | Pitch: %.1f°  Roll: %.1f° | Mode: %d\n",
                    pitchFiltered, rollFiltered, (int)currentMode);
    }

    // Ground contact (limit switch)
    updateGroundContact();

    // Update gait / posisi kaki
    if (testLegActive) {
      testLegSequence();
    } else if (autoCalibActive) {
      autoCalibSequence();
    } else {
      updateGait();
    }

    // Smooth servo movement
    updateServos();
    sendServoPositions();
  }
}
