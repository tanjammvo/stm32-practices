### Exercise 2: Hardware Interrupts & Proximity Safety Interlock
* **Concepts:** External Interrupts (`EXTI`), NVIC priorities, `volatile` keyword, ISR-to-main-loop flags, Active-Low logic.
* **Hardware:** IR Obstacle Sensor (MH-Sensor Flying Fish), Relay Module, Onboard LED.
* **Scenario:** Build a safety interlock for a machine. When the IR sensor detects an obstacle, an `EXTI` interrupt must immediately trip the relay (safe state) and latch an alarm. The machine cannot resume until the obstacle is cleared **and** the user presses `B1` to acknowledge.
* **Constraints:** Keep the `HAL_GPIO_EXTI_Callback()` ISR under 10 lines—no blocking calls or heavy logic inside the ISR.
* **Tasks:**
  - [ ] Configure the IR sensor pin as `EXTI` (Falling/Rising edge) and the Relay pin as Push-Pull Output.
  - [ ] Use `volatile` flags to communicate between `HAL_GPIO_EXTI_Callback()` and your main FSM.
  - [ ] **Logic Analyzer:** Probe both the IR sensor output and the Relay control pin. Measure the exact reaction latency (in microseconds) from IR trigger to Relay switch.
  - [ ] **Stretch Goal:** Add a 200 ms lockout/debounce timer in software so a flickering IR sensor does not chatter the relay.