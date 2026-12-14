# Remora-WeActH743Vit-W5500 — MEEM LinuxCNC Controller H743 V1.00

Complete project (KiCad hardware design, DIY & factory manufacturing package, PlatformIO Remora STM32H743 + W5500 Ethernet firmware, and LinuxCNC/HAL configuration) for the **MEEM LinuxCNC Controller WeAct Studio MiniSTM32H743VIT6 V1.00** breakout board.

---

## Repository Structure

- **`hardware_Kicad/`**: Complete KiCad 10 project (`cnc_breakout_h743_V1.00.kicad_pro`, 8 hierarchical schematic sheets, `200 × 148 mm` 2-layer PCB, `WeActStudio` custom symbols & footprints including `Logo_MEEM`, `netlist_V1.00.net`, previews, and validation reports).
- **`fab_diy_V1.00/`**: Complete 3-step DIY (Laser toner transfer + UV green solder mask + UV white silkscreen, unified to **4 drill sizes: `0.8 / 1.0 / 1.2 / 4.0 mm`**) & factory manufacturing package — RS-274X Gerbers, Excellon drill files, BOM (`bom_V1.00.csv`), component positions (`positions_V1.00.csv`), **1:1** scale PDF/SVG artwork centered on **A4 landscape** (`diy_1to1/`), and ERC/DRC reports (`0` errors). See also `README_FABRICATION_DIY.md`.
- **`firmware/Remora-STM32H7xx-PIO/`**: Remora STM32H743 + W5500 Ethernet firmware (PlatformIO / STM32Cube HAL, non-blocking USB CDC boot/debug logs) and LinuxCNC configuration in `LinuxCNC/Remora-ETH/` (see `README_CNC_BREAKOUT.md`).

---

## Verified V1.00 Hardware Specifications

- **2-Layer DIY-Friendly PCB**: `200.0 × 148.0 mm`, `GND` copper pours on both `F.Cu` and `B.Cu`, 4× M4 mounting holes (`H1..H4`, `Ø 4.0 mm`), external alignment fiducials (`212 × 160 mm`) + `100 mm` scale-check ruler on `User.Drawings`.
- **Trace Widths, Clearances & Unified Drills**: signal tracks **`0.60 mm`** (`602` segments), `+5V` **`0.80 mm`** (`9` segments), power rails & `GND` bridges **`1.00 mm`** (`127` segments), `GND` clearance `≥ 1.00 mm`, `76` through-hole vias (`Ø 1.60/0.80 mm` and `1.80/0.80 mm`, untented for DIY two-sided soldering), UV solder mask clearance **`0.15 mm`**, all `435` holes unified to **4 drill bits** (`0.80 / 1.00 / 1.20 / 4.00 mm`).
- **KiCad 10 Verification**: **0 ERC errors**, **0 DRC errors**, **0 unconnected items** (`--schematic-parity`).
- **4 Independent Axes** (`trivkins coordinates=XYZY`: Joint 0 = `X`, Joint 1 = `Y1`, Joint 2 = `Z`, Joint 3 = `Y2`) via 3.3 V → 5 V `SN74HCT245N` buffers (`U2`/`U3`), with **4 separate `ENABLE` signals** and individual `10 kΩ` pull-ups to `+3V3`:
  - `X`: `STEP=PA0`, `DIR=PA4`, `ENA=PE1` (`R11` → `U3.2`)
  - `Y1`: `STEP=PA1`, `DIR=PA5`, `ENA=PB7` (`R49` → `U3.3`)
  - `Z`: `STEP=PA2`, `DIR=PA6`, `ENA=PA15` (`R50` + `TP5` → `U3.4`)
  - `Y2`: `STEP=PA3`, `DIR=PA7`, `ENA=PC7` (`R51` → `U3.5`)

---

## PlatformIO Environments (W5500 on SPI2)

