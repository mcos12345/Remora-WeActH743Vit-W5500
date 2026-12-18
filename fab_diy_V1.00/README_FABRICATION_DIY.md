# DIY 3-Step Fabrication Package — MEEM LinuxCNC Controller H743 V1.00

This package contains the complete manufacturing files (**hardware revision `V1.00`**: 1:1 scale PDF/SVG artwork centered on A4 landscape, RS-274X Gerbers, Excellon drill files, BOM, pick-and-place positions, and KiCad 10 DRC/ERC reports) tailored for **2-layer DIY PCB fabrication in 3 steps** on non-presensitized FR4 using **only 4 drill bits (`0.8 / 1.0 / 1.2 / 4.0 mm`)**:
1. **Step 1 — Copper (`F.Cu` & `B.Cu`)**: Thermal toner transfer (monochrome laser printer, e.g. HP LaserJet P1102 + yellow transfer paper) + ferric chloride etching.
2. **Step 2 — Green UV Solder Mask (`F.Mask` & `B.Mask`)**: Liquid negative UV solder mask resin (**Mechanic GY-UVH900**) + inkjet transparency film (**APLI 01230**, 100 µm, smooth side against resin → inked side facing UP toward UV lamp).
3. **Step 3 — White UV Silkscreen (`F.Silkscreen`)**: Liquid negative white UV ink + inkjet transparency film (**APLI 01230**, smooth side against resin → inked side facing UP toward UV lamp).

---

## 1. Verified KiCad 10 Hardware Specifications (`V1.00`)

| Parameter | Applied / Verified Value |
| :--- | :--- |
| **Hardware Revision** | **`V1.00`** (`MEEM LinuxCNC Controller H743 V1.00 — Remora ETHERNET`, with `Logo_MEEM` on `F.Silkscreen`) |
| **Board Outline (`Edge.Cuts`)** | **200.0 × 148.0 mm** (R = 3 mm rounded corners, `0.25 mm` stroke, 4× M4 mounting holes `H1..H4` at `185.0 × 133.0 mm` pitch) |
| **Alignment Fiducials (`User.Drawings`)** | 4× external registration crosshairs (**212.0 × 160.0 mm**), 4× center crosshairs inside `H1..H4` (**185.0 × 133.0 mm**), **100.0 mm** calibration ruler, **`TOP/F`** orientation key |
| **Copper Track Widths** | **0.60 mm** (`602` signal segments) · **0.80 mm** (`9` `+5V` segments) · **1.00 mm** (`127` power/`GND` segments) — **738 segments total** (`350` `F.Cu`, `388` `B.Cu`) |
| **Copper Clearances (`.kicad_dru`)** | **≥ 0.35 mm** (signal ↔ signal) · **≥ 1.00 mm** (`GND` ↔ any other net) · **≥ 0.80 mm** to board edge · min pad-to-pad gap = **0.84 mm** (`U1/J8/J17` at `1.70 mm`) |
| **Through-Hole Vias** | **76 vias** (`58` at `Ø 1.60 / 0.80 mm` + `18` `GND` at `Ø 1.80 / 0.80 mm`, annular ring `≥ 0.40 mm`), **untented** for two-sided DIY hand soldering |
| **Unified Drills (4 bits total)** | **`0.80 mm`** (`271` holes) · **`1.00 mm`** (`114` holes) · **`1.20 mm`** (`46` holes) · **`4.00 mm`** (`4` M4 NPTH holes) — **435 holes total** |
| **UV Solder Mask (`pad_to_mask_clearance`)** | **0.15 mm** expansion on all pads & vias (`0` solder mask bridges, `≥ 0.54 mm` green mask web between `2.54 mm` pins, mask-to-copper clearance `≥ 0.10 mm`) |
| **UV Silkscreen (`F.Silkscreen`)** | Graphic strokes **≥ 0.22 mm**, visible texts **≥ 1.00 mm** height / **0.22–0.25 mm** stroke, clean `Logo_MEEM` (`G***` hidden), solder mask subtraction enabled (`subtractmaskfromsilk = yes`). **`B.Silkscreen` is empty (`0` items)** |
| **Footprints** | **104 footprints** (`99` THT components + `4` M4 holes `H1..H4` + `1` `Logo_MEEM`) |
| **KiCad 10 Validation (`drc_V1.00.json` / `erc_V1.00.json`)** | **0 DRC errors**, **0 unconnected items**, **0 silkscreen overlaps**, **0 ERC errors / warnings** |

