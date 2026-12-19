#  STM32H755Nucleo-DualCore-MasterSlave-AudioDSP-HMI-DUALfreertos

> **⚠️ WORK IN PROGRESS (INITIAL DEVELOPMENT):**  
> This repository contains the early-stage firmware architecture for the dual-core **STM32H755ZI-Q** audio DSP & HMI workstation. Hardware boot synchronization (`HSEM`), `SRAM4` shared memory bridge, 6-channel audio capture (`CM7`), and low-level `ST7789` drivers (`CM4`) are implemented; the 4-screen UI and multi-mic spectrum pipeline are currently under active development.

---

## 🛠️ Dual-Core STM32H755 Engineering Rules & Practical Gotchas

Developing an Asymmetric Multi-Processing (**AMP**) project on **STM32H755** (`Cortex-M7` + `Cortex-M4`) in STM32CubeMX and STM32CubeIDE requires following specific architectural and workflow rules to prevent clock conflicts, DMA cache corruption, and linker duplication errors:

1. **Clock Domain Partitioning (`SystemClock_Config` & `RCC_PLL1VCOWIDE`):**
   * Digital MEMS microphones (**INMP441**) require exact audio-rate clocks (`PLL3`), which differ from display SPI timing requirements. **Cortex-M7** must run at maximum performance (`400 MHz`) to handle real-time audio DMA and USB, while **Cortex-M4** (`200 MHz`) manages the slower TFT display updates without stalling audio interrupts.
2. **Maximum Core Power Regulation (`VOS1`):**
   * Always configure the internal power regulator to **Voltage Scale 1 (`VOS1`)** without low-power throttling (`HAL_PWREx_ConfigSupply` + `__HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1)`). This prevents voltage drops and clock lock failures when initializing high-speed PLLs and peripheral buses.
3. **Mandatory MPU Non-Cacheable Region Setup (`Cortex-M7`):**
   * Because Cortex-M7 has an L1 data cache, DMA buffers (`RAM_D2` at `0x30000000`) and inter-core shared memory (`SRAM4` at `0x38000000`) must be explicitly marked as **Shareable & Non-Cacheable** in `MPU_Config()` to avoid cache coherency bugs:
   ```c
   void MPU_Config(void) {
     MPU_Region_InitTypeDef MPU_InitStruct = {0};
     HAL_MPU_Disable();

     MPU_InitStruct.Enable           = MPU_REGION_ENABLE;
     MPU_InitStruct.Number           = MPU_REGION_NUMBER0;
     MPU_InitStruct.BaseAddress      = 0x30000000; // RAM_D2 for DMA1
     MPU_InitStruct.Size             = MPU_REGION_SIZE_256KB;
     MPU_InitStruct.SubRegionDisable = 0x00;
     MPU_InitStruct.TypeExtField     = MPU_TEX_LEVEL1;
     MPU_InitStruct.AccessPermission = MPU_REGION_FULL_ACCESS;
     MPU_InitStruct.DisableExec      = MPU_INSTRUCTION_ACCESS_DISABLE;
     MPU_InitStruct.IsShareable      = MPU_ACCESS_SHAREABLE;
     MPU_InitStruct.IsCacheable      = MPU_ACCESS_NOT_CACHEABLE;
     MPU_InitStruct.IsBufferable     = MPU_ACCESS_NOT_BUFFERABLE;

     HAL_MPU_ConfigRegion(&MPU_InitStruct);
     HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
   }
   ```
4. **Shared HAL Drivers (`CM7` → `CM4`):**
   * In a dual-core STM32CubeMX project, **Cortex-M4** shares the HAL driver source files generated under the **Cortex-M7** project tree rather than maintaining a separate duplicate HAL folder.
5. **Manual `Middlewares/Third_Party` (FreeRTOS) Management:**
   * When regenerating code in STM32CubeMX, `Third_Party` middleware files (such as FreeRTOS ports) may be wiped or skipped, or HAL peripheral functions may get duplicated in `main.c` if separate `.c/.h` generation is unchecked. Always verify `Third_Party` sources from the STM32CubeH7 repository and clean up unused port files after regeneration.