| Environment | Target | W5500 SPI2 Pinout |
| :--- | :--- | :--- |
| **`WeAct_H743_ETH`** | Breakout PCB V1.00 (`J8` socket, 18.75 MHz) | `SCK=PB10`, `MISO=PC2`, `MOSI=PC3`, `CS=PB5`, `RST=PD8`, `INT=PD0` |
| **`WeAct_H743_ETH_TestBench`** | Benchtop jumper-wire setup (9.375 MHz) | `SCK=PB13`, `MISO=PB14`, `MOSI=PB15`, `CS=PB12`, `RST=PB1`, `INT=PB0` |

---

## Network & LinuxCNC Quick Start

- **W5500 Ethernet**: Board IP `10.10.10.10/24` (recommended PC IP: `10.10.10.2/24`), real-time UDP protocol port **`27181`**, TFTP configuration upload port **`69`**.
- **Build / Flash Firmware**:
  ```bash
  cd firmware/Remora-STM32H7xx-PIO
  pio run -e WeAct_H743_ETH
  # Or for benchtop test wiring:
  pio run -e WeAct_H743_ETH_TestBench -t upload
  ```
- **Upload Remora JSON Configuration (dependency-free pure Python 3 TFTP script)**:
  ```bash
  cd firmware/Remora-STM32H7xx-PIO/LinuxCNC/Remora-ETH
  python3 upload_config.py config.txt 10.10.10.10
  # Or on benchtop without the breakout PCB:
  python3 upload_config.py config_testbench.txt 10.10.10.10
  ```
- **Compile the HAL Component (GCC 14 / LinuxCNC 2.9 compatible) and Launch LinuxCNC**:
  ```bash
  cd firmware/Remora-STM32H7xx-PIO/LinuxCNC/Remora-ETH
  sudo halcompile --install remora-eth-3.0.c
  linuxcnc cnc_breakout_h743.ini
  ```

---

## Credits & Upstream Projects

This project builds upon the following open-source projects:

| Project | Repository | Role in This Project | License |
| :--- | :--- | :--- | :--- |
| **Remora-STM32H7xx-PIO** (Scott Alford / Remora CNC) | https://github.com/scottalford75/Remora-STM32H7xx-PIO | Base STM32H7xx PlatformIO firmware and LinuxCNC integration (`remora-core`, UDP/TFTP protocol) | GPL-3.0 |
| **WIZnet ioLibrary_Driver** | https://github.com/Wiznet/ioLibrary_Driver | Hardware SPI driver for the **W5500** Ethernet controller (`lib/W5500_Networking/ioLibrary_Driver/`) | MIT / BSD |
| **WeActStudio MiniSTM32H7xx** | https://github.com/WeActStudio/MiniSTM32H7xx | Hardware documentation, pinout, and board references for the **WeAct MiniSTM32H743VIT6** | Open-source (WeAct Studio) |

### Key Modifications from Upstream
- Hardware adaptation for the **WeAct Studio MiniSTM32H743VIT6** board (25 MHz HSE → 480 MHz SYSCLK, non-blocking USB CDC log console, W5500 over SPI2 with DMA) with two PlatformIO targets (`WeAct_H743_ETH` and `WeAct_H743_ETH_TestBench`).
- Guaranteed **`5.0 µs` STEP pulse width** and **`≥ 5.0 µs` DIR setup time** via the Cortex-M7 `DWT->CYCCNT` cycle counter for reliable DM556 optocoupler triggering at 480 MHz (`Src/main.cpp`, `Src/remora-core/modules/stepgen/`).
- Full KiCad **V1.00** MEEM LinuxCNC Controller breakout board design (`hardware_Kicad/` + `fab_diy_V1.00/`) featuring 4 independent `ENABLE` lines (`PE1`, `PB7`, `PA15`, `PC7`), 3-step DIY UV manufacturing artwork, and 4 unified drill sizes (`0.8 / 1.0 / 1.2 / 4.0 mm`).
- LinuxCNC 2.9 / GCC 14 compatibility fix in `remora-eth-3.0.c`, tuned 500 Hz (`2 ms`) servo loop (`pgain = 120`, `ff1gain = 1.0`) validated live on hardware, and a pure-Python stdlib TFTP uploader (`upload_config.py`).
