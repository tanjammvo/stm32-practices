### Exercise 4: Dual-Servo Pan-Tilt Controller
* **Concepts:** General-Purpose Timers (`TIM`), Prescaler (PSC) & Auto-Reload Register (ARR) math, PWM generation (`HAL_TIM_PWM_Start`), Linear interpolation.
* **Hardware:** 2× SG90 Servo Motors.
* **Scenario:** Drive two SG90 servos simultaneously from a single timer (2 channels) at exactly 50 Hz (20 ms period). Map angles `0°–180°` to `0.5 ms – 2.5 ms` (or `1.0 ms – 2.0 ms`, calibrated to your servos).
* **Constraints:** Do not snap the servos instantly; implement a non-blocking smooth ramp (e.g., max `90°/sec`) updated every 20 ms.
* **Tasks:**
  - [ ] Calculate `PSC` and `ARR` for 170 MHz clock to achieve a 1 µs timer tick and 20,000 µs period.
  - [ ] Write a servo driver (`servo.c` / `servo.h`) with `servo_set_target_angle(id, deg)` and `servo_update()`.
  - [ ] **Logic Analyzer:** Probe both PWM channels. Verify exact 50.0 Hz frequency and measure pulse widths at 0°, 90°, and 180°.
  - [ ] **Stretch Goal:** Add UART CLI commands (`pan 45`, `tilt 120`) from Exercise 3 to control the servos live.

