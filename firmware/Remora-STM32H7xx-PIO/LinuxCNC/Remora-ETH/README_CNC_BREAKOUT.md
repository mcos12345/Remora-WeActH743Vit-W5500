# User Guide — CNC Breakout H743 v3.4 (LinuxCNC + Remora + W5500 Ethernet)

This folder contains the complete, ready-to-compile and deploy configuration for the **WeAct STM32H743VIT6 CNC Breakout Board v3.4** (`200 × 148 mm`, 2-layer DIY PCB with `0.60 mm` signal tracks, `0.80 mm` `+5V`, `1.00 mm` power/GND, `GND >= 1.00 mm` clearance, and `J17` 2×6 3.3 V GPIO expansion header) running **LinuxCNC + Remora + W5500 Ethernet**, **open-loop** (without AS5045B encoders) using the 40 kHz hardware DDS step generator.

> **v3.4 Highlights**: PCB protection & filtering (`F1` 0.55 A PTC + `D4` 1N5819 + `D3` TVS P6KE15A on +12 V, `D5` P6KE15A + `R33` 100 Ω on 0–10 V output, `R34..R48` 100 Ω series resistors on 5 V outputs, `C15..C17` decoupling capacitors, dedicated `J18` NC E-Stop terminal and `TP1..TP7` test points), **4 independent `ENABLE` signals (`PE1`/`PB7`/`PA15`/`PC7`) with `10 kΩ` pull-ups (`R11`, `R49`, `R50`, `R51`) to `+3V3` via `U3` (`A0..A3`)**, `0.60 mm` signal traces, `trivkins coordinates=XYZY` kinematics (Joint 0=X, Joint 1=Y1, Joint 2=Z, Joint 3=Y2), W5500 SPI2 bus at **18.75 MHz** (`SPI_BAUDRATEPRESCALER_8`), and guaranteed **`5.0 µs` STEP/DIR pulse timing** for DM556 drivers.

---

## 1. Verified Pinout Matching the KiCad Schematics

> **Important**: This pin mapping matches the KiCad schematics (`hardware_Kicad/cnc_breakout_h743_v3.4`). Do **NOT** follow external SPI1 wiring guides (they conflict with `DIR` and Spindle pins).

### DM556 Stepper Drivers (via 3.3 V → 5 V SN74HCT245N Buffers U2/U3)
| LinuxCNC Joint | Axis | `STEP` (MCU) | `DIR` (MCU) | `ENA` (MCU) | `U3` Input / `10 kΩ` Pull-up → `+3V3` |
| :--- | :---: | :---: | :---: | :---: | :---: |
| Joint 0 | **X** | `PA0` | `PA4` | **`PE1`** | `U3.2 (A0)` / `R11` |
| Joint 1 | **Y1** | `PA1` | `PA5` | **`PB7`** | `U3.3 (A1)` / `R49` |
| Joint 2 | **Z** | `PA2` | `PA6` | **`PA15`** | `U3.4 (A2)` / `R50` (+ `TP5`) |
| Joint 3 | **Y2** | `PA3` | `PA7` | **`PC7`** | `U3.5 (A3)` / `R51` |

### W5500 Ethernet Module (`J8` Socket on SPI2, Top-Side `F.Cu` Mount, **5 VDC** Supply)
> Footprint `J8` (`55 × 28 mm`) oriented for direct front-side (`F.Cu`) mounting with the `RJ45` jack on the right: left column `[5V (Pin 2), GND (Pin 4), RST (Pin 6), INT (Pin 8), NC (Pin 10)]`, right column `[3.3V NC (Pin 1), MISO (Pin 3), MOSI (Pin 5), SCS (Pin 7), SCK (Pin 9)]`.

| W5500 Signal | J8 Pin / STM32H743 | Notes |
| :--- | :---: | :--- |
| **`5V` (module power)** | `J8.2` → `+5V` | **+5 VDC** supply (onboard 3.3 V regulator on W5500 module) |
| **`3.3V` (module pin)** | `J8.1` → `NC` | Unconnected on carrier board (`no_connect` in KiCad) |
| **`GND`** | `J8.4` → `GND` | Common ground |
| `SCK` | `J8.9` / `PB10` | `SPI2_SCK` (AF5) |
| `MISO` | `J8.3` / `PC2` (`PC2_C`) | `SPI2_MISO` + `SYSCFG` analog switch closed |
| `MOSI` | `J8.5` / `PC3` (`PC3_C`) | `SPI2_MOSI` + `SYSCFG` analog switch closed |
| `CS / SCS` | `J8.7` / `PB5` | `10 kΩ` pull-up `R13` to 3.3 V (free WeAct v3.2 pin) |
| `RST` | `J8.6` / `PD8` | Active-low hardware W5500 reset |
| `INT` | `J8.8` / `PD0` | Wired on `J8` (LwIP polling used by default, free WeAct v3.2 pin) |

