# STM32G474RE Embedded Programming Track (Exercism-Style)

* **Board:** Nucleo-G474RE (Cortex-M4 @ 170 MHz, 512 KB Flash, 128 KB SRAM)
* **Framework & Toolchain:** STM32 HAL, STM32CubeMX (CMake project generation), VS Code + STM32 VS Code Extension
* **Verification Tool:** Logic Analyzer
* **Hardware Kit:** Ultrasonic (HC-SR04), Analog Joystick, 1602A LCD (I2C), OLED (I2C), IR Obstacle Sensor (MH-Sensor / Flying Fish), Relay Module, 2× SG90 Servos, ESP32 boards.

---

## Phase 0: Environment & Hardware Safety Checklist

Before starting the exercises, verify your toolchain and hardware safety setup:

- [ ] **Toolchain Check:** Generate a CMake project in STM32CubeMX for `STM32G474RETx`, open it in VS Code with the STM32 extension, build, flash, and hit a breakpoint in `main()`.
- [ ] **Logic Analyzer Check:** Connect GND and 1 channel to `PA5` (onboard LD2 LED) and verify you can capture a 1 Hz toggle.
- [ ] **5V Tolerance Awareness:** Check the STM32G474RE datasheet pinout table. Only pins marked **FT** (Five-volt Tolerant) can safely accept 5V logic (e.g., HC-SR04 `ECHO` pin). Avoid connecting 5V signals to non-FT or analog-configured pins.
- [ ] **Power Safety:** Do not power the 2× SG90 servos and relay coil simultaneously from the Nucleo's 3.3V pin. Use the Nucleo's 5V pin only for light testing (1 servo, no load), and use an external 5V supply (with **common GND**) when running both servos + relay.

---

## Track 1: Bare-Metal Foundations & Non-Blocking Design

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

### Exercise 3: Interrupt-Driven UART CLI & Ring Buffer
* **Concepts:** UART/LPUART (`LPUART1` via ST-LINK VCP), `HAL_UART_Receive_IT()`, Ring Buffer (Circular FIFO), String parsing.
* **Hardware:** Nucleo USB (ST-LINK Virtual COM Port), Relay, Onboard LED.
* **Scenario:** Build an interactive command-line interface over serial (115200 baud, 8N1). Support commands: `help`, `led on`, `led off`, `relay toggle`, and `status` (prints uptime in ms and current pin states).
* **Constraints:** Never use blocking `HAL_UART_Receive()` in the main loop. Incoming bytes must be stored in a ring buffer via ISR and parsed in the main loop.
* **Tasks:**
  - [ ] Implement a lock-free single-producer/single-consumer ring buffer (`ringbuf.c` / `ringbuf.h`).
  - [ ] Configure `LPUART1` with RX interrupt enabled and feed received bytes into the ring buffer.
  - [ ] Parse newline-terminated commands (`\r\n` or `\n`) and respond without blocking.
  - [ ] **Logic Analyzer:** Probe UART TX/RX (or verify with terminal + toggle a debug GPIO pin on each parsed command) to confirm no dropped characters during rapid typing.

---

## Track 2: Hardware Timers, PWM & Precision Timing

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

### Exercise 5: Ultrasonic Rangefinder via Input Capture
* **Concepts:** Timer Input Capture (`HAL_TIM_IC_CaptureCallback`), Microsecond pulse generation, Edge polarity switching, Timeouts.
* **Hardware:** Ultrasonic Sensor (HC-SR04).
* **Scenario:** Measure distance in millimeters (20 mm – 4000 mm) using a hardware timer configured for Input Capture to measure the `ECHO` pulse width with 1 µs resolution.
* **Constraints:** No polling loops (`while(HAL_GPIO_ReadPin(...) == 0)`) to measure the echo pulse. Handle "out of range" (no echo received within 30 ms) gracefully without hanging.
* **Tasks:**
  - [ ] Generate a precise 10 µs `TRIG` pulse (using a timer or DWT cycle counter).
  - [ ] Capture rising and falling edges of `ECHO` in `HAL_TIM_IC_CaptureCallback()` and compute `distance_mm`.
  - [ ] Implement a 5-sample moving average or median filter to stabilize readings.
  - [ ] **Logic Analyzer:** Capture `TRIG` and `ECHO` together. Manually calculate the distance from the captured pulse width ($\text{mm} = \frac{\text{pulse\_us} \times 0.343}{2}$) and verify it matches your firmware output.