---

## 2. Print Checklist (`fab_diy_V1.00/diy_1to1/`)

> **Printing Rule (both Laser and Inkjet)**: always print in **A4 Landscape**, **100% / Actual Size** (*disable "Fit to Page"*). All PDFs and SVGs are centered on A4 (`148.50 × 105.00 mm`).

### A. Monochrome Laser Printer — HP LaserJet P1102 (Yellow Toner Transfer Paper)

*Driver settings: 100% Black & White, maximum toner density, EconoMode OFF, 600/1200 dpi.*

| Step | PDF File (matching `.svg` included) | Orientation | Polarity | Drill Marks | Physical Placement |
| :---: | :--- | :---: | :---: | :---: | :--- |
| **1a** | `Etape1_Laser_F_Cu_MIROIR_1to1.pdf` | **MIRRORED** *(`TOP/F` reversed)* | Normal (copper = black) | Small pilot (`1`) | **Top copper (`F.Cu`)**, toner directly against copper |
| **1b** | `Etape1_Laser_B_Cu_NORMAL_1to1.pdf` | **NORMAL** *(`TOP/F` readable)* | Normal (copper = black) | Small pilot (`1`) | **Bottom copper (`B.Cu`)**, toner directly against copper |

### B. Inkjet Printer — APLI 01230 Transparency Film (100 µm)

*Driver settings: Best/Photo quality, Transparency/Glossy Photo media, maximum black density. **UV exposure placement: SMOOTH (unprinted) side against PCB/resin, INKED side facing UP toward UV lamp.***

| Step | PDF File (matching `.svg` included) | Orientation | Polarity | Pad Holes | Physical Placement (ink UP) |
| :---: | :--- | :---: | :---: | :---: | :--- |
| **1a (Dry Film)** | `Etape1_FilmSec_JetEncre_F_Cu_NORMAL_NEGATIF_1to1.pdf` | **NORMAL** *(`TOP/F` readable)* | **NEGATIVE** (transparent copper tracks, black isolation) | Small pilot (`1`) | UV blue **Dry Film Photoresist**, **Top copper (`F.Cu`)** |
| **1b (Dry Film)** | `Etape1_FilmSec_JetEncre_B_Cu_MIROIR_NEGATIF_1to1.pdf` | **MIRRORED** *(`TOP/F` reversed)* | **NEGATIVE** (transparent copper tracks, black isolation) | Small pilot (`1`) | UV blue **Dry Film Photoresist**, **Bottom copper (`B.Cu`)** |
| **2a** | `Etape2_JetEncre_F_Mask_NORMAL_1to1.pdf` | **NORMAL** *(`TOP/F` readable)* | **NORMAL** (solid black pads, rest transparent) | **None (`0`)** | Green UV mask (**GY-UVH900**), **Top (`F.Mask`)** |
| **2b** | `Etape2_JetEncre_B_Mask_MIROIR_1to1.pdf` | **MIRRORED** *(`TOP/F` reversed)* | **NORMAL** (solid black pads, rest transparent) | **None (`0`)** | Green UV mask (**GY-UVH900**), **Bottom (`B.Mask`)** |
| **3** | `Etape3_JetEncre_F_Silkscreen_NORMAL_NEGATIF_1to1.pdf` | **NORMAL** *(`TOP/F` readable)* | **NEGATIVE** (solid black background, transparent text/logo/outlines) | Mask subtracted | White UV silkscreen, **Top (`F.Silkscreen`)** only (`B.Silkscreen` empty) |

### C. Workshop & Factory Files

