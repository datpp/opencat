// Runs the unmodified OpenCatEsp32 Arduino sketch as an ESP-IDF component, next to Xiaozhi.
//
// The sketch is compiled as a single translation unit, the same way the Arduino IDE builds it.
// AI_BRIDGE (set in CMakeLists.txt) adds aiBridge, a thread-safe serial-like input that the
// assistant uses to send commands.
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "opencat_bridge.h"

// The Arduino IDE generates prototypes for functions defined in the .ino; do it by hand here.
void quickDemo();

#include "OpenCatEsp32.ino"

#define OPENCAT_TASK_STACK 16384
#define OPENCAT_TASK_PRIORITY 1  // below Xiaozhi's opus_codec (2) and audio tasks (4, 8): audio first, servos a few ms later
#define OPENCAT_TASK_CORE 1

static volatile bool opencatRunning = false;
static volatile bool interruptRequested = false;

// Drop the remaining steps of a "q..." sequence. Runs in the OpenCat task only.
static void clearTaskQueue() {
  while (tQueue->size() > 0) {
    delete tQueue->front();
    tQueue->pop_front();
  }
  taskInterval = 0;  // don't wait for the delay of the step that is currently running
}

static void opencatTask(void *) {
  setup();
  opencatRunning = true;
  for (;;) {
    if (interruptRequested) {
      interruptRequested = false;
      clearTaskQueue();
    }
    loop();
    vTaskDelay(1);  // yield every loop so lower-priority tasks and the idle-task watchdog get CPU time
  }
}

extern "C" void opencat_start(void) {
  static bool started = false;
  if (started)
    return;
  started = true;
  aiBridge.begin();
  initArduino();  // CONFIG_AUTOSTART_ARDUINO is off: Xiaozhi owns app_main()
  xTaskCreatePinnedToCore(opencatTask, "opencat", OPENCAT_TASK_STACK, NULL, OPENCAT_TASK_PRIORITY, NULL, OPENCAT_TASK_CORE);
}

extern "C" bool opencat_send_command(const char *cmd, bool interrupt) {
  if (!opencatRunning)
    return false;
  if (interrupt)
    interruptRequested = true;
  return aiBridge.send(cmd);
}

extern "C" void opencat_get_status(opencat_status_t *status) {
  if (status == NULL)
    return;
  memset(status, 0, sizeof(*status));
#ifdef VOLTAGE
  status->battery_voltage = lastVoltage;
  status->low_battery = lowBatteryQ;
#endif
#ifdef GYRO_PIN
  status->yaw = ypr[0];
  status->pitch = ypr[1];
  status->roll = ypr[2];
#endif
  if (opencatRunning && lastCmd != NULL)
    strlcpy(status->last_command, lastCmd, sizeof(status->last_command));
  status->busy = opencatRunning && (aiBridge.available() > 0 || (tQueue != NULL && !tQueue->cleared()));
}
