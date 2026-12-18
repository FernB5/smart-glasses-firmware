#pragma once

#include <Arduino.h>

// ======= Seeed XIAO ESP32S3 Sense (OV2640) pin map =======
#define PWDN_GPIO_NUM   -1
#define RESET_GPIO_NUM  -1
#define XCLK_GPIO_NUM   10
#define SIOD_GPIO_NUM   40
#define SIOC_GPIO_NUM   39
#define Y9_GPIO_NUM     48
#define Y8_GPIO_NUM     11
#define Y7_GPIO_NUM     12
#define Y6_GPIO_NUM     14
#define Y5_GPIO_NUM     16
#define Y4_GPIO_NUM     18
#define Y3_GPIO_NUM     17
#define Y2_GPIO_NUM     15
#define VSYNC_GPIO_NUM  38
#define HREF_GPIO_NUM   47
#define PCLK_GPIO_NUM   13

// ------------ I2C pins for TOF + DRV2605 -----------------
// On the XIAO ESP32S3, D4/D5 are the header pins labelled SDA/SCL.
#define I2C_SDA D4
#define I2C_SCL D5

// ------------- Camera settings ---------------------------
// Captures use SVGA for better AI results, the live preview
// drops to QVGA to keep the frame rate up and the board cooler.
const int CAPTURE_JPEG_QUALITY = 10;   // lower = better quality
const int STREAM_JPEG_QUALITY  = 12;
const unsigned long STREAM_FRAME_DELAY_MS = 30;

// ------------- Obstacle detection ------------------------
const int OBSTACLE_MM = 800;                  // start buzzing below ~0.8 m
const unsigned long TOF_INTERVAL_MS = 60;     // check ~16 times/sec
const int TOF_TIMING_BUDGET_MS = 50;

// Buzz interval scales with distance: closer = faster
const int BUZZ_MIN_DISTANCE_MM = 100;
const unsigned long BUZZ_FASTEST_MS = 80;     // very close
const unsigned long BUZZ_SLOWEST_MS = 600;    // near the threshold

// ------------- Wi-Fi -------------------------------------
const unsigned long WIFI_CONNECT_TIMEOUT_MS = 10000;
const int WIFI_TX_POWER = 40;                 // units of 0.25 dBm, so ~10 dBm
