### Exercise 3: Interrupt-Driven UART CLI & Ring Buffer
* **Concepts:** UART/LPUART (`UART2` via ST-LINK VCP), `HAL_UART_Receive_IT()`, Ring Buffer (Circular FIFO), String parsing.
* **Hardware:** Nucleo USB (ST-LINK Virtual COM Port), Relay, Onboard LED.
* **Scenario:** Build an interactive command-line interface over serial (115200 baud, 8N1). Support commands: `help`, `led on`, `led off`, `relay toggle`, and `status` (prints uptime in ms and current pin states).
* **Constraints:** Never use blocking `HAL_UART_Receive()` in the main loop. Incoming bytes must be stored in a ring buffer via ISR and parsed in the main loop.
* **Tasks:**
  - [ ] Implement a lock-free single-producer/single-consumer ring buffer (`ringbuf.c` / `ringbuf.h`).
  - [ ] Configure `UART2` with RX interrupt enabled and feed received bytes into the ring buffer.
  - [ ] Parse newline-terminated commands (`\r\n` or `\n`) and respond without blocking.
  - [ ] **Logic Analyzer:** Probe UART TX/RX (or verify with terminal + toggle a debug GPIO pin on each parsed command) to confirm no dropped characters during rapid typing.