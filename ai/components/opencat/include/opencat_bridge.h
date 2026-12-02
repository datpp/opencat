// Public API of the OpenCat component, used by the Xiaozhi board code.
// OpenCat runs in its own FreeRTOS task; everything here is safe to call from other tasks.
#pragma once
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  float battery_voltage;  // volts, as last measured by OpenCat (0 before the first reading)
  bool low_battery;       // true while OpenCat refuses to move because the battery is low or absent
  float yaw, pitch, roll; // degrees, from the IMU
  char last_command[24];  // last skill or command OpenCat executed, e.g. "sit", "wkF"
  bool busy;              // queued commands are still waiting to run
} opencat_status_t;

// Start OpenCat (Arduino setup()/loop()) in its own task on core 1. Safe to call more than once.
void opencat_start(void);

// Queue one OpenCat serial command, exactly as typed in the serial monitor:
// "ksit", "kwkF", "m0 30", "d", or a timed sequence such as "qkwkF:3000>kup:0".
// OpenCat ignores new input while a timed sequence ("q...") is still running. With interrupt = true,
// the pending sequence is dropped first so the command takes effect immediately (use it for "stop").
// Returns false if OpenCat is not running, the command is malformed, or the queue is full.
bool opencat_send_command(const char *cmd, bool interrupt);

// Read a snapshot of the robot state (values may be up to one control loop old).
void opencat_get_status(opencat_status_t *status);

#ifdef __cplusplus
}
#endif
