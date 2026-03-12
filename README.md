# STM32WB55 Custom BLE Service with FreeRTOS

A working reference example of a **custom BLE GATT service** on the STM32WB55 (P-NUCLEO-WB55-NUCLEO), using **FreeRTOS** instead of the Sequencer middleware that ST ships in its example projects.

This repository exists because STM32CubeMX does not generate custom BLE service code when FreeRTOS is selected as the RTOS, and no complete working sample for this combination was publicly available.

---

## ⚠️ Important Warning — Do NOT Regenerate with CubeMX

> **Do not use the `.ioc` file to regenerate code with STM32CubeMX.**

STM32CubeMX currently does not support generating custom BLE service code (`custom_stm.c`, `custom_app.c`) when FreeRTOS is enabled. If you regenerate the project, CubeMX will overwrite or break the custom BLE service implementation in `STM32_WPAN/App/`.

The `.ioc` file is included only for reference (clock configuration, peripheral assignments, pin mapping). **Any code changes must be made manually.**

---

## What This Project Demonstrates

- How to integrate a **custom GATT service** with **FreeRTOS** on STM32WB55
- How the BLE stack (running on CPU2/M0+) communicates with the application (CPU1/M4) via IPCC
- How to replace ST's Sequencer-based BLE application architecture with FreeRTOS tasks and thread flags
- How to handle BLE connection/disconnection events, GATT write events, and send GATT notifications from a FreeRTOS task

---

## Hardware