- Default board IP: **`10.10.10.10`** (netmask `255.255.255.0`, gateway `10.10.10.1`)
- Remora UDP port: **`27181`** | TFTP config upload port: **`69`**

### 0–10 V Spindle & Auxiliary Outputs (`J11` / `J7`)
| Function | STM32 Pin | HAL Pin (`remora.*`) | Hardware Stage |
| :--- | :---: | :---: | :--- |
| `SPINDLE_PWM` (0–10 V) | `PA8` (`TIM1_CH1`) | `remora.SP.0` (`0..100%`) | RC 1 kΩ / 1 µF + LM358 ×3 gain |
| `SPINDLE_EN` | `PC4` | `remora.output.00` | SN74HCT245N U3 → `J7` |
| `SPINDLE_DIR` | `PB0` | `remora.output.01` | SN74HCT245N U3 → `J7` |
| `COOLANT_FLOOD` | `PE7` | `remora.output.02` | SN74HCT245N U3 → `J7` |

### Opto-Isolated Inputs PC817C (External 47 kΩ Pull-Up → `Pull None`)
When the optocoupler LED is energized, the STM32 pin is pulled LOW (`remora.input.XX = 0`, `remora.input.XX.not = 1`).

| PCB Input (`J9`/`J10`) | STM32 Pin | HAL Bit | Default Role in `.hal` |
| :--- | :---: | :---: | :--- |
| `X_LIMIT` | `PB12` | `input.00` | X Home/Limit (`.not` = NO) |
| `Y1_LIMIT` | `PB13` | `input.01` | Y1 Home/Limit (`.not` = NO) |
| `Z_LIMIT` | `PB14` | `input.02` | Z Home/Limit (`.not` = NO) |
| `Y2_LIMIT` | `PB15` | `input.03` | Y2 Home/Limit (`.not` = NO) |
| `Z_PROBE` | `PC5` | `input.04` | Tool Probe (`.not` = NO) |
| `E_STOP` | `PE9` | `input.05` | Emergency Stop (**NC** on `input.05`) |
| `FEED_HOLD` | `PE8` | `input.06` | Feed Hold (`.not` = NO, free WeAct v3.1 pin) |
| `CYCLE_START` | `PE15` | `input.07` | Cycle Start (optional/commented, free WeAct v3.1 pin) |

- Debug serial USART1 (`115200 8N1`): `PA9` (TX), `PA10` (RX)
- Optional virtual USB-C console (**USB CDC** on `PA11`/`PA12`, `/dev/ttyACM0` on Linux): enabled by default in `WeAct_H743_ETH` and `WeAct_H743_ETH_TestBench` for boot diagnostics (non-blocking ring buffer, IRQ priority 8 < SPI2/DMA/TIM, **not required by LinuxCNC**, which communicates exclusively over Ethernet UDP `27181` and TFTP `69`).
- Onboard WeAct status LED: `PE3` (blinks at 2 Hz once `config.txt` is loaded, or 4 Hz with the built-in default config).

### Expansion Header `J17` 2×6 2.54 mm (Direct 3.3 V MCU GPIOs)
> **Warning (direct 3.3 V logic level)**: The 10 GPIOs on `J17` connect directly to the STM32H743 (no onboard resistors or filter capacitors). To connect an external 4-channel PC817C module (or other sensors), power the output side from `+3V3`/`GND` on pins 1 & 2 and enable `"Modifier": "Pull Up"` in `config.txt` if using open-collector outputs without external pull-ups.

| Odd Pin (Left) | Signal (`J17`) | WeAct Pin (`U1`) | Even Pin (Right) | Signal (`J17`) | WeAct Pin (`U1`) |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **1** | **`+3V3`** | `+3V3` Rail | **2** | **`GND`** | Ground Plane |
| **3** | **`PD15`** | `U1.56` | **4** | **`PE5`** | `U1.5` |
| **5** | **`PD14`** | `U1.55` | **6** | **`PE4`** | `U1.6` |
| **7** | **`PD10`** | `U1.51` | **8** | **`PE6`** | `U1.8` |
| **9** | **`PD9`** | `U1.50` | **10** | **`PC1`** | `U1.11` |
| **11** | **`PB1`** | `U1.27` | **12** | **`PC0`** | `U1.12` |

