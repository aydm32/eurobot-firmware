# Project parameters

Fill this in before coding. Status: **rule** (fixed by the rules), **measure**, **decide**.
Units: mm, g, s.

## 1. Table and match

| Name | Value | Status |
|---|---|---|
| table size | 3000 × 2000 | rule |
| border height / thickness | 70 / 22 | rule |
| throne room | 500 × 500 | rule |
| stable | 200 × 300 | rule |
| wall zone / tower zone | 200 × 400 / Ø200 | rule |
| stone | 320 × 110 × 110, about 90 g | rule |
| ball | Ø45 | rule |
| match length | 100 | rule |
| attack start | 85 | rule |

## 2. Robot limits

| Name | King | SIMA | Status |
|---|---|---|---|
| perimeter at start | ≤1200 | ≤600 | rule |
| perimeter deployed | ≤1400 | ≤700 | rule |
| height | ≤350 | 150 to 175 | rule |
| minimum footprint | none listed | larger than Ø80 | rule |
| mass | none listed | ≤1500 g | rule |
| beacon mast top | 430 ± 5 | no mast | rule |

## 3. SIMA geometry

| Name | Value | Status |
|---|---|---|
| length × width × height | | measure |
| wheel radius | | measure |
| track width | | measure |
| mass | | measure |
| top speed | | measure |

## 4. SIMA pins (ESP32-S3 mini)

Board model: ______

| Signal | Count | GPIO | Note |
|---|---|---|---|
| motor inputs | 4 to 8 | | 4 if the two motors on each side are paired |
| motor PWM enable | 0 to 4 | | depends on the driver |
| encoders | 0 to 8 | | decide whether to fit them |
| I2C SDA, SCL | 2 | | IMU and ToF |
| ToF XSHUT | 1 per sensor | | |
| IMU interrupt | 1 | | optional |
| start cord | 1 | | |
| battery voltage (ADC) | 1 | | |
| mechanism (servo, launcher) | | | decide per role |
| status LED | 1 | | |

Avoid GPIO 0, 3, 45, 46 (strapping), 19, 20 (USB) and 26 to 32 (flash).
The emergency stop should cut power in hardware, not depend on a GPIO.

## 5. Power

| Name | Value | Status |
|---|---|---|
| battery type and voltage | | decide |
| motor driver | | decide |
| motor stall current | | measure |
| regulator for 3.3 V and 5 V | | decide |

## 6. Network

| Name | Value | Status |
|---|---|---|
| link (ESP-NOW or Wi-Fi) | | decide |
| robot IDs | king = , SIMAs = | decide |
| heartbeat period | | decide |
| stop motors after silence of | | decide |

## 7. Tuning (stored per robot in NVS)

PID gains, motor deadband, IMU calibration, ToF offsets, robot ID, team colour.