- **Board:** [P-NUCLEO-WB55-NUCLEO](https://www.st.com/en/evaluation-tools/p-nucleo-wb55.html)
- **MCU:** STM32WB55RGVx (dual-core: Cortex-M4 @ 64 MHz + Cortex-M0+ for BLE radio)

### GPIO Pin Usage

| Pin | Function | Behavior |
|-----|----------|----------|
| PB5 | Heartbeat LED (LD1 Green) | Toggled every 100 ms by FreeRTOS task |
| PB0 | Connection LED (LD2 Blue) | Set HIGH on BLE connect, LOW on disconnect |
| PB1 | Command LED (LD3 Red) | Controlled via BLE write characteristic |
| PA9 | GPIO Output | Configured, reserved for user extension |

---

## BLE Service

### Advertising

- **Device Name:** `TEMPLATE`
- **Address Type:** Public
- **TX Power:** −0.15 dBm

### Device Information Service (DIS)

Standard BLE DIS with the following values (configurable in `STM32_WPAN/App/dis_app.h`):

| Field | Value |
|-------|-------|
| Manufacturer | Alpha Teknoloji |
| Model Number | NewModel |
| Serial Number | SR00001 |
| Hardware Revision | 1.0.0 |
| Firmware Revision | 1.0.0 |

### Custom Service — `sensService`

**Service UUID:** `8fe5b3d5-2e7f-4a98-2a48-7acc00000000`

#### Characteristics

| Name | UUID | Properties | Description |
|------|------|-----------|-------------|
| `sensChar` | `19ed82ae-ed21-4c9d-4145-228e00000000` | **Write** | Receive commands from BLE client |
| `sensSendChar` | `19ed82ae-ed21-4c9d-4145-228e00000001` | **Notify** | Send data to BLE client |

#### Write Characteristic — `sensChar`

Write a single ASCII byte to control GPIO PB1:

| Byte | Effect |
|------|--------|
| `'H'` (0x48) | PB1 → HIGH (LED on) |
| `'A'` (0x41) | PB1 → LOW (LED off) |

#### Notify Characteristic — `sensSendChar`

When notifications are enabled, the device sends a 5-byte packet every 100 ms:

```
[0] = 0xAA
[1] = 0xBB
[2] = 0xCC
[3] = 0xDD
[4] = counter (increments each notification)
```

---

## Architecture

### Task Structure

```
┌─────────────────────────────────────────────────────┐
│  CPU1 (Cortex-M4) — Application                     │
│                                                     │
│  sendSensorDataTask  (Normal priority, 8 KB stack)  │
│    ├─ Toggle PB5 LED                                │
│    ├─ Signal CustomAppProcess via thread flag       │
│    └─ osDelay(100 ms)                               │
│                                                     │
│  CustomAppProcess    (BLE stack priority)           │
│    └─ Wait for thread flag → send GATT notification │
│                                                     │
│  ShciUserEvtProcess  (BLE system events from CPU2)  │
│  HciUserEvtProcess   (BLE HCI events from CPU2)     │
│  AdvUpdateProcess    (Advertising management)       │
└─────────────────────────────────────────────────────┘
         ↕ IPCC (Inter-Processor Communication)
┌─────────────────────────────────────────────────────┐
│  CPU2 (Cortex-M0+) — BLE Radio Stack (ST firmware)  │
└─────────────────────────────────────────────────────┘
```

### Key Files

| File | Description |
|------|-------------|
| `Core/Src/app_freertos.c` | FreeRTOS task creation and `sendSensorDataTask` |
| `STM32_WPAN/App/custom_stm.c` | GATT service and characteristic definitions, event handler |
| `STM32_WPAN/App/custom_app.c` | Application-level BLE event handling, notification logic |
| `STM32_WPAN/App/app_ble.c` | BLE stack initialization, GAP/advertising configuration |
| `STM32_WPAN/App/dis_app.c/h` | Device Information Service |
| `Core/Inc/app_conf.h` | BLE and FreeRTOS configuration parameters |
| `STM32_WPAN/App/ble_conf.h` | BLE service feature flags |
| `Core/Src/app_entry.c` | BLE stack boot sequence (SHCI, IPCC, transport layer) |

---

## Getting Started

### Prerequisites

- [STM32CubeIDE](https://www.st.com/en/development-tools/stm32cubeide.html) (tested with 1.x)
- P-NUCLEO-WB55-NUCLEO board
- ST-LINK or J-Link programmer
- **CPU2 wireless firmware** flashed to the radio coprocessor (see below)

### CPU2 Wireless Firmware

The STM32WB55 has a dedicated Cortex-M0+ core that runs ST's BLE stack firmware. You must flash the correct binary for CPU2 separately. It is **not** part of this project.

Download the matching wireless firmware from ST's [STM32CubeWB GitHub repository](https://github.com/STMicroelectronics/STM32CubeWB/tree/master/Projects/STM32WB_Copro_Wireless_Binaries/STM32WB5x) and flash it using [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html).

Use the `stm32wb5x_BLE_Stack_full_extended_fw.bin` (or matching version) for full BLE stack support.

### Building and Flashing

1. Clone this repository
2. Open STM32CubeIDE and import as an existing project (`File → Import → Existing Projects into Workspace`)
3. Build the project (`Project → Build All`)
4. Flash via Run/Debug configuration

> Do not import or open the `.ioc` file and save — this will trigger code regeneration and overwrite the custom BLE service files.

### Testing

Use a BLE scanner app on your phone or PC:

- **nRF Connect** (Android/iOS) — recommended
- **LightBlue** (iOS/macOS)
- **BLE Scanner** (Android)

**Steps:**
1. Power on the board
2. PB5 (green LED) begins blinking — FreeRTOS task is running
3. Scan for BLE devices and connect to `TEMPLATE`
4. PB0 (blue LED) turns on — connection established
5. Navigate to the custom service (`8fe5b3d5-...`)
6. Enable notifications on `sensSendChar` — counter packets arrive every 100 ms
7. Write `H` (0x48) to `sensChar` — PB1 (red LED) turns on
8. Write `A` (0x41) to `sensChar` — PB1 (red LED) turns off
9. Disconnect — PB0 turns off, notifications stop

---

## Adapting to Your Own Application

To use this as a starting point for your own custom service:

1. **Modify `custom_stm.c`** — change the service/characteristic UUIDs and properties
2. **Modify `custom_app.c`** — implement your own write handling and notification data
3. **Modify `app_freertos.c`** — adjust the task timing and logic
4. **Update `app_conf.h`** — adjust `CFG_BLE_NUM_GATT_SERVICES` and `CFG_BLE_NUM_GATT_ATTRIBUTES` if you add/remove characteristics
5. **Update `dis_app.h`** — set your manufacturer name, model, and serial number
6. **Update `app_conf.h`** — change `CFG_GAP_DEVICE_NAME` to your device name

---

## Why Not Use the Sequencer?

ST's official BLE examples for STM32WB use a cooperative scheduler called the **Sequencer** (from `stm32_seq.h`). It is a lightweight, non-preemptive task scheduler designed for low-power use cases.

When FreeRTOS is required (e.g., for preemption, task priorities, or integration with other RTOS-based subsystems), the Sequencer must be replaced. This project demonstrates that replacement by:

- Using `osThreadFlagsSet/Wait` instead of `UTIL_SEQ_SetTask/RUN`
- Creating dedicated FreeRTOS tasks for BLE event processing (`ShciUserEvtProcess`, `HciUserEvtProcess`)
- Protecting BLE command calls with a mutex (`MtxShciId`) and semaphore (`SemShciId`)

---

## License

Source files in `Core/` and `STM32_WPAN/App/` are based on STMicroelectronics templates and are licensed under ST's standard license terms. See the `LICENSE` file in each subdirectory for details.

Middleware and driver components (`Middlewares/`, `Drivers/`) retain their original ST/ARM licenses.
