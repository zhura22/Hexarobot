#pragma once
#include "Config.h"

void computeIK(int leg, float x, float y, float z,
               float &coxaAngle, float &femurAngle, float &tibiaAngle) {
  // Tentukan sisi kaki (kanan/kiri)
  bool isRight = (leg < 3);
  float yLocal = isRight ? y : -y;

  // Sudut coxa (pangkal kaki)
  float coxaRad = atan2(yLocal, x);
  coxaAngle = coxaRad * 180.0f / PI;
  if (isRight) coxaAngle = 90.0f - coxaAngle;
  else         coxaAngle = 90.0f + coxaAngle;

  // Jarak horizontal setelah coxa
  float D_h = sqrt(x*x + yLocal*yLocal) - L_COXA;
  if (D_h < 0.0f) D_h = 0.0f;

  // Jarak total dari femur joint ke target
  float D = sqrt(D_h*D_h + z*z);
  D = constrain(D, fabs(L_FEMUR - L_TIBIA), L_FEMUR + L_TIBIA);

  // Sudut femur
  float alpha = atan2(z, D_h);
  float betaArg = (L_FEMUR*L_FEMUR + D*D - L_TIBIA*L_TIBIA) / (2.0f*L_FEMUR*D);
  betaArg = constrain(betaArg, -1.0f, 1.0f);
  float beta = acos(betaArg);
  float femurRad = alpha + beta;
  femurAngle = 90.0f - (femurRad * 180.0f / PI);

  // Sudut tibia
  float gammaArg = (L_FEMUR*L_FEMUR + L_TIBIA*L_TIBIA - D*D) / (2.0f*L_FEMUR*L_TIBIA);
  gammaArg = constrain(gammaArg, -1.0f, 1.0f);
  float gamma = acos(gammaArg);
  tibiaAngle = (PI - gamma) * 180.0f / PI;

  // Batasi sudut agar tidak melebihi range mekanik
  int base = leg * 3;
  coxaAngle  = constrain(coxaAngle,  minAngle[base],   maxAngle[base]);
  femurAngle = constrain(femurAngle, minAngle[base+1], maxAngle[base+1]);
  tibiaAngle = constrain(tibiaAngle, minAngle[base+2], maxAngle[base+2]);
}