6. **Multi-Threaded Thread-Safe Strategy in Project Manager:**
   * In CubeMX **Project Manager → Code Generator**, always enable multi-threaded/reentrant library support so `malloc` and standard C libraries operate safely across FreeRTOS tasks.
7. **SWD Debug Interface (`Serial Wire`):**
   * Explicitly enable **`SYS → Debug: Serial Wire`** on the **Cortex-M7** context in CubeMX; otherwise, ST-LINK flashing and debugging will lock out after the first firmware upload.
8. **Custom Bit-Bang SPI Driver for Chinese TFT Displays (`ST7789`):**
   * Hardware HAL SPI often runs at excessive speeds or incompatible clock phase/polarity (`Mode 2`) for budget Chinese TFT modules (rated around `1 MHz` in `Mode 0 / Mode 3`). A custom software **Bit-Bang** driver (`lcd_gmt.c`) provides deterministic timing and ~100% reliability compared to hardware SPI on long breadboard wires.
9. **Common Shared Folder (`Common/Inc/shared_space.h`):**
   * Place all inter-processor headers (such as `shared_space.h` mapped to `SRAM4`) inside the shared `Common/Inc/` directory and add its path to the include/linker settings of **both** `CM7` and `CM4` subprojects.
10. **Separate Compilation & Dual-Core Launch:**
    * `CM7` and `CM4` binaries are compiled independently as separate targets in STM32CubeIDE, but the debug/run configuration must load **both** `.elf` binaries onto the MCU together so `CM7` can release `HSEM_ID_0` to wake `CM4`.
11. **Versioned Snapshot Backups (`STM32/Work` Workflow):**
    * Maintain the active workspace on a dedicated drive (e.g., a 64 GB USB drive under `STM32/Projekt25`) and save numbered snapshots (`Projekt25001`, `Projekt25002`, ...) into `STM32/Work/` alongside a changelog file (`opis.txt`). In complex dual-core development, roughly 3 out of every 10 architectural experiments require rolling back to a known-good snapshot.

---

### 🚧 Development Roadmap & Current Status
- [x] Dual-core hardware boot synchronization (`Cortex-M7` @ 400 MHz + `Cortex-M4` @ 200 MHz via `HSEM_ID_0`)
- [x] Non-cacheable MPU shared memory bridge in `SRAM4` (`0x38000000`)
- [x] 8-LED step-by-step boot & fault diagnostics (`BTE18-10` on `GPIOE`)
- [x] 4× `MAX4466` 16-bit ADC + 2× `INMP441` I2S/SAI audio capture & startup sine-wave self-test (`CM7`)
- [ ] **Screen 1 (`CM4`):** Live 4-microphone monitoring with individual VU-meters
- [ ] **Screen 2 (`CM7` + `CM4`):** Simultaneous 4-mic WAV recording to USB Flash with RTC timestamps (`AUDhhmm.WAV`)
- [ ] **Screen 3 (`CM7` + `CM4`):** Single-shot USB WAV playback with `END` status indicator
- [ ] **Screen 4 (`CM7` + `CM4`):** Real-time 7-band Goertzel spectrum analyzer per microphone


**Projekt25** is an embedded real-time dual-core audio workstation, USB WAV recorder, and graphical Human-Machine Interface (HMI) built on the **STM32 NUCLEO-H755ZI-Q (MB1363D)** development board. The system follows an Asymmetric Multi-Processing (**AMP**) architecture:
* **Cortex-M7 Core (400 MHz)** handles data acquisition, hardware PDM decimation (`__builtin_popcount`), 6-channel microphone mixing, digital filtering (`HPF` + `LPF`), and streaming WAV recording/playback on a USB flash drive.
* **Cortex-M4 Core (200 MHz)** drives the color **ST7789 (GMT024-08, 320×240)** TFT display, hardware **RTC**, PID controller mimic diagram, scrolling status ticker, and control keypad.