---

## Track 3: Analog, DMA & STM32G4 Peripherals

### Exercise 6: Joystick-Controlled Pan-Tilt with ADC + Circular DMA
* **Concepts:** Multi-channel ADC (`ADC1`), Circular DMA (`HAL_ADC_Start_DMA`), Deadzone filtering, Sensor-to-Actuator mapping.
* **Hardware:** Analog Joystick (VRx, VRy, SW), 2× SG90 Servos.
* **Scenario:** Read the X and Y axes of the joystick continuously in the background using ADC + Circular DMA (zero CPU overhead for sampling). Map the joystick position to the pan/tilt servos, and use the joystick push-button (`SW`) to center both servos to 90°.
* **Constraints:** The CPU must not call `HAL_ADC_PollForConversion()`.
* **Tasks:**
  - [ ] Configure `ADC1` with 2 channels in Scan + Continuous mode, linked to a circular DMA channel writing into `uint16_t adc_buf[2]`.
  - [ ] Implement a center deadzone (e.g., $\pm 150$ ADC counts around 2048) so the servos don't jitter when the stick is released.
  - [ ] Map the filtered ADC values to servo angles (either direct position mode or velocity mode).
  - [ ] **Logic Analyzer:** Probe the servo PWM outputs while moving the joystick to confirm smooth, jitter-free pulse width transitions.

### Exercise 7: STM32G4 Hardware Accelerators (DAC + CORDIC)
* **Concepts:** On-chip DAC (`DAC1`), Timer-triggered DMA to DAC, STM32G4 CORDIC coprocessor (hardware trigonometry).
* **Hardware:** Nucleo-G474RE only (probe `PA4` DAC output, or use a PWM pin if inspecting with logic analyzer).
* **Scenario:** Use the STM32G4's dedicated **CORDIC** hardware accelerator to compute a 100-point sine lookup table, and benchmark its execution time (in CPU cycles via `DWT->CYCCNT`) against standard `math.h` `sinf()`.
* **Tasks:**
  - [ ] Enable `CORDIC` in CubeMX and compute `sin(x)` in Q1.31 fixed-point format.
  - [ ] Benchmark `CORDIC` vs `sinf()` and print the cycle counts over UART.
  - [ ] **Stretch Goal:** Feed the generated sine table to `DAC1` via Timer + DMA to output a continuous analog sine wave (or feed it to a Servo PWM channel for a smooth sinusoidal sweep).

---

## Track 4: Communication Buses & Custom Drivers

### Exercise 8: Custom I2C Driver from Scratch — 1602A LCD
* **Concepts:** I2C Master (`HAL_I2C_Master_Transmit`), PCF8574 I/O expander, HD44780 4-bit initialization sequence, Bitwise manipulation.
* **Hardware:** 1602A LCD with I2C backpack.
* **Scenario:** Write your own clean, modular driver (`lcd1602.c` / `lcd1602.h`) without copy-pasting a third-party library. Display live Ultrasonic distance on Line 1 and IR/Relay status on Line 2.
* **Constraints:** Do not hardcode the I2C address—implement an I2C bus scanner function at boot using `HAL_I2C_IsDeviceReady()` that prints all detected addresses over UART.
* **Tasks:**
  - [ ] Implement an I2C bus scanner and confirm the PCF8574 address (typically `0x27` or `0x3F`, shifted left by 1 for HAL).
  - [ ] Implement the HD44780 4-bit init sequence, `lcd_clear()`, `lcd_set_cursor(row, col)`, and `lcd_printf()`.
  - [ ] **Logic Analyzer:** Attach probes to `SCL` and `SDA` with the I2C protocol decoder enabled. Verify Start/Stop conditions, ACK bits, and the exact nibble sequence sent for the character `'A'` (`0x41`).

