# Guide d'utilisation — CNC Breakout H743 v3.4 (LinuxCNC + Remora + W5500 Ethernet)

Ce dossier contient l'ensemble complet pret a compiler et deployer pour votre carte **Breakout WeAct STM32H743VIT6 v3.4** (`200 x 148 mm`, routage DIY double face pistes signal `0,60 mm`, `+5V` `0,80 mm`, puissance `1,00 mm`, isolement `GND >= 1,00 mm`, embase d'extension `J17` 2x6 GPIO 3,3 V) avec **LinuxCNC + Remora + Ethernet W5500**, **sans encodeurs AS5045B** (fonctionnement boucle ouverte haute precision par generateur DDS materiel 40 kHz).

> **Nouveautes v3.4** : protections et filtrage ajoutes sur PCB (`F1` PTC 0,55 A + `D4` 1N5819 + `D3` TVS P6KE15A sur +12 V, `D5` P6KE15A + `R33` 100 Ω sur sortie 0–10 V, resistances serie `R34..R48` 100 Ω sur sorties 5 V, condensateurs de decouplage `C15..C17`, bornier dedie `J18` E-Stop NC et points de test `TP1..TP7`), **4 signaux `ENABLE` independants (`PE1`/`PB7`/`PA15`/`PC7`) avec pull-up 10 kΩ (`R11`, `R49`, `R50`, `R51`) vers `+3V3` via `U3` (`A0..A3`)**, pistes signal affinees a `0,60 mm`, cinematique LinuxCNC corrigee en `trivkins coordinates=XYZY` (Joint 0=X, Joint 1=Y1, Joint 2=Z, Joint 3=Y2) et bus SPI2 W5500 optimise a **18,75 MHz** (`SPI_BAUDRATEPRESCALER_8`).

---

## 1. Brochage reel valide sur vos schemas KiCad

> **Important** : ce mapping correspond exactement a vos schemas KiCad (`cnc_breakout_h743`). Ne PAS suivre de guides externes utilisant SPI1 (conflit avec DIR et Broche).

### Moteurs DM556 (via buffers 3.3V -> 5V SN74HCT245N U2/U3)
| Joint LinuxCNC | Axe | `STEP` (MCU) | `DIR` (MCU) | `ENA` (MCU) | Entree `U3` / Pull-up 10 kΩ -> `+3V3` |
| :--- | :---: | :---: | :---: | :---: | :---: |
| Joint 0 | **X** | `PA0` | `PA4` | **`PE1`** | `U3.2 (A0)` / `R11` |
| Joint 1 | **Y1** | `PA1` | `PA5` | **`PB7`** | `U3.3 (A1)` / `R49` |
| Joint 2 | **Z** | `PA2` | `PA6` | **`PA15`** | `U3.4 (A2)` / `R50` (+ `TP5`) |
| Joint 3 | **Y2** | `PA3` | `PA7` | **`PC7`** | `U3.5 (A3)` / `R51` |

### Module Ethernet W5500 (Socket J8 sur SPI2, montage frontal `F.Cu` alim **5 VDC**)
> Empreinte `J8` (`55 x 28 mm`) orientee pour montage direct face avant (`F.Cu`) avec prise `RJ45` a droite : colonne gauche `[5V (Pin 2), GND (Pin 4), RST (Pin 6), INT (Pin 8), NC (Pin 10)]`, colonne droite `[3.3V NC (Pin 1), MISO (Pin 3), MOSI (Pin 5), SCS (Pin 7), SCK (Pin 9)]`.

| Signal W5500 | Pin J8 / STM32H743 | Remarque |
| :--- | :---: | :--- |
| **`5V` (alim module)** | `J8.2` -> `+5V` | Alimentation **+5 VDC** (regulateur 3,3 V integre sur module W5500) |
| **`3.3V` (broche module)** | `J8.1` -> `NC` | Non connecte cote carte mere (`no_connect` KiCad) |
| **`GND`** | `J8.4` -> `GND` | Masse commune |
| `SCK` | `J8.9` / `PB10` | `SPI2_SCK` (AF5) |
| `MISO` | `J8.3` / `PC2` (`PC2_C`) | `SPI2_MISO` + commutateur analogique `SYSCFG` ferme |
| `MOSI` | `J8.5` / `PC3` (`PC3_C`) | `SPI2_MOSI` + commutateur analogique `SYSCFG` ferme |
| `CS / SCS` | `J8.7` / `PB5` | Pull-up 10k R13 vers 3.3V (broche libre WeAct v3.2) |
| `RST` | `J8.6` / `PD8` | Reset materiel W5500 actif bas |
| `INT` | `J8.8` / `PD0` | Cable sur J8 (polling LwIP utilise par defaut, broche libre WeAct v3.2) |

