### Exercise 1: Non-Blocking Heartbeat & Debounced State Machine
* **Concepts:** GPIO Output/Input, `HAL_GetTick()`, Non-blocking timers, Software Debouncing, Finite State Machines (FSM).
* **Hardware:** Onboard LED (`LD2` on `PA5`), User Button (`B1` on `PC13`).
* **Scenario:** Implement a 4-state LED controller (`OFF`, `SLOW_BLINK` 1 Hz, `FAST_BLINK` 5 Hz, `SOLID_ON`). Pressing `B1` cycles to the next state; holding `B1` for > 1.5 seconds resets to `OFF`.
* **Constraints:** **Zero calls to `HAL_Delay()`** inside `while (1)`.
* **Tasks:**
  - [ ] Implement a non-blocking tick-based scheduler using `HAL_GetTick()`.
  - [ ] Write a reusable button debouncer module (`button.c` / `button.h`) that detects `SHORT_PRESS` and `LONG_PRESS` events.
  - [ ] **Logic Analyzer:** Capture `PA5` and verify exact 1 Hz (500 ms high / 500 ms low) and 5 Hz (100 ms high / 100 ms low) periods.
  - [ ] **Stretch Goal:** Add a `DOUBLE_CLICK` event to toggle a "SOS" Morse code pattern.
