# DIY Manufacturing Package — WeAct STM32H743 CNC Breakout v3.4 (LinuxCNC + Remora + W5500)

This package contains the complete set of manufacturing files (Gerber/Excellon, **1:1** scale PDF/SVG artwork, BOM, component placement, and validation reports) ready for **DIY 2-layer etching** (toner transfer, UV exposure, or CNC isolation milling) or **factory PCB fabrication** (JLCPCB / PCBWay).

---

## 1. Verified Technical Specifications (Finalized v3.4 PCB)

| Parameter | Measured / Applied Value |
| :--- | :--- |
| **Overall Dimensions** | **200.0 × 148.0 mm** (rounded corners R = 3 mm, 4× M4 mounting holes Ø 4.3 mm) |
| **Copper Layers** | 2-layer (**`F.Cu`** + **`B.Cu`**) with **`GND`** copper pours on both sides |
| **Minimum Track Width** | **0.60 mm** (signals: `602` segments at `0.60 mm`, including `557` narrowed from `0.80 mm`) · **0.80 mm** (`+5V`: `9` segments) · **1.00 mm** (power rails & `GND` bridges: `126` segments at `1.00 mm`) |
| **Total Track Segments** | **737 segments** (`349` on `F.Cu`, `388` on `B.Cu`) |
| **Minimum Clearance** | **0.35 mm** (signal ↔ signal) · **1.00 mm** (`GND` ↔ any other net) · **0.80 mm** edge clearance |
| **Through-Hole Vias** | **76 vias** total (`58` vias `Ø 1.60 / 0.80 mm` + `18` `GND` vias `Ø 1.80 / 0.80 mm`, annular ring `≥ 0.40 mm`) |
| **Footprints / Components** | **103 footprints** (`99` THT components + `4` M4 mounting holes `H1..H4`) |
| **KiCad DRC Check** | **0 DRC errors**, **0 unconnected items**, **0 silkscreen warnings** (`fab_diy_v3.4/drc_v3.4.json`) |
| **KiCad ERC Check** | **0 errors**, **0 warnings** (`fab_diy_v3.4/erc_v3.4.json`) |

---

## 2. Contents of `fab_diy_v3.4/`

- **`cnc_breakout_h743_v3.4_gerbers.zip`** & **`gerbers/`**: RS-274X Gerber files (`F.Cu`, `B.Cu`, `F.Mask`, `B.Mask`, `F.Silkscreen`, `B.Silkscreen`, `Edge.Cuts`) + Excellon drill file (`.drl`) + PDF drill map.
- **`diy_1to1/`** (print at exact **100% / Actual Size** on **A4 landscape** `297 × 210 mm`, *do not fit to page* — all 6 PDFs are centered exactly on the sheet with `~48.5 mm` left/right and `~31.0 mm` top/bottom margins for the `200 × 148 mm` board):
  - `F_Cu_1to1_normal.pdf` / `F_Cu_1to1_miroir.pdf`: Top copper artwork (`F.Cu`, normal & mirrored)
  - `B_Cu_1to1_normal.pdf` / `B_Cu_1to1_miroir.pdf`: Bottom copper artwork (`B.Cu`, normal & mirrored)
  - `Implantation_Top_1to1.pdf`: Top silkscreen and component placement drawing
  - `Plan_Percage_1to1.pdf`: Drill map and hole diameter legend
  - `F_Cu.svg` / `B_Cu.svg`: Vector exports (CNC / FlatCAM / laser etching)
- **`bom_v3.4.csv`**: Complete Bill of Materials (`99` components, including the `4` individual `10 kΩ` pull-up resistors `R11`, `R49`, `R50`, `R51` for the 4 separate `ENABLE` lines).
- **`positions_v3.4.csv`**: X/Y/rotation placement coordinates for every component.
- **`drc_v3.4.json`** & **`erc_v3.4.json`**: Electrical and physical validation reports.

---

## 3. Drill Bit Table (Excellon `.drl`)

| KiCad Drill | Practical DIY Grouping | Primary Usage |
| :---: | :---: | :--- |
| `0.70 mm` | **0.80 mm** | Test points `TP1..TP7` |
| `0.78 – 0.82 mm` | **0.80 mm** (or **0.95 – 1.00 mm***) | **76 vias**, resistors (including `R11`, `R49`, `R50`, `R51`), capacitors, `U2/U3/U4` (`0.80 mm`); `U1`, `J8`, `J17` (`0.82 mm` in Excellon*) |
| `1.01 – 1.10 mm` | **1.00 – 1.10 mm** | Fuse `F1`, diode `D4` (`1N5819`), LEDs `D1/D2` |
| `1.20 – 1.30 mm` | **1.20 – 1.30 mm** | TVS diodes `D3`/`D5` (`P6KE15A`), `5.08 mm` Phoenix screw terminals (`J1..J7`, `J9..J11`, `J16`, `J18`) |
| `4.30 mm` | **4.30 – 4.50 mm** | 4× `M4` mounting holes (`H1..H4`) |

