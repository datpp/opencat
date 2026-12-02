// Command channel between OpenCat and an on-board AI assistant (e.g. Xiaozhi) that runs in another
// FreeRTOS task on the same ESP32-S3.
//
// The assistant calls aiBridge.send("kwkF") from its own task. OpenCat reads the bytes like one more
// serial port (see read_serial() in moduleManager.h and the interruption check in skill.h), so every
// existing serial command works unchanged.
//
// Only lower-case (ASCII, newline-terminated) tokens are supported. Upper-case binary tokens need the
// '~' terminator and raw bytes, which an LLM should not produce.
#pragma once
#ifdef AI_BRIDGE
#include <freertos/FreeRTOS.h>
#include <freertos/stream_buffer.h>
#include <freertos/semphr.h>

#define AI_BRIDGE_BUFFER_SIZE 512
#define AI_BRIDGE_MAX_CMD_LEN 128

class AiBridgeStream : public Stream {
private:
  StreamBufferHandle_t buffer_ = NULL;
  SemaphoreHandle_t writeLock_ = NULL;
  int peeked_ = -1;

public:
  void begin() {
    if (buffer_ == NULL) {
      buffer_ = xStreamBufferCreate(AI_BRIDGE_BUFFER_SIZE, 1);
      writeLock_ = xSemaphoreCreateMutex();
    }
  }

  // Called from the assistant's task. Returns false if the command is invalid or the buffer is full.
  bool send(const char *cmd) {
    if (buffer_ == NULL || cmd == NULL)
      return false;
    size_t len = strnlen(cmd, AI_BRIDGE_MAX_CMD_LEN + 1);
    if (len == 0 || len > AI_BRIDGE_MAX_CMD_LEN || (cmd[0] >= 'A' && cmd[0] <= 'Z' && cmd[0] != 'X'))
      return false;
    char line[AI_BRIDGE_MAX_CMD_LEN + 2];
    memcpy(line, cmd, len);
    line[len++] = '\n';  // one write, so the reader never sees half a command
    bool ok = false;
    if (xSemaphoreTake(writeLock_, pdMS_TO_TICKS(100)) == pdTRUE) {
      if (xStreamBufferSpacesAvailable(buffer_) >= len)
        ok = xStreamBufferSend(buffer_, line, len, 0) == len;
      xSemaphoreGive(writeLock_);
    }
    return ok;
  }

  // Stream interface, used only by the OpenCat task.
  int available() override {
    if (buffer_ == NULL)
      return 0;
    return (peeked_ >= 0 ? 1 : 0) + (int)xStreamBufferBytesAvailable(buffer_);
  }
  int peek() override {
    if (peeked_ < 0 && buffer_ != NULL) {
      uint8_t c;
      if (xStreamBufferReceive(buffer_, &c, 1, 0) == 1)
        peeked_ = c;
    }
    return peeked_;
  }
  int read() override {
    int c = peek();
    peeked_ = -1;
    return c;
  }
  size_t write(uint8_t) override {
    return 1;  // replies go to the other ports through printToAllPorts()
  }
};

AiBridgeStream aiBridge;
#endif
