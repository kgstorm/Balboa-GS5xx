#pragma once

#include <stdint.h>

namespace esp32_spa {

class TemperatureController {
 public:
  enum class Status { IDLE, ADJUSTING, REACHED, FAILED };

  bool request(int target, uint32_t now) {
    if (target < 15 || target > 105) return false;
    target_ = target;
    if (status_ != Status::ADJUSTING) {
      status_ = Status::ADJUSTING;
      state_ = State::WAIT_IDLE;
      since_ = now;
      idle_started_ = now;
      presses_ = 0;
      direction_ = 0;
      error_ = "";
    }
    return true;
  }

  bool active() const { return status_ == Status::ADJUSTING; }
  Status status() const { return status_; }
  const char *error() const { return error_; }
  int target() const { return target_; }

  void fail(const char *error) {
    status_ = Status::FAILED;
    error_ = error;
  }

  // The display may not react to a manual press straight away.
  void note_manual_press(uint32_t now) { manual_press_ = now; }

  // Returns true when the physical Temp output should be pulsed.
  bool tick(uint32_t now, bool display_idle) {
    // Tracked between requests so an already idle spa responds immediately.
    if (!display_idle) last_busy_ = now;
    if (!active()) return false;
    if (state_ == State::WAIT_IDLE) {
      if (now - idle_started_ >= IDLE_TIMEOUT_MS) {
        fail("Timed out waiting for the normal display");
        return false;
      }
      if (display_idle && now - last_busy_ >= IDLE_WAIT_MS && now - manual_press_ >= MANUAL_PRESS_WAIT_MS)
        return press(now, State::WAIT_INITIAL);
    }
    if (state_ == State::READY && now - since_ >= PRESS_INTERVAL_MS) {
      if (current_ == target_) {
        status_ = Status::REACHED;
      } else if (direction_ != 0 && direction_ != sign(target_ - current_)) {
        direction_ = 0;
        state_ = State::WAIT_IDLE;
        since_ = now;
        idle_started_ = now;
      } else {
        return press(now, State::WAIT_STEP);
      }
    }
    if ((state_ == State::WAIT_INITIAL || state_ == State::WAIT_STEP) &&
        now - since_ >= FEEDBACK_TIMEOUT_MS) {
      fail("Timed out waiting for set-temperature feedback");
    }
    return false;
  }

  void observe(int value, uint32_t now) {
    if (!active()) return;
    if (state_ == State::WAIT_INITIAL) {
      current_ = value;
      direction_ = 0;
      state_ = State::READY;
      since_ = now;
    } else if (state_ == State::READY && value != current_) {
      fail("Unexpected set-temperature change");
    } else if (state_ == State::WAIT_STEP && value != current_) {
      const int change = value - current_;
      if (change != 1 && change != -1) {
        fail("Unexpected set-temperature change");
        return;
      }
      current_ = value;
      direction_ = sign(change);
      state_ = State::READY;
      since_ = now;
    }
  }

 private:
  enum class State { WAIT_IDLE, WAIT_INITIAL, READY, WAIT_STEP };
  static constexpr uint32_t IDLE_WAIT_MS = 5000;
  static constexpr uint32_t IDLE_TIMEOUT_MS = 20000;
  static constexpr uint32_t MANUAL_PRESS_WAIT_MS = 1000;
  static constexpr uint32_t PRESS_INTERVAL_MS = 400;
  static constexpr uint32_t FEEDBACK_TIMEOUT_MS = 3000;
  static constexpr unsigned MAX_PRESSES = 150;

  static int sign(int value) { return (value > 0) - (value < 0); }

  bool press(uint32_t now, State next) {
    if (presses_ >= MAX_PRESSES) {
      fail("Temperature adjustment exceeded press limit");
      return false;
    }
    ++presses_;
    state_ = next;
    since_ = now;
    return true;
  }

  Status status_{Status::IDLE};
  State state_{State::WAIT_IDLE};
  const char *error_{""};
  uint32_t since_{0};
  uint32_t idle_started_{0};
  uint32_t last_busy_{0};
  uint32_t manual_press_{0};
  unsigned presses_{0};
  int current_{0};
  int target_{0};
  int direction_{0};
};

}  // namespace esp32_spa