- IP carte par defaut : **`10.10.10.10`** (masque `255.255.255.0`, passerelle `10.10.10.1`)
- Port UDP Remora : **`27181`** | Port TFTP config : **`69`**

### Broche 0-10 V & Sorties auxiliaires (J11 / J7)
| Fonction | Pin STM32 | Bit HAL (`remora.*`) | Etage materiel |
| :--- | :---: | :---: | :--- |
| `SPINDLE_PWM` (0-10V) | `PA8` (`TIM1_CH1`) | `remora.SP.0` (`0..100%`) | RC 1k/1uF + LM358 gain x3 |
| `SPINDLE_EN` | `PC4` | `remora.output.00` | SN74HCT245N U3 -> J7 |
| `SPINDLE_DIR` | `PB0` | `remora.output.01` | SN74HCT245N U3 -> J7 |
| `COOLANT_FLOOD` | `PE7` | `remora.output.02` | SN74HCT245N U3 -> J7 |

### Entrees opto-isolees PC817C (pull-up externe 47k -> `Pull None`)
Quand l'optocoupleur est alimente, la broche STM32 passe a `0` (`remora.input.XX = 0`, `remora.input.XX.not = 1`).

| Entree PCB (J9/J10) | Pin STM32 | Bit HAL | Role par defaut dans `.hal` |
| :--- | :---: | :---: | :--- |
| `X_LIMIT` | `PB12` | `input.00` | Home/Limite X (`.not` = NO) |
| `Y1_LIMIT` | `PB13` | `input.01` | Home/Limite Y1 (`.not` = NO) |
| `Z_LIMIT` | `PB14` | `input.02` | Home/Limite Z (`.not` = NO) |
| `Y2_LIMIT` | `PB15` | `input.03` | Home/Limite Y2 (`.not` = NO) |
| `Z_PROBE` | `PC5` | `input.04` | Palpeur outil (`.not` = NO) |
| `E_STOP` | `PE9` | `input.05` | Arret urgence (**NF/NC** sur `input.05`) |
| `FEED_HOLD` | `PE8` | `input.06` | Pause avance (`.not` = NO, broche libre WeAct v3.1) |
| `CYCLE_START` | `PE15` | `input.07` | Depart cycle (optionnel en commentaire, broche libre WeAct v3.1) |

- Debug serie USART1 (`115200 8N1`) : `PA9` (TX), `PA10` (RX)
- Console USB-C virtuelle optionnelle (**USB CDC** `PA11`/`PA12`, `/dev/ttyACM0` sous Linux) : activee par defaut dans `WeAct_H743_ETH` et `WeAct_H743_ETH_TestBench` pour les logs de demarrage (buffer non bloquant, priorite IRQ 8 < SPI2/DMA/TIM, **non requise par LinuxCNC** qui dialogue uniquement par Ethernet UDP `27181` et TFTP `69`).
- LED de vie onboard WeAct : `PE3` (clignote a 2 Hz une fois `config.txt` charge, ou 4 Hz avec la config par defaut)

