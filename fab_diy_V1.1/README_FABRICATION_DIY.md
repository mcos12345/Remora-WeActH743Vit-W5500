# DIY Manufacturing Package (3-Step Process) — MEEM LinuxCNC Controller H743 V1.1

This folder contains the complete manufacturing package (**hardware revision `V1.1`**: 1:1 A4-landscape-centered PDF/SVG artwork, Gerbers/Excellon, CSV + Excel `.xls` BOM, pick-and-place positions, and KiCad 10 DRC/ERC reports) optimized for **2-layer DIY PCB fabrication** on non-sensitized FR4 using **only 4 drill bits (`0.8 / 1.0 / 1.2 / 4.0 mm`)**:
1. **Stage 1 — Copper (`F.Cu` & `B.Cu`)**:
   - **Recommended method (Negative UV Dry Film Photoresist)**: **APLI 01230 (100 µm)** inkjet transparency film + blue dry film photoresist + UV exposure + ferric chloride etching.
   - **Alternative (Toner Transfer)**: monochrome laser printer + yellow toner transfer paper.
2. **Stage 2 — Green Solder Mask (`F.Mask` & `B.Mask`)**: Negative liquid UV solder mask (**Mechanic GY-UVH900**) + **APLI 01230 (100 µm)** film (smooth non-printed side against resin, inked side UP facing UV).
3. **Stage 3 — White Silkscreen (`F.Silkscreen`)**: Negative liquid UV white ink + **APLI 01230 (100 µm)** film (smooth side against resin, inked side UP facing UV).

> **V1.1 Hardware Changes (vs V1.00)**:
> - **`D4` (`1N5822RL`, 3 A / 40 V Schottky)**: footprint upgraded to **`DO-201AD` (`P15.24 mm`, `1.20 mm` drill, `2.60 mm` pads)** to fit thick `1N5822RL` leads.
> - **`D3` & `D5` (`P6KE15CA`, bidirectional TVS)**: lead pitch widened to **`12.70 mm` (`DO-15`, `1.20 mm` drill)** for stress-free lead bending.
> - **STM32 Reset Safety (`+4× 10 kΩ` pull-downs)**: added **`R52`** (`SPINDLE_EN` / `PC4`), **`R53`** (`SPINDLE_DIR` / `PB0`), **`R54`** (`COOLANT_FLOOD` / `PE7`) upstream of `U3` (`74HCT245`), and **`R55`** (`SPINDLE_PWM` / `PA8` before `R20`) to `GND`.
> - **Fuse `F1` (Option 1 — chassis mount)**: removed from PCB (direct `1.00 mm` copper trace to `D4`); mount the **`5×20` panel fuse holder (`0.5 A` or `0.63 A`)** inline on the `+12 V` wire before `J2.3`.

---

## 1. Verified KiCad 10 Design Rules & Specs (`V1.1`)

| Parameter | Applied / Verified Value |
| :--- | :--- |
| **Hardware Revision** | **`V1.1`** (`MEEM LinuxCNC Controller H743 V1.1 - Remora ETHERNET 01/2007`, with `Logo_MEEM` on `F.Silkscreen`) |
| **Board Outline (`Edge.Cuts`)** | **200.0 × 148.0 mm** (R = 3 mm corners, `0.25 mm` stroke, 4× M4 holes `H1..H4` at `185.0 × 133.0 mm`) |
| **Alignment Fiducials (`User.Drawings`)** | 4 outer targets (**212.0 × 160.0 mm**), 4 crosshairs centered in `H1..H4` (**185.0 × 133.0 mm**), **100.0 mm** scale ruler, **`TOP/F`** marker |
| **Track Widths** | **0.60 mm** (signals) · **0.80 mm** (`+5V`) · **1.00 mm** (power / `GND` / `+12V`) |
| **Clearances (`.kicad_dru`)** | **≥ 0.35 mm** (signal ↔ signal) · **≥ 1.00 mm** (`GND` ↔ any other net) · **≥ 0.80 mm** edge clearance · **0.84 mm** min pad-to-pad (`U1/J8/J17` at `1.70 mm`) |
| **Through-Hole Vias** | **78 untented vias** (`Ø 1.60 / 0.80 mm` & `Ø 1.80 / 0.80 mm` `GND`, annular ring `≥ 0.40 mm`), open for double-sided DIY soldering |
| **Unified Drilling (4 bits)** | **`0.80 mm`** (`281` holes: `78` vias + `203` PTH) · **`1.00 mm`** (`110` holes) · **`1.20 mm`** (`48` holes) · **`4.00 mm`** (`4` M4 NPTH) — **443 holes total** |
| **UV Solder Mask (`pad_to_mask_clearance`)** | **0.15 mm** expansion on all pads and 78 vias (`0` mask bridges, `≥ 0.54 mm` green web between `2.54 mm` pins) |
| **UV Silkscreen (`F.Silkscreen`)** | Line width **≥ 0.22 mm**, text **≥ 1.00 mm** / stroke **0.22–0.25 mm**, `Logo_MEEM` (`G***` hidden), mask subtracted. **`B.Silkscreen` = empty** |
| **Components** | **102 THT components** on PCB (`+` 4× M4 holes `H1..H4` `+` `Logo_MEEM` `+` 1× off-board `5×20` chassis fuse holder on `+12 V` wire) |
| **KiCad 10 Validation (`drc_V1.1.json` / `erc_V1.1.json`)** | **`0` DRC errors**, **`0` unconnected items**, **`0` ERC errors / warnings** |

---

## 2. Files to Print (`fab_diy_V1.1/diy_1to1/`)

