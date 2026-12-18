#include "sensors.h"
#include "config.h"

#include <Wire.h>
#include <Adafruit_VL53L1X.h>
#include <Adafruit_DRV2605.h>

static Adafruit_VL53L1X tof = Adafruit_VL53L1X();
static Adafruit_DRV2605 drv;

bool tof_ok = false;
static bool drv_ok = false;

int16_t last_distance_mm = -1;
bool obstacle_now = false;

static unsigned long last_tof_ms  = 0;
static unsigned long last_buzz_ms = 0;

void init_tof_and_haptics() {
  // both devices share the same I2C bus
  Wire.begin(I2C_SDA, I2C_SCL);

  // -------- TOF --------
  Serial.println("Init VL53L1X...");
  if (!tof.begin(0x29, &Wire)) {
    Serial.println("VL53L1X NOT FOUND");
    tof_ok = false;
  } else {
    tof_ok = true;
    tof.setTimingBudget(TOF_TIMING_BUDGET_MS);
    tof.startRanging();
    Serial.println("VL53L1X OK");
  }

  // -------- HAPTICS --------
  Serial.println("Init DRV2605...");
  if (!drv.begin()) {
    Serial.println("DRV2605 NOT FOUND");
    drv_ok = false;
  } else {
    drv_ok = true;
    drv.selectLibrary(1);
    drv.setMode(DRV2605_MODE_INTTRIG);
    drv.setWaveform(0, 1);   // strong click
    drv.setWaveform(1, 0);   // end of sequence
    Serial.println("DRV2605 OK");
  }
}

void update_tof_and_haptics() {
  if (!tof_ok) return;

  unsigned long now = millis();
  if (now - last_tof_ms < TOF_INTERVAL_MS) return;
  last_tof_ms = now;

  // non-blocking: only read when a new measurement is ready
  if (!tof.dataReady()) return;

  int16_t dist = tof.distance();
  tof.clearInterrupt();

  last_distance_mm = dist;
  obstacle_now = (dist > 0 && dist < OBSTACLE_MM);

  if (!drv_ok || !obstacle_now) return;

  // map distance to buzz interval: closer = faster buzz
  int16_t d = constrain(dist, BUZZ_MIN_DISTANCE_MM, OBSTACLE_MM);
  unsigned long interval = map(d, BUZZ_MIN_DISTANCE_MM, OBSTACLE_MM,
                               BUZZ_FASTEST_MS, BUZZ_SLOWEST_MS);

  if (now - last_buzz_ms >= interval) {
    drv.go();   // fire one haptic effect
    last_buzz_ms = now;
  }
}
