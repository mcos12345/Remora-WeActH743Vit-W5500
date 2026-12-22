# Remora-WeActH743Vit-W5500 — MEEM LinuxCNC Controller H743 V1.1

[![Firmware CI (PlatformIO)](https://github.com/mcos12345/Remora-WeActH743Vit-W5500/actions/workflows/firmware-ci.yml/badge.svg)](https://github.com/mcos12345/Remora-WeActH743Vit-W5500/actions/workflows/firmware-ci.yml)

Complete project (KiCad 10 hardware design, DIY/factory manufacturing package, PlatformIO Remora STM32H743 + W5500 Ethernet firmware, GitHub Actions CI, and LinuxCNC/HAL configuration) for the **MEEM LinuxCNC Controller WeAct Studio MiniSTM32H743VIT6 V1.1** board.

---

## Repository Structure

- **`hardware_Kicad/`**: Complete KiCad 10 project (`cnc_breakout_h743_V1.1.kicad_pro`, 8 hierarchical schematic sheets, 2-layer `200 × 148 mm` PCB, `WeActStudio` symbols and footprints including `Logo_MEEM`, netlist `netlist_V1.1.net`, previews, and reports).
- **`fab_diy_V1.1/`**: DIY (3-step UV negative dry-film / laser toner transfer + UV green solder mask + UV white silkscreen, 4 unified drill sizes `0.8 / 1.0 / 1.2 / 4.0 mm`) and factory manufacturing package — RS-274X Gerbers, Excellon drill files, BOM (`bom_V1.1.csv` & `bom_V1.1.xls`), pick-and-place (`positions_V1.1.csv`), 1:1 A4-landscape-centered PDF/SVG artwork (`diy_1to1/`), and ERC/DRC reports (`0` errors). See also `README_FABRICATION_DIY.md`.
- **`firmware/Remora-STM32H7xx-PIO/`**: Remora STM32H743 + W5500 firmware (PlatformIO / STM32Cube HAL, non-blocking USB CDC logs, hardware `IWDG1` watchdog) and LinuxCNC files under `LinuxCNC/Remora-ETH/`.
- **`.github/workflows/firmware-ci.yml`**: GitHub Actions CI compiling both `WeAct_H743_ETH` and `WeAct_H743_ETH_TestBench` targets on every push.

---

## Verified Hardware Specifications & V1.1 Updates

- **2-layer DIY PCB (`200.0 × 148.0 mm`)**: `GND` pours on `F.Cu` and `B.Cu`, 4× M4 mounting holes (`H1..H4`, `Ø 4.0 mm`), `212 × 160 mm` alignment fiducials + `100 mm` calibration ruler, `78` untented through-hole vias for DIY soldering, **`0.15 mm`** UV solder mask clearance, **4 unified drill bits** (`443` holes: `281 × 0.80 mm`, `110 × 1.00 mm`, `48 × 1.20 mm`, `4 × 4.00 mm`).
- **KiCad 10 Validation**: **`0` ERC errors**, **`0` DRC errors**, **`0` unconnected items** (`--schematic-parity`).
- **Hardware Changes in V1.1 (vs V1.00)**:
  - **`D4` (`1N5822RL`, 40 V / 3 A Schottky)**: footprint upgraded to **`DO-201AD` (`P15.24 mm`, `1.20 mm` drill, `2.60 mm` pads)**.
  - **`D3` & `D5` (`P6KE15CA`, bidirectional TVS)**: lead pitch widened to **`12.70 mm` (`DO-15`, `1.20 mm` drill)**.
  - **STM32 Reset Safety (`+4× 10 kΩ` pull-downs to `GND`)**: **`R52`** (`SPINDLE_EN` / `PC4`), **`R53`** (`SPINDLE_DIR` / `PB0`), **`R54`** (`COOLANT_FLOOD` / `PE7`) upstream of `U3`, and **`R55`** (`SPINDLE_PWM` / `PA8` before `R20`).
  - **Fuse `F1` (Option 1 — chassis mount)**: removed from PCB (direct `1.00 mm` copper trace to `D4`); wire a `5×20` panel-mount fuse holder (`0.5 A` or `0.63 A`) inline on the `+12 V` wire before `J2.3`.
- **4 Independent Axes** (`trivkins coordinates=XYZY`: Joint 0 = `X`, Joint 1 = `Y1`, Joint 2 = `Z`, Joint 3 = `Y2`) via `SN74HCT245N` 3.3 V → 5 V buffers (`U2`/`U3`), with **4 separate `ENABLE` signals** and `10 kΩ` pull-ups to `+3V3`:
  - `X`: `STEP=PA0`, `DIR=PA4`, `ENA=PE1` (`R11` → `U3.2`)
  - `Y1`: `STEP=PA1`, `DIR=PA5`, `ENA=PB7` (`R49` → `U3.3`)
  - `Z`: `STEP=PA2`, `DIR=PA6`, `ENA=PA15` (`R50` + `TP5` → `U3.4`)
  - `Y2`: `STEP=PA3`, `DIR=PA7`, `ENA=PC7` (`R51` → `U3.5`)

## V1.1 Firmware & LinuxCNC Safety / Stability Improvements

- **Fail-safe `Error_Handler()`**: stops `TIM2/TIM3`, forces all 4 `ENABLE` pins `HIGH` and `STEP`/spindle/coolant pins `LOW` (`Remora_ForceSafeOutputs()`), then issues `NVIC_SystemReset()`.
- **Hardware `IWDG1` Watchdog (~3.0 s)** + reset cause reporting (`RCC->RSR`) on the USB CDC boot log.
- **Bounded Timeouts**: SPI2/DMA and `send_lwip()` polling timeouts (`2–10 ms`), plus `5×` W5500 reset retries at boot.
- **Safe TFTP Handling**: Flash erase/write requests are rejected while the CNC is in `ST_RUNNING` state, with strict frame length checks and leak-free cleanup on bind errors.
- **Realtime Concurrency & Performance**: `CommsHandler` flags marked `volatile`, atomic `ptrRxData`/`ptrTxData` snapshot/copy under a short critical section with strict length validation, redundant software CRC32 removed from `netif_output()`, and direction reversals in `stepgen.cpp` defer stepping by 1 `BaseThread` tick (`25 µs` > `5 µs` DM556 min) with zero cumulative busy-wait in the `TIM3` ISR.
- **LinuxCNC Driver `remora-eth-3.0.c`**: configurable UDP receive timeout reduced from `200 ms` to **`1.5 ms` (`recv_timeout_us=1500`)**, strict `send() == txSize` and `recv() == rxSize` checks, `double` position feedback (live-verified: unplugging RJ45 while `ON` immediately trips `ESTOP` without freezing LinuxCNC).

---

## PlatformIO Environments (SPI2 W5500)

| Environment | Target | W5500 SPI2 Pinout |
| :--- | :--- | :--- |
| **`WeAct_H743_ETH`** | Breakout PCB V1.1 (socket `J8`, `18.75 MHz`) | `SCK=PB10`, `MISO=PC2`, `MOSI=PC3`, `CS=PB5`, `RST=PD8`, `INT=PD0` |
| **`WeAct_H743_ETH_TestBench`** | Bench wiring (`9.375 MHz`) | `SCK=PB13`, `MISO=PB14`, `MOSI=PB15`, `CS=PB12`, `RST=PB1`, `INT=PB0` |

---

## Network & LinuxCNC Quick Start

- **W5500 Ethernet**: Board IP `10.10.10.10/24` (recommended PC IP: `10.10.10.2/24`), realtime UDP port **`27181`**, TFTP config upload port **`69`**.
- **Build / Flash Firmware**:
  ```bash
  cd firmware/Remora-STM32H7xx-PIO
  pio run -e WeAct_H743_ETH
  # or for the bench target:
  pio run -e WeAct_H743_ETH_TestBench -t upload
  ```
- **Upload Remora Config (standalone Python script, no external dependencies)**:
  ```bash
  cd firmware/Remora-STM32H7xx-PIO/LinuxCNC/Remora-ETH
  python3 upload_config.py config.txt 10.10.10.10
  # or for the bench without PCB:
  python3 upload_config.py config_testbench.txt 10.10.10.10
  ```
- **Compile HAL Component (GCC 14 / LinuxCNC 2.9 compatible) & Launch LinuxCNC**:
  ```bash
  cd firmware/Remora-STM32H7xx-PIO/LinuxCNC/Remora-ETH
  sudo halcompile --install remora-eth-3.0.c
  linuxcnc cnc_breakout_h743.ini
  ```

---

## Credits & Upstream Projects

This project builds on the following open-source repositories:

| Project | Link | Role in This Repository | License |
| :--- | :--- | :--- | :--- |
| **Remora-STM32H7xx-PIO** (Scott Alford / Remora CNC) | https://github.com/scottalford75/Remora-STM32H7xx-PIO | PlatformIO STM32H7xx firmware base and LinuxCNC integration (`remora-core`, UDP/TFTP protocol) | GPL-3.0 |
| **WIZnet ioLibrary_Driver** | https://github.com/Wiznet/ioLibrary_Driver | Hardware SPI driver for the **W5500** Ethernet controller (`lib/W5500_Networking/ioLibrary_Driver/`) | MIT / BSD |
| **WeActStudio MiniSTM32H7xx** | https://github.com/WeActStudio/MiniSTM32H7xx | Hardware documentation, pinout, and reference for the **WeAct MiniSTM32H743VIT6** board | Open-source (WeAct Studio) |

### Key Modifications vs Upstream
- Hardware adaptation for **WeAct Studio MiniSTM32H743VIT6** (25 MHz HSE, non-blocking USB CDC logs, W5500 SPI2 at 18.75 MHz) with dual PlatformIO targets (`WeAct_H743_ETH` and `WeAct_H743_ETH_TestBench`).
- Complete MEEM LinuxCNC Controller H743 V1.1 KiCad 10 PCB design (`hardware_Kicad/` + `fab_diy_V1.1/`) with 4 independent `ENABLE` lines (`PE1`, `PB7`, `PA15`, `PC7`) and 4 spindle/coolant reset pull-downs (`R52..R55`).
- V1.1 safety and realtime hardening (`IWDG1` watchdog, fail-safe `Error_Handler()`, bounded SPI/W5500 timeouts, `ST_RUNNING` TFTP lock, non-blocking `DIR` reversal in `stepgen.cpp`, `1.5 ms` UDP timeout in `remora-eth-3.0.c`), GitHub Actions CI, and standalone `upload_config.py`.