- `Implantation_Top_1to1.pdf`: Top assembly reference (silkscreen + logo + `F.Fab` outlines + alignment marks).
- `Plan_Percage_1to1.pdf`: Unified **4-drill** drill map (`0.8 / 1.0 / 1.2 / 4.0 mm`).
- `bom_V1.00.xls` / `bom_V1.00.csv` / `positions_V1.00.csv`: Bill of Materials (`99` components — formatted 2-sheet Excel workbook `BOM_Groupee` + `BOM_Detaillee` ready to print) and placement coordinates.
- `cnc_breakout_h743_V1.00_gerbers.zip` & `gerbers/`: RS-274X Gerbers + Excellon `.drl` (4 unified drill sizes).

---

## 3. Unified 4-Bit Drill Table (Excellon `.drl` — 435 Holes)

| Drill Bit | Hole Count | Pad / Annular Ring | Components |
| :---: | :---: | :---: | :--- |
| **`0.80 mm`** | **271** | `1.50–1.80 mm` (ring `0.35–0.50 mm`) | **76 vias**, resistors (`R1..R51`), capacitors (`C1..C17`), LEDs (`D1/D2`), `U2/U3/U4` DIP sockets, test points (`TP1..TP7`) |
| **`1.00 mm`** | **114** | `1.70–2.20 mm` (ring `0.35–0.60 mm`) | Headers **`U1` (88)**, **`J8` (10)**, **`J17` (12)** *(fits standard `0.64 mm` square pins & round tulip headers)*, fuse **`F1` (2)**, diode **`D4` (2)** |
| **`1.20 mm`** | **46** | `2.40–2.60 mm` (ring `0.60–0.70 mm`) | Phoenix `5.08 mm` screw terminals **`J1..J7, J9..J11, J16, J18` (42)**, TVS diodes **`D3`, `D5` (4)** |
| **`4.00 mm`** | **4** | Non-plated (NPTH) | 4× M4 mounting holes **`H1..H4`** |

---

## 4. Laser ↔ Inkjet Scale Check & Recommended DIY Workflow

1. **Pre-etch scale verification**: measure `Edge.Cuts` (**200.0 × 148.0 mm**), outer crosshairs (**212.0 × 160.0 mm**), and the **100.0 mm** ruler on both the Laser print and Inkjet transparency. Overlay `Etape2_JetEncre_F_Mask_NORMAL_1to1` (ink UP) against `Etape1_Laser_F_Cu_MIROIR_1to1` (toner DOWN, flipped top-to-bottom) over a light source to confirm all 4 corners and pads coincide.
2. **Step 1 (Copper)**: align `F_Cu_MIROIR` and `B_Cu_NORMAL` toner-to-toner via the 4 outer fiducials, transfer onto cleaned FR4, etch in ferric chloride, strip toner with acetone.
3. **Step 2 (Green UV Solder Mask — BEFORE drilling the 431 small holes)**: applying liquid GY-UVH900 before drilling prevents resin from clogging holes; all 76 untented vias stay exposed for soldering after drilling. Place film smooth-side against resin (inked side UP), expose to UV, clean uncured pads with IPA, then post-cure under UV (`F.Mask`, then `B.Mask`).
4. **Step 3 (White UV Silkscreen)**: apply thin white UV ink over the fully cured green mask, expose with `Etape3_JetEncre_F_Silkscreen_NORMAL_NEGATIF_1to1` (smooth-side against ink, inked side UP), rinse gently with IPA, and post-cure under UV.
5. **Drilling & Assembly**: drill with the 4 bits (`0.8 / 1.0 / 1.2 / 4.0 mm`), solder all 76 vias on both sides (`F.Cu` + `B.Cu`), then solder THT components (solder both sides on pins connected to `F.Cu` traces).
6. **Power-Up Safety (before inserting `U1` & `J8`)**: verify no shorts across `+5V`, `+3V3`, `+12V`, and `GND`; apply **`+12 VDC` max** on `J2.3` (`D3` TVS `P6KE15A` clamps above ~15 V — **do NOT apply 24 VDC**); check `TP1` (`+5V`), `TP2` (`+3.3V`), `TP3` (`+12V`) vs `TP4` (`GND`) and LEDs `D1`/`D2`.