> \* **DIY Drilling Note (`U1`, `J8`, `J17`)**: KiCad pads for `U1`, `J8`, and `J17` are generated at `0.82 mm` (suited for **round machined-pin headers**). If you solder standard female headers with **`0.64 × 0.64 mm` square pins** (`0.90 mm` diagonal), drill at **0.95 – 1.00 mm** instead.

---

## 4. Quick DIY Etching & Assembly Guide

1. **1:1 Printing**: Print at exact **100% scale** (verify with a ruler that the `Edge.Cuts` outline measures exactly **200.0 × 148.0 mm**).
   - *Toner transfer onto copper*: use **`F_Cu_1to1_miroir.pdf`** on the `Top` side and **`B_Cu_1to1_normal.pdf`** on the `Bottom` side (or adjust to match your UV film method so the inked side faces the copper).
2. **Two-Sided Alignment**: Drill the 4 corner mounting holes `H1..H4` (or 2 diagonal alignment pads) first as registration pins before etching or transferring the second side.
3. **Riveting / Soldering the 76 Vias**: Insert `Ø 0.8 mm` copper rivets or `Ø 0.5–0.6 mm` tinned copper wire (resistor lead offcuts) and **solder cleanly on both sides (`F.Cu` and `B.Cu`)**.
4. **Through-Hole Component Soldering**:
   - On DIY boards without plated through-holes, **solder both sides** of header pins (`U1`, `J8`, `J17`) and terminal blocks wherever tracks land on `F.Cu` (or use machined sockets / headers raised by 1–2 mm for top-side solder access).
   - Observe polarity on electrolytic capacitors `C6` (`1 µF`), `C15`, `C16` (`100 µF`), `C17` (`10 µF`), LEDs `D1`/`D2`, and diodes `D3`/`D4`/`D5`.
5. **Multimeter Check BEFORE Plugging In WeAct H743 (`U1`) and W5500 (`J8`)**:
   - Check for zero short circuits between `+5V`/`GND`, `+3V3`/`GND`, `+12V`/`GND`, and `+5V`/`+3V3`.
   - Apply power (`J1` `+5V`, `J2` `+3V3`, and `+12V` only; TVS diode `D3` `P6KE15A` clamps above ~15 V on `J2` — **do NOT supply 24 VDC to `J2.3`**, use **12 VDC** strictly).
   - Verify voltages at `TP1` (`+5V`), `TP2` (`+3.3V`), and `TP3` (`+12V`) relative to `TP4` (`GND`), as well as `D1` (green 3.3 V LED) and `D2` (red 5 V LED).

---

## 5. Technical & Hardware Safety Notes (Wiring Recommendations)

The schematics and BOM (`99` components) feature 4 independent `ENABLE` signals (`X=PE1`, `Y1=PB7`, `Z=PA15`, `Y2=PC7`) routed through `U3` (`A0..A3`) with individual `10 kΩ` pull-ups (`R11`, `R49`, `R50`, `R51`) to `+3V3`. For optimal commissioning:
- **Opto-Isolated Inputs (`J9`/`J10`)**: Remove the 8 red jumpers on the external `8× PC817C` module and tie its 8 output `GND` terminals to `J16.3`/`J16.4` (`GND`).
- **Emergency Stop `E-Stop` (`J18`)**: `J18` is wired directly in parallel with `PE9` (`E_STOP_MCU`) downstream of the `R19`/`C12` filter on `J10.2`. Use a short shielded cable for a direct NC switch on `J18`, or wire the NC E-Stop through the opto-isolated `J10.2` channel (more robust in electrically noisy environments).
- **External `+3V3` Rail (`J2.1`)**: `U1.1` and `U1.42` (WeAct onboard `3V3`) are intentionally left NC; ensure `+5V` (`J1`) and `+3V3` (`J2.1`) are powered simultaneously.
- **Auxiliary Outputs `J7` (`PC4`, `PB0`, `PE7`) and Spindle PWM (`PA8`)**: During the first few milliseconds of STM32 reset before GPIO initialization, pins are high-impedance. Power motor drivers and the spindle VFD through a safety interlock relay or verify idle states before enabling the spindle.

---

## 6. Firmware & LinuxCNC Consistency (`firmware/Remora-STM32H7xx-PIO/`)

- **PlatformIO Environment**: `WeAct_H743_ETH` (`pio run -e WeAct_H743_ETH` — verified clean build).
- **W5500 SPI2 Bus**: `PC3` (MOSI), `PC2` (MISO), `PB10` (SCK), `PB5` (CS), `PD8` (RST), `PD0` (INT), clocked at **18.75 MHz** (`SPI_BAUDRATEPRESCALER_8`) in `Src/remora-hal/STM32H7_EthComms.cpp`.
- **LinuxCNC** (`LinuxCNC/Remora-ETH/`):
  - `cnc_breakout_h743.ini` configured with **`KINEMATICS = trivkins coordinates=XYZY kinstype=BOTH`** (matching `Joint 0=X PA0/PA4`, `Joint 1=Y1 PA1/PA5`, `Joint 2=Z PA2/PA6`, `Joint 3=Y2 PA3/PA7`), `SERVO_PERIOD = 2000000` (500 Hz).
  - `config.txt` verified (`17` modules, `IP = 10.10.10.10`, UDP port `27181`, TFTP port `69`).