> **Printing rule (Inkjet AND Laser)**: always print **A4 Landscape**, **100% / Actual Size** (*never use "Fit to page"*). All PDFs and SVGs are **centered precisely at A4 center** (`148.50 × 105.00 mm`).

### A. Inkjet Printer — APLI 01230 Transparent Film (100 µm) *(Primary UV Dry-Film Process)*

| Stage | PDF File (matching SVG also included) | Orientation | Polarity | Pad Holes | Physical Use (inked side UP) |
| :---: | :--- | :---: | :---: | :---: | :--- |
| **1a (Dry Film)** | `Etape1_FilmSec_JetEncre_F_Cu_NORMAL_NEGATIF_1to1.pdf` | **NORMAL** | **NEGATIVE** (clear traces, black background) | Small (`1`) | Blue UV dry film photoresist, **Top (`F.Cu`)** |
| **1b (Dry Film)** | `Etape1_FilmSec_JetEncre_B_Cu_MIROIR_NEGATIF_1to1.pdf` | **MIRROR** | **NEGATIVE** (clear traces, black background) | Small (`1`) | Blue UV dry film photoresist, **Bottom (`B.Cu`)** |
| **2a** | `Etape2_JetEncre_F_Mask_NORMAL_1to1.pdf` | **NORMAL** | **NORMAL** (solid black pads) | **None (`0`)** | Green UV mask (**GY-UVH900**), **Top (`F.Mask`)** |
| **2b** | `Etape2_JetEncre_B_Mask_MIROIR_1to1.pdf` | **MIRROR** | **NORMAL** (solid black pads) | **None (`0`)** | Green UV mask (**GY-UVH900**), **Bottom (`B.Mask`)** |
| **3** | `Etape3_JetEncre_F_Silkscreen_NORMAL_NEGATIF_1to1.pdf` | **NORMAL** | **NEGATIVE** (solid black background, clear text/logo) | Mask subtracted | White UV silkscreen, **Top (`F.Silkscreen`)** only |

### B. Laser Toner Transfer Alternative

| Stage | PDF File (matching SVG also included) | Orientation | Polarity | Pad Holes | Physical Use |
| :---: | :--- | :---: | :---: | :---: | :--- |
| **1a (Laser)** | `Etape1_Laser_F_Cu_MIROIR_1to1.pdf` | **MIRROR** | Normal | Small (`1`) | Toner transfer, **Top (`F.Cu`)** |
| **1b (Laser)** | `Etape1_Laser_B_Cu_NORMAL_1to1.pdf` | **NORMAL** | Normal | Small (`1`) | Toner transfer, **Bottom (`B.Cu`)** |

### C. Workshop & Industrial Files

- `Implantation_Top_1to1.pdf`: top assembly reference (silkscreen + logo + `F.Fab` + fiducials).
- `Plan_Percage_1to1.pdf`: unified **4-drill** map (`0.8 / 1.0 / 1.2 / 4.0 mm`).
- `bom_V1.1.xls` / `bom_V1.1.csv` / `positions_V1.1.csv`: full BOM (`102` PCB parts — 2-sheet Excel workbook) and placement coordinates.
- `cnc_breakout_h743_V1.1_gerbers.zip` & `gerbers/`: RS-274X Gerbers + Excellon `.drl`.

---

## 3. Unified 4-Bit Drill Table (Excellon `.drl` — 443 Holes)

| Drill Bit | Hole Count | Pad / Annular Ring | Components |
| :---: | :---: | :---: | :--- |
| **`0.80 mm`** | **281** | `1.50–1.80 mm` (`0.35–0.50 mm` ring) | **78 vias**, resistors (`R1..R55`), capacitors (`C1..C17`), LEDs (`D1/D2`), `U2/U3/U4` (DIP), test points (`TP1..TP7`) |
| **`1.00 mm`** | **110** | `1.70 mm` (`0.35 mm` ring) | Socket headers **`U1` (88)**, **`J8` (10)**, **`J17` (12)** |
| **`1.20 mm`** | **48** | `2.40–2.60 mm` (`0.60–0.70 mm` ring) | Phoenix `5.08 mm` terminal blocks **`J1..J7, J9..J11, J16, J18` (42)**, TVS diodes **`D3`, `D5` (4)**, Schottky **`D4` `1N5822RL` (2)** |
| **`4.00 mm`** | **4** | Non-plated (NPTH) | 4× M4 mounting holes **`H1..H4`** |

---

## 4. Power-Up & Safety Notes (Before Inserting `U1` and `J8`)

1. Check continuity/shorts between `+5V`/`GND`, `+3V3`/`GND`, `+12V`/`GND`, and `+5V`/`+3V3`.
2. Wire the **inline `5×20` chassis fuse holder (`0.5 A` or `0.63 A`)** on the `+12 V` lead before `J2.3`. **Never apply `24 VDC` to `J2.3`** (`D3` TVS `P6KE15CA` clamps above ~15 V).
3. **Orientation of `D4` (`1N5822RL`)**: in V1.1, the cathode band **`K`** faces **right** (toward `R45`, marked `K` + 3 bars on silkscreen).
4. Verify `TP1` (`+5V`), `TP2` (`+3.3V`), and `TP3` (`+12V`) relative to `TP4` (`GND`), and check `D1` (green 3.3 V) and `D2` (red 5 V).
5. All 4 `ENABLE` lines (`PE1`, `PB7`, `PA15`, `PC7`) have `10 kΩ` pull-ups to `+3V3`, and all 4 spindle/coolant outputs (`PC4`, `PB0`, `PE7`, `PA8`) now have `10 kΩ` pull-downs to `GND` (`R52..R55`).