### Exercise 9: Shared I2C Bus & Framebuffer — OLED Dashboard
* **Concepts:** I2C Bus Sharing (multiple slaves), Non-blocking I2C DMA (`HAL_I2C_Mem_Write_DMA`), 1-bit Graphics Framebuffer.
* **Hardware:** I2C OLED (SSD1306 128×64) **and** 1602A LCD on the **same** I2C peripheral (`I2C1`).
* **Scenario:** Render a live graphical bar-graph of the Joystick X/Y position on the OLED while simultaneously updating text on the 1602A LCD.
* **Constraints:** Push the 1024-byte OLED framebuffer using **I2C DMA** so the CPU isn't stalled during screen refreshes. Handle bus busy states cleanly.
* **Tasks:**
  - [ ] Initialize the SSD1306 and maintain a 1024-byte RAM framebuffer (`oled_draw_pixel`, `oled_draw_rect`).
  - [ ] Implement a bus-ready check so the 1602A LCD never collides with an ongoing OLED DMA transfer.
  - [ ] **Logic Analyzer:** Capture `SCL`/`SDA` at 400 kHz (Fast Mode). Verify both slave addresses (`0x3C` for OLED and `0x27`/`0x3F` for 1602A) coexisting cleanly without NACKs or bus lockups.

### Exercise 10: Inter-MCU Protocol — STM32G4 ↔ ESP32
* **Concepts:** Binary framing protocol, CRC-8 / CRC-16 checksums, UART DMA + Idle Line Detection (`HAL_UARTEx_ReceiveToIdle_DMA`), ACK/NACK & Retries.
* **Hardware:** Nucleo-G474RE + 1× ESP32 (connected via UART TX/RX + common GND).
* **Scenario:** Design a binary packet protocol between the STM32 and ESP32:
  `[START: 0xAA] [CMD: 1B] [LEN: 1B] [PAYLOAD: 0..16B] [CRC8: 1B]`
  The STM32 sends sensor telemetry every 500 ms; the ESP32 replies with an `ACK` or sends a `SET_RELAY` / `SET_SERVO` command.
* **Constraints:** Must recover cleanly from corrupted bytes, partial packets, or a disconnected/rebooted ESP32.
* **Tasks:**
  - [ ] Implement a CRC-8 function shared by both STM32 and ESP32 codebases.
  - [ ] Use `HAL_UARTEx_ReceiveToIdle_DMA()` on the STM32 to receive variable-length packets efficiently.
  - [ ] **Logic Analyzer:** Probe TX and RX between STM32 and ESP32. Verify packet framing, CRC bytes, and measure round-trip ACK time.
  - [ ] **Stretch Goal:** Repeat the link using **SPI** (STM32 as Master, ESP32 as Slave) at 1 MHz+ and verify `SCLK`, `MOSI`, `MISO`, and `CS` on the logic analyzer.

---

## Track 5: Bare-Metal Capstone

### Exercise 11: Autonomous Ultrasonic Radar Turret
* **Concepts:** Full system integration, Cooperative scheduling, Error handling, Watchdog (`IWDG`).
* **Hardware:** Ultrasonic sensor mounted on SG90 Servo, OLED display, IR Obstacle sensor, Relay, Joystick.
* **Scenario:** Build a miniature radar station:
  * **Auto Mode:** Servo sweeps `15°–165°` while the Ultrasonic sensor scans and plots a live polar radar arc on the OLED.
  * **Manual Mode:** Press the Joystick button to take manual aiming control with the Joystick.
  * **Safety:** If the IR sensor triggers or an object is `< 100 mm`, trip the Relay and display `ALERT`.
  * **Reliability:** Enable the Independent Watchdog (`IWDG`) with a 1-second timeout.
* **Tasks:**
  - [ ] Integrate all drivers without any `HAL_Delay()` in the main loop.
  - [ ] Verify the `IWDG` resets the board if you intentionally inject an infinite loop via a debug command.
  - [ ] **Logic Analyzer:** Toggle a "CPU Idle" debug pin when the main loop has no work to do, and measure your bare-metal CPU utilization percentage.

---

## Track 6: FreeRTOS Track (CMSIS-RTOS v2)

*Note: Enable `FREERTOS` (CMSIS_V2 interface) in STM32CubeMX and change the HAL Timebase Source from `SysTick` to a hardware timer (e.g., `TIM6`).*