---
## 📸 Hardware Setup & UI Screenshots

### Hardware Prototype

| assembled board,  STM32H755ZI-Q NUCLEO, display GMT024-08, external buttons, with audio decoder chips  | 
| :---: |
| ![Hardware Setup](docs/board.jpg) | 
| :---: |
| ![Hardware Setup](docs/mikrofon.jpg) | 

| Display 1: LIVE MIC PASSTHRU (Button 1) | Display 2: STREAM RECORD (Button 2) |  
| :---: | :---: |
| ![Screen 1](docs/screen1.jpg) |![ Screen 2](docs/screen2.jpg) | 

| Display 3: WAVE PLAYER (Button 3) | Display 4: 7-BAND ANALYSER (Button 4) |  
| :---: | :---: |
| ![Screen 1](docs/screen3.jpg) |![ Screen 2](docs/screen4.jpg) | 

---
## ⚙️ Detailed STM32CubeMX Configuration (`Projekt25.ioc`)

The project is configured in **STM32CubeMX v6.17.0** (`STM32Cube FW_H7 V1.13.0`) for the dual-core **STM32H755ZIT6** microcontroller (`LQFP144` package) with strict peripheral partitioning between the **Cortex-M7** and **Cortex-M4** execution contexts.

---

### 1. Dual-Core Peripheral Context Partitioning (Pinout & Configuration)

* **`Cortex-M7` Context (Core 1 — Real-Time Audio DSP, DMA & USB):**
  * `ADC1`, `ADC2`, `TIM1`, `TIM2`, `SAI2`, `SAI3`, `I2S2`, `DMA1`, `DMA2`, `USB_OTG_FS`, `USB_HOST_M7` (MSC), `FATFS_M7`, `FREERTOS_M7` (CMSIS-RTOS v2), `SYS` (Timebase: `SysTick`).
* **`Cortex-M4` Context (Core 2 — ST7789 Display, Keypad & RTC):**
  * `RTC`, `FREERTOS_M4` (CMSIS-RTOS v2), `SYS_M4` (Timebase: `SysTick`), and user `GPIO` lines (`PA5`, `PD7`, `PD10`, `PD13..PD15`, `PE0..PE8`, `PG10..PG13`).
* **Shared System Peripherals:**
  * `PWR`: `Direct SMPS Supply` (`PWR_DIRECT_SMPS_SUPPLY`), `Voltage Scaling = Scale 1`.
  * `RCC`: `LSE` (`Crystal/Ceramic Resonator`), `HSI` (`64 MHz`), `HSI48` (`48 MHz` for USB), `LSI` (`32 kHz` for RTC).
  * `DEBUG`: `Serial Wire` (`PA13` SWDIO, `PA14` SWCLK).

---

### 2. Clock Tree Configuration (Clock Configuration)

1. **Main System Generator `PLL1` (Core & Bus Clocks):**
   * Source: `HSI` (`64 MHz`), input divider `DIVM1 = 4` (`VCO1` input = `16 MHz`), multiplier `DIVN1 = 50` (`VCO1` output = `800 MHz`).
   * **Cortex-M7 (`SYSCLK` / `D1CPRE`):** `DIVP1 = 2` → **`400 MHz`**.
   * **Cortex-M4 (`HCLK` / `CPU2`):** AHB prescaler `HPRE = /2` → **`200 MHz`**.
   * **Peripheral Buses (`APB1`, `APB2`, `APB3`, `APB4`):** prescalers `/2` → **`100 MHz`** (timers `TIM1` and `TIM2` run at **`200 MHz`**).
2. **ADC Clock Generator `PLL2`:**
   * `DIVM2 = 4`, `DIVN2 = 10` (`VCO2 = 160 MHz`), `DIVP2 = 2` → **`80 MHz`** feeding `ADC1` and `ADC2` (with internal async prescaler `ADC_CLOCK_ASYNC_DIV2` = `40 MHz`).
