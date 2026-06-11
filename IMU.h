#pragma once
#include "Config.h"

void initIMU() {
  Wire.begin();
  byte status = mpu.begin();
  Serial.print("MPU6050 status: ");
  Serial.println(status);
  if (status != 0) {
    Serial.println("IMU tidak terdeteksi! Lanjut tanpa IMU.");
    balanceEnabled = false;
    return;
  }
  Serial.println("Kalibrasi IMU, jangan gerakkan robot...");
  mpu.calcOffsets();
  Serial.println("IMU siap.");

  // Ambil nilai awal sebagai offset
  pitchOffset = mpu.getAngleY();
  rollOffset  = mpu.getAngleX();

  // [FIX #3] Reset filtered values ke 0 setelah offset diset.
  // Sebelumnya: pitchFiltered = mpu.getAngleY() (nilai mentah, bukan terkoreksi).
  // Akibatnya iterasi filter pertama: pitchFiltered = 0.15*0 + 0.85*rawAngle → salah besar.
  // Dengan di-reset ke 0, filter mulai dari posisi level yang benar.
  pitchFiltered = 0.0f;
  rollFiltered  = 0.0f;
  pitch         = 0.0f;
  roll          = 0.0f;
}

void readIMU() {
  mpu.update();
  float rawPitch = mpu.getAngleY();
  float rawRoll  = mpu.getAngleX();
  // Hilangkan offset dan filter low-pass
  pitch = rawPitch - pitchOffset;
  roll  = rawRoll  - rollOffset;
  pitchFiltered = alphaIMU * pitch + (1.0f - alphaIMU) * pitchFiltered;
  rollFiltered  = alphaIMU * roll  + (1.0f - alphaIMU) * rollFiltered;
}