### Embase d'extension `J17` 2x6 2,54 mm (GPIO 3,3 V directs MCU)
> **Attention (niveau logique 3,3 V direct)** : les 10 GPIO sur `J17` sont relies directement au STM32H743 (sans resistance ni condensateur sur carte). Pour brancher votre module externe PC817C 4 entrees (ou d'autres capteurs), alimentez la sortie du module en `+3V3`/`GND` depuis les broches 1 et 2 et activez `"Modifier": "Pull Up"` dans `config.txt` si le module est a collecteur ouvert sans pull-up integree.

| Pin impaire (gauche) | Signal (`J17`) | Broche WeAct (`U1`) | Pin paire (droite) | Signal (`J17`) | Broche WeAct (`U1`) |
| :---: | :---: | :---: | :---: | :---: | :---: |
| **1** | **`+3V3`** | Rail `+3V3` | **2** | **`GND`** | Plan de masse |
| **3** | **`PD15`** | `U1.56` | **4** | **`PE5`** | `U1.5` |
| **5** | **`PD14`** | `U1.55` | **6** | **`PE4`** | `U1.6` |
| **7** | **`PD10`** | `U1.51` | **8** | **`PE6`** | `U1.8` |
| **9** | **`PD9`** | `U1.50` | **10** | **`PC1`** | `U1.11` |
| **11** | **`PB1`** | `U1.27` | **12** | **`PC0`** | `U1.12` |

---

## 2. Etape 1 — Compiler et flasher le firmware STM32H743

Depuis `firmware/Remora-STM32H7xx-PIO` :

- **Pour la carte Breakout PCB v3.4 (`J8` SPI2 `PB5/PB10/PC2/PC3/PD8/PD0` @ 18,75 MHz)** :
```bash
/home/rachid4476/.platformio/penv/bin/pio run -e WeAct_H743_ETH
/home/rachid4476/.platformio/penv/bin/pio run -e WeAct_H743_ETH -t upload
```
- **Pour le banc de test `testW5500` sur fils (`SPI2` `PB12/PB13/PB14/PB15`, `RST=PB1`, `INT=PB0` @ 9,375 MHz)** :
```bash
/home/rachid4476/.platformio/penv/bin/pio run -e WeAct_H743_ETH_TestBench
/home/rachid4476/.platformio/penv/bin/pio run -e WeAct_H743_ETH_TestBench -t upload
```
> Sur banc de test `WeAct_H743_ETH_TestBench`, téléversez impérativement [`config_testbench.txt`](config_testbench.txt) (qui remappe `SPINDLE_DIR` vers `PD_8` et les 4 entrées limites vers `PB_5/PB_10/PC_2/PC_3` afin d'éviter tout conflit avec `PB0`/`PB12..PB15`).

- Les deux environnements utilisent la carte `weact_mini_h743vitx` (HSE 25 MHz -> 480 MHz, `PLL2P` 150 MHz pour SPI123), l'adresse MAC `02:08:DC:74:30:01` et le linker script `STM32H743VITX_ETH_FLASH.ld` :
  - **Banque 1** (`0x08000000`, 1024 Ko) : programme Remora
  - **Banque 2 Secteur 6** (`0x081C0000`, 128 Ko) : reception TFTP
  - **Banque 2 Secteur 7** (`0x081E0000`, 128 Ko) : stockage JSON actif
- A la premiere mise sous tension (avant upload JSON), la LED bleue `PE3` clignote a 4 Hz, la console `/dev/ttyACM0` rejoue les traces `VERSIONR = 0x04` / IP et le W5500 repond au ping sur `10.10.10.10`.

---

## 3. Etape 2 — Configurer le reseau du PC LinuxCNC

Fixez une IP statique sur l'interface Ethernet reliee a la carte (cable droit ou switch) :
- IP PC : **`10.10.10.1`** (ou `10.10.10.2`) / Masque : **`255.255.255.0`**
- Testez la connexion :
```bash
ping -c 4 10.10.10.10
```

---

## 4. Etape 3 — Envoyer `config.txt` par TFTP vers la carte

Sur le PC LinuxCNC (dans `LinuxCNC/Remora-ETH/`, script autonome `python3` sans dépendance externe) :
```bash
# Carte PCB v3.4 :
python3 upload_config.py config.txt 10.10.10.10
# Ou banc de test testW5500 (cible WeAct_H743_ETH_TestBench) :
python3 upload_config.py config_testbench.txt 10.10.10.10
```
La carte valide le CRC32, ecrit la configuration en Flash (Banque 2 Secteur 7 par mots de 256 bits) et l'active. Un redemarrage de la carte confirme le chargement de `config.txt` (LED `PE3` a 2 Hz).

---

## 5. Etape 4 — Compiler et installer le pilote temps reel `remora-eth-3.0`

```bash
cd LinuxCNC/Remora-ETH
sudo halcompile --install remora-eth-3.0.c
```

---

## 6. Etape 5 — Lancer LinuxCNC

Copiez `cnc_breakout_h743.ini`, `cnc_breakout_h743.hal` et `tool.tbl` dans `~/linuxcnc/configs/cnc_breakout_h743/` puis lancez :
```bash
linuxcnc ~/linuxcnc/configs/cnc_breakout_h743/cnc_breakout_h743.ini
```

### Checklist avant premiere mise en mouvement
1. **E-Stop** : si aucun bouton NF (NC) n'est encore branche sur l'entree `E_STOP` (`PE9`), alimentez cette boucle en 24V (etat normal ferme) ou LinuxCNC restera en arret d'urgence (securite active par defaut).
2. **Echelle pas/mm (`SCALE`)** : ajustez `[JOINT_0..3]SCALE` dans `cnc_breakout_h743.ini` (par defaut `160.0` pour micro-pas `800/tr` + vis pas `5 mm`).
3. **Sens des axes / Portique Y1-Y2** : verifiez en manuel tres lent que `Y1` et `Y2` avancent dans le **meme sens** ; inversez le signe de `SCALE` (`-160.0`) sur un joint si un moteur tourne a l'envers.
4. **Tension 0-10 V broche** : ajustez le potentiometre de tare/gain s'il y en a un, ou `SPINDLE_0]MAX_RPM` / `PWM_SCALE`, et verifiez au multimetre sur `J11` (`0 V` a `M5`, ~`5 V` a `M3 S12000`, ~`10 V` a `M3 S24000`).