3. **Audio Clock Generator `PLL3` (SAI2 / SAI3):**
   * `DIVM3 = 32` (`2 MHz`), `DIVN3 = 129` (`VCO3 = 258 MHz`), `DIVP3 = 2` → **`129 MHz`** (`RCC_SAI23CLKSOURCE_PLL3`).
4. **USB & RTC Clocks:**
   * **USB OTG FS:** `HSI48` → **`48 MHz`** (`RCC_USBCLKSOURCE_HSI48`).
   * **RTC:** `LSI` → **`32 kHz`** (`RCC_RTCCLKSOURCE_LSI`).

---

### 3. Analog Subsystem & Timers (`Cortex-M7`)

1. **Timers → `TIM2` (Audio Sample Rate Trigger):**
   * `Clock Source`: `Internal Clock` (`200 MHz`).
   * `Master/Slave Mode`: `Enabled` (`TIM_MASTERSLAVEMODE_ENABLE`).
   * `Trigger Output (TRGO)`: Hardware trigger pulse driving `ADC1` and `ADC2`.
2. **Analog → `ADC1` (Analog Microphones MAX4466 #1 & #2):**
   * Channels: `IN15` (`PA3`) and `IN18` (`PA4`), `Single-Ended` mode.
   * `Resolution`: **`16-bit`** (`ADC_RESOLUTION_16B`).
   * `External Trigger Conversion Source`: **`Timer 2 Trigger Out event`** (`ADC_EXTERNALTRIG_T2_TRGO`), rising edge (`RISING`).
   * `Sampling Time`: `1.5 Cycles` (`ADC_SAMPLETIME_1CYCLE_5`).
   * **DMA (`DMA2_Stream0`):** `Peripheral To Memory`, **`Circular`** mode, `Half Word` (16-bit) alignment, `Low` priority.
3. **Analog → `ADC2` (Analog Microphones MAX4466 #3 & #4):**
   * Channels: `IN3` (`PA6`) and `IN5` (`PB1`), `Single-Ended` mode.
   * `Resolution`: **`16-bit`**, triggered by **`TIM2_TRGO`**.
   * **DMA (`DMA2_Stream1`):** `Peripheral To Memory`, **`Circular`** mode, `Half Word`, `Low` priority.

---

### 4. Digital Audio Interfaces SAI (`Cortex-M7`)

1. **Multimedia → `SAI3` (2× Digital MEMS Microphones INMP441):**
   * `SAI3_A`: `Master Receive` (`SAI_MODEMASTER_RX`), `Master Clock Output = Disable`.
   * Pins: `PD0` (`SAI3_SCK_A`), `PD1` (`SAI3_SD_A`), `PD4` (`SAI3_FS_A`).
   * **DMA (`DMA1_Stream0`):** `Peripheral To Memory`, **`Circular`** mode, `Half Word`, NVIC interrupt priority = `6`.
2. **Multimedia → `SAI2` (Audio DAC / Amplifier Output):**
   * `SAI2_B`: `Master Transmit` (`SAI_MODEMASTER_TX`), `Master Clock Output = Disable`.
   * Pins: `PC0` (`SAI2_FS_B`), `PA2` (`SAI2_SCK_B`), `PF11` (`SAI2_SD_B`).
   * **DMA (`DMA1_Stream1`):** `Memory To Peripheral`, **`Circular`** mode, `Half Word`, NVIC interrupt priority = `5`.

---

### 5. USB OTG FS, USB Host & FatFS (`Cortex-M7`)

1. **Connectivity → `USB_OTG_FS`:**
   * `Mode`: **`Host_Only`** (`PA11` DM, `PA12` DP), `Activate VBUS` (`PA9`).
   * `Internal FS Phy`: `Enabled`, `DMA = Enable`, NVIC interrupt `OTG_FS_IRQn` priority = `5`.
2. **Middleware → `USB_HOST_M7`:**
   * `Class For FS IP`: **`Mass Storage Host Class (MSC)`**.
   * `USBH_MAX_NUM_ENDPOINTS`: `4`, `SW_VBUS_DRIVE_MSC_FS = true`.
3. **Middleware → `FATFS_M7`:**
   * `Mode`: **`USB Disk`**.
   * `CODE_PAGE`: `437 (U.S.)`, `USE_LFN`: `Enable with dynamic working buffer on the HEAP` (`_USE_LFN = 3`), `MAX_SS` (Maximum Sector Size): **`4096`**.

---

### 6. FreeRTOS, RTC & GPIO Pinout (`Cortex-M7` & `Cortex-M4`)

1. **Middleware → `FREERTOS_M7` & `FREERTOS_M4`:**
   * Interface: **`CMSIS_V2`**, memory management scheme `heap_4` (`HEAP_NUMBER = 1` on `FREERTOS_M4`).
   * Default tasks (`defaultTask`, `myTask02`) are extended with custom application threads (`MicTask`, `FileTask`, `AudioPlayTask` on CM7; `DisplayTask`, `KeyboardTask` on CM4).
2. **Timers → `RTC` (`Cortex-M4`):**
   * `Activate Clock Source` = `Checked`, `Activate Calendar` = `Checked` (`24-hour format`, `AsynchPrediv = 127`, `SynchPrediv = 255`).
3. **System Core → `GPIO` (Unassigned `PinAttribute = Free` pins initialized in CM4 user code):**
   * **ST7789 Display (GMT024-08):** `PA5` (`LCD_SCK`), `PD7` (`LCD_MOSI`), `PD13` (`LCD_CS`), `PD14` (`LCD_DC`), `PD15` (`LCD_RST`) — `GPIO_Output`, `Very High` speed.
   * **BTE18-10 Diagnostic LED Bar:** `PE0`, `PE2`, `PE3`, `PE4`, `PE5`, `PE6`, `PE7`, `PE8` — `GPIO_Output`.
   * **Menu Control Buttons:** `PG10` (`key1`), `PG11` (`key2`), `PG12` (`key3`), `PG13` (`key4`) — `GPIO_Input` with internal `Pull-Up`.

---

## 🏗 Dual-Core System Architecture Diagram (Mermaid)

```mermaid
flowchart LR
    subgraph CM7 ["Cortex-M7 Core (400 MHz) — Real-Time Audio DSP & USB"]
        direction TB
        M_ADC["ADC1 (PA3,PA4) + ADC2 (PA6,PB1)<br/>4x MAX4466 (16-bit DMA2_Stream0/1)"]
        M_SAI["SAI3_Block_A (PD0,PD1,PD4)<br/>2x INMP441 (__builtin_popcount)"]
        T_MIC["MicTask (osPriorityRealtime)<br/>6-Ch Mixer + HPF/LPF + Intro Tone"]
        T_REC["FileTask (osPriorityNormal)<br/>FatFS WAV Recorder (44.1 kHz Stereo)"]
        T_PLY["AudioPlayTask (osPriorityNormal)<br/>USB WAV Player"]
        T_USB["defaultTask (osPriorityHigh)<br/>USBH_Process (USB OTG FS)"]
        DAC["SAI2_Block_B (PC0,PA2,PF11)<br/>DAC Out + Startup Melody (melody.c)"]
        FLASH[("USB Flash Drive<br/>FAT32 (0:/)")]

        M_ADC --> T_MIC
        M_SAI --> T_MIC
        T_MIC --> DAC
        T_MIC -->|"UsbBufferForFile"| T_REC
        T_REC <--> T_USB
        T_PLY <--> T_USB
        T_PLY --> DAC
        T_USB <--> FLASH
    end

    subgraph IPC ["Inter-Processor Bridge (D3 Domain)"]
        HSEM{{"HSEM_ID_0<br/>Hardware Boot Sync"}}
        SRAM4[("SRAM4 @ 0x38000000<br/>Non-Cacheable MPU<br/>VU Levels | Commands | Filename")]
    end

    subgraph CM4 ["Cortex-M4 Core (200 MHz) — HMI, Display & Keypad"]
        direction TB
        T_HMI["DisplayTask (osPriorityNormal)<br/>PID Mimic + 4-Ch VU + Ticker"]
        T_KEY["KeyboardTask (osPriorityBelowNormal)<br/>Menu Buttons (PG10..PG13, PC13)"]
        RTC["Hardware RTC (LSI)<br/>24h Clock & File Timestamp"]
        LCD["ST7789 TFT (GMT024-08, 320x240)<br/>PA5(SCK), PD7(MOSI), PD13..15"]

        T_KEY --> T_HMI
        RTC --> T_HMI
        T_HMI --> LCD
    end

    LED["BTE18-10 Diagnostic LED Bar<br/>PE0 (Fault Step 7), PE2..PE8 (Boot & Task Steps)"]

    CM7 <--> HSEM <--> CM4
    T_MIC -->|"vu_adc / vu_mems"| SRAM4
    SRAM4 -->|"Zero-Copy Read"| T_HMI
    T_HMI -->|"cmd_record / cmd_play"| SRAM4
    SRAM4 -->|"Trigger"| T_REC
    SRAM4 -->|"Trigger"| T_PLY
    CM7 -.-> LED
    CM4 -.-> LED
```

---

## 🔌 Hardware Pinout & Connections (NUCLEO-H755ZI-Q / MB1363)

### 1. Cortex-M7 Core Peripherals (Audio & USB)

| Module / Device | STM32 Peripheral | MCU Pins | DMA Channel | Function |
| :--- | :--- | :--- | :--- | :--- |
| **MAX4466 #1, #2** (Analog) | `ADC1` (`16-bit`, `TIM2_TRGO`) | `PA3` (`INP15`), `PA4` (`INP18`) | `DMA2_Stream0` | Analog Microphones 1 & 2 |
| **MAX4466 #3, #4** (Analog) | `ADC2` (`16-bit`, `TIM2_TRGO`) | `PA6` (`INP3`), `PB1` (`INP5`) | `DMA2_Stream1` | Analog Microphones 3 & 4 |
| **INMP441 #1, #2** (MEMS) | `SAI3_Block_A` (`Master RX`) | `PD0` (`SCK`), `PD1` (`SD`), `PD4` (`FS`) | `DMA1_Stream0` | 2× Digital MEMS Microphones |
| **Audio DAC / Amplifier** | `SAI2_Block_B` (`Master TX`) | `PC0` (`FS`), `PA2` (`SCK`), `PF11` (`SD`) | `DMA1_Stream1` | Mixer Output, Player & Startup Scale |
| **USB Flash Drive** | `USB_OTG_FS` (`Host Only`) | `PA11` (`DM`), `PA12` (`DP`) | Built-in | WAV Recording & Playback (`0:/`) |

---

### 2. Cortex-M4 Core Peripherals (ST7789 Display & Pushbuttons)

| Device | Pin / Function | STM32H755 Pin | GPIO Mode (CM4 Core) |
| :--- | :--- | :--- | :--- |
| **ST7789 (GMT024-08)** | `SCK` (SCL) | `PA5` | `Output PP`, `Pull-Up`, `Very High Speed` |
| **ST7789 (GMT024-08)** | `MOSI` (SDA) | `PD7` | `Output PP`, `Pull-Up`, `Very High Speed` |
| **ST7789 (GMT024-08)** | `CS` (Chip Select) | `PD13` | `Output PP`, `Pull-Up`, `Very High Speed` |
| **ST7789 (GMT024-08)** | `DC` (Data / Command) | `PD14` | `Output PP`, `Pull-Up`, `Very High Speed` |
| **ST7789 (GMT024-08)** | `RST` (Hardware Reset) | `PD15` | `Output PP`, `Pull-Up`, `Very High Speed` |
| **Menu Buttons (Key1–4)** | Navigation, Record, Stop, Play | `PG10, PG11, PG12, PG13` | `Input Pull-Up` |
| **USER Button (B1)** | Onboard Blue Nucleo Pushbutton | `PC13` | `Input No-Pull` |

---

### 3. BTE18-10 Diagnostic LED Bar (`GPIOE`)

| Pin | Diagnostic Stage | System Event |
| :--- | :--- | :--- |
| **`PE0`** | **Step 7 (FAULT / CRASH)** | Fault indicator: triggers on CM4 `STOP`-mode wakeup timeout or inside `HardFault`, `MemManage`, `BusFault`, `UsageFault` handlers |
| **`PE2`** | **Step 0** | Cortex-M7 wakeup and low-level diagnostic GPIO setup prior to `HAL_Init()` |
| **`PE3`** | **Step 1** | Successful `HAL_Init()` completion on Cortex-M7 |
| **`PE4`** | **Step 2** | System PLL lock (`400/200 MHz`) and `HSEM_ID_0` release to wake Cortex-M4 |
| **`PE5`** | **Step 3** | Confirmation of Cortex-M4 exit from `STOP` mode |
| **`PE6`** | **Step 4** | Completion of all CM7 audio peripheral initialization (`ADC1/2`, `SAI2/3`, `DMA`) and startup melody self-test |
| **`PE7..PE8`** | **Steps 5–6** | Cortex-M4 FreeRTOS task activity (`ST7789_Init` and `DisplayTask` rendering loop) |

---

## ⚙️ Key Architectural & Algorithmic Features

1. **Dual-Core Hardware Synchronization Barrier (`HSEM_ID_0`):**
   * At boot, **Cortex-M4** enters `PWR_D2_DOMAIN` Stop Mode (`HAL_PWREx_EnterSTOPMode`). **Cortex-M7** configures the system clock tree and wakes CM4 via `HAL_HSEM_FastTake` / `HAL_HSEM_Release`, guaranteeing bus stability before graphics initialization.
2. **Non-Cacheable Shared Memory Bridge in `SRAM4` (`0x38000000`):**
   * Configured via MPU as `MPU_ACCESS_NOT_CACHEABLE` + `MPU_ACCESS_SHAREABLE`, enabling CM7 to write 4-channel peak levels (`vu_adc_1`, `vu_adc_2`, `vu_mems_l`, `vu_mems_r`) and CM4 to read them instantaneously while issuing control flags (`cmd_record_start`, `cmd_playback_start`) without cache coherency hazards.
3. **Single-Cycle PDM Decimation (`task_mic_analog.c`):**
   * Bitstreams from digital **INMP441** MEMS microphones are decimated using the ARM Cortex-M7 hardware instruction `__builtin_popcount()` in a single CPU cycle, mixed with 4 analog **MAX4466** channels, and filtered via an `HPF + LPF` cascade.
4. **Hardware Audio Output Self-Test (`melody.c`):**
   * Prior to starting the FreeRTOS scheduler, CM7 plays a 7-note C-major scale (`C4..B4`, `16 kHz` sine wave) through `SAI2_Block_B` + `DMA1_Stream1`.

---

| diagram | 
| :---: |
| ![Hardware Setup](docs/diagram.svg) | 

## 👨‍💻 Author & Development Platform

* **Author:** AVKrobotics
* **Location:** Kyiv, Ukraine
* **Target Hardware Platform:** STMicroelectronics **NUCLEO-H755ZI-Q (MB1363)** (`STM32H755ZIT6`, Dual-Core Cortex-M7 @ 400 MHz + Cortex-M4 @ 200 MHz) + **ST7789 (GMT024-08)** 320×240 TFT + 4× `MAX4466` + 2× `INMP441` + `BTE18-10`
* **IDE & Toolchain:** STM32CubeIDE / STM32CubeMX (`arm-none-eabi-gcc`, FreeRTOS CMSIS-RTOS v2, FatFS)
* **Release Date:** December 16, 2026