---

## 2. Step 1 — Build and Flash the STM32H743 Firmware

From `firmware/Remora-STM32H7xx-PIO`:

- **For the v3.4 Breakout PCB (`J8` SPI2 `PB5/PB10/PC2/PC3/PD8/PD0` @ 18.75 MHz)**:
```bash
pio run -e WeAct_H743_ETH
pio run -e WeAct_H743_ETH -t upload
```
- **For the jumper-wire benchtop test setup (`SPI2` `PB12/PB13/PB14/PB15`, `RST=PB1`, `INT=PB0` @ 9.375 MHz)**:
```bash
pio run -e WeAct_H743_ETH_TestBench
pio run -e WeAct_H743_ETH_TestBench -t upload
```
> On the `WeAct_H743_ETH_TestBench` target, always upload [`config_testbench.txt`](config_testbench.txt) (which remaps `SPINDLE_DIR` to `PD_8` and the 4 limit inputs to `PB_5/PB_10/PC_2/PC_3` to avoid pin conflicts with `PB0`/`PB12..PB15`).

- Both targets use `weact_mini_h743vitx` (25 MHz HSE → 480 MHz SYSCLK, `PLL2P` 150 MHz for SPI123), MAC `02:08:DC:74:30:01`, and linker script `STM32H743VITX_ETH_FLASH.ld`:
  - **Bank 1** (`0x08000000`, 1024 KB): Remora firmware
  - **Bank 2 Sector 6** (`0x081C0000`, 128 KB): TFTP upload staging area
  - **Bank 2 Sector 7** (`0x081E0000`, 128 KB): Active JSON configuration storage
- On first boot (before uploading JSON), blue LED `PE3` blinks at 4 Hz, `/dev/ttyACM0` replays `VERSIONR = 0x04` and IP logs, and the W5500 responds to ping at `10.10.10.10`.

---

## 3. Step 2 — Configure the LinuxCNC PC Network

Assign a static IP on the Ethernet interface connected to the board (direct cable or switch):
- PC IP: **`10.10.10.2`** (or `10.10.10.1`) / Netmask: **`255.255.255.0`**
- Verify connectivity:
```bash
ping -c 4 10.10.10.10
```

---

## 4. Step 3 — Upload `config.txt` via TFTP

On the LinuxCNC PC (from `LinuxCNC/Remora-ETH/`, standalone Python 3 stdlib script with zero external dependencies):
```bash
# v3.4 Breakout PCB:
python3 upload_config.py config.txt 10.10.10.10
# Or benchtop test target (WeAct_H743_ETH_TestBench):
python3 upload_config.py config_testbench.txt 10.10.10.10
```
The board verifies the CRC-32 checksum, writes the configuration to Flash (Bank 2 Sector 7 in 256-bit words), and reboots automatically. Once `config.txt` is active, LED `PE3` blinks at 2 Hz.

---

## 5. Step 4 — Build and Install the `remora-eth-3.0` Realtime HAL Driver

```bash
cd LinuxCNC/Remora-ETH
sudo halcompile --install remora-eth-3.0.c
```

---

## 6. Step 5 — Launch LinuxCNC

Copy `cnc_breakout_h743.ini`, `cnc_breakout_h743.hal`, and `tool.tbl` into `~/linuxcnc/configs/cnc_breakout_h743/` (or launch directly from `LinuxCNC/Remora-ETH/`):
```bash
linuxcnc cnc_breakout_h743.ini
```

### Pre-Motion Checklist
1. **E-Stop**: If no NC E-Stop button is wired to `E_STOP` (`PE9`) yet, keep the 24 V NC loop closed (or tie `PE9` to `GND` on a bare testbench), otherwise LinuxCNC stays in E-Stop by design.
2. **Steps/mm Scale (`SCALE`)**: Adjust `[JOINT_0..3]SCALE` in `cnc_breakout_h743.ini` (default `160.0` for `800 pulses/rev` + `5 mm` pitch ballscrew).
3. **Axis Direction / Dual-Motor Y Gantry (`Y1` + `Y2`)**: Jog slowly in manual mode and verify that `Y1` and `Y2` move in the **same direction**; negate `SCALE` (e.g., `-160.0`) on a joint if its motor runs reversed.
4. **0–10 V Spindle Output**: Adjust `[SPINDLE_0]MAX_RPM` / `PWM_SCALE` and verify output voltage on `J11` with a multimeter (`0 V` at `M5`, `~5 V` at `M3 S12000`, `~10 V` at `M3 S24000`).