### Exercise 12: Multi-Tasking & Deterministic Timing
* **Concepts:** RTOS Tasks (`osThreadNew`), Priorities, `osDelayUntil()` vs `osDelay()`, Stack sizing & High-Water Mark.
* **Hardware:** Onboard LED, Relay, UART CLI.
* **Scenario:** Create 3 concurrent tasks:
  1. `HeartbeatTask` (Low priority): Blinks `LD2` every 500 ms.
  2. `RelayPulseTask` (Medium priority): Toggles the relay on a precise 2000 ms schedule using `osDelayUntil`.
  3. `MonitorTask` (Low priority): Prints remaining stack space (`uxTaskGetStackHighWaterMark`) for all tasks over UART every 5 seconds.
* **Tasks:**
  - [ ] Configure FreeRTOS in CubeMX with `TIM6` as HAL timebase.
  - [ ] Implement the 3 tasks and verify zero stack overflows (`configCHECK_FOR_STACK_OVERFLOW = 2`).
  - [ ] **Logic Analyzer:** Probe `LD2` and Relay pins to verify deterministic, drift-free timing.

### Exercise 13: Thread-Safe Shared I2C Bus (Mutexes)
* **Concepts:** Mutexes (`osMutexNew`), Priority Inheritance, Resource contention, Deadlock avoidance.
* **Hardware:** 1602A LCD + OLED Display on the same `I2C1` bus.
* **Scenario:** Run two independent tasks—`LcdTask` (updates 1602A every 250 ms) and `OledTask` (updates OLED every 50 ms)—both accessing `I2C1`.
* **Tasks:**
  - [ ] First, run both tasks **without** a mutex and observe the bus corruption/HAL errors on the logic analyzer.
  - [ ] Protect `I2C1` with an RTOS Mutex (with a timeout, never `osWaitForever` without error handling).
  - [ ] **Logic Analyzer:** Confirm clean, serialized I2C transactions with zero bus collisions.

### Exercise 14: Producer-Consumer Pipeline (Queues & Task Notifications)
* **Concepts:** Message Queues (`osMessageQueueNew`), ISR-to-Task Notifications (`vTaskNotifyGiveFromISR`), Decoupled architecture.
* **Hardware:** Ultrasonic sensor, Joystick (ADC+DMA), OLED, ESP32 (UART).
* **Scenario:** Decouple data acquisition from data consumption:
  * **Producers:** `UltrasonicTask` (woken by Input Capture ISR via Task Notification) and `JoystickTask` push `sensor_msg_t` structs into a central `TelemetryQueue`.
  * **Consumers:** `DisplayTask` updates the OLED, and `CommsTask` transmits packets to the ESP32.
* **Tasks:**
  - [ ] Ensure your ISR priorities are numerically `>= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY` (critical FreeRTOS rule on Cortex-M!).
  - [ ] Implement the `TelemetryQueue` and verify queue-full handling (drop oldest or log error).
  - [ ] **Logic Analyzer:** Toggle a GPIO pin in the ISR and another when `UltrasonicTask` wakes up to measure ISR-to-Task context switch latency.

### Exercise 15: RTOS Capstone — Smart Security & Telemetry Station
* **Concepts:** Full RTOS Architecture, Software Timers, Event Groups, Watchdog Task, Remote Control.
* **Hardware:** All components (Ultrasonic, IR sensor, Joystick, 2× SG90 Servos, 1602A LCD, OLED, Relay, ESP32).
* **Scenario:** Rebuild and upgrade the Capstone under FreeRTOS:
  * `SensorTask` (High): Reads Ultrasonic + IR + Joystick.
  * `ActuatorTask` (High): Drives 2× SG90 servos + Relay interlock.
  * `DisplayTask` (Medium): Manages both OLED (radar/status) and 1602A (menus) via the I2C Mutex.
  * `Esp32CommsTask` (Medium): Sends live telemetry to ESP32 and receives remote override commands.
  * `WatchdogTask` (Low): Uses an **Event Group** to verify every other task checked in within the last 1 second before kicking the hardware `IWDG`.
* **Tasks:**
  - [ ] Draw a quick task/queue/mutex architecture diagram before coding.
  - [ ] Implement all 5 tasks and verify clean operation under load.
  - [ ] Test fault tolerance: intentionally hang one task and verify `WatchdogTask` detects the missing bit and lets `IWDG` reset the system.
