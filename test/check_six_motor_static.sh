#!/usr/bin/env sh
set -eu
for item in R_EN_ALL_PIN L_EN_ALL_PIN MOTOR_E_MASK MOTOR_A_MASK MOTOR_B_MASK M1_LPWM_MASK M2_LPWM_MASK M3_LPWM_MASK M4_LPWM_MASK M5_LPWM_MASK M6_RPWM_MASK encoderCounts encoderTransitions encoderPeakCounts sampleEncoders stopAllMotors runAllMotors; do
    grep -Fq "$item" src/main.c || { echo "FAIL missing $item"; exit 1; }
done
echo "PASS: six-motor mapping symbols present"
