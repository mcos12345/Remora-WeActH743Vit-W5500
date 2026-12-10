# Remora-WeActH743Vit-W5500 — Carte CNC Breakout STM32H743 v3.4

Projet complet (conception matérielle KiCad, dossier de fabrication DIY/usine, firmware PlatformIO Remora STM32H743 + Ethernet W5500 et configuration LinuxCNC/HAL) pour carte **CNC Breakout WeAct Studio MiniSTM32H743VIT6 v3.4**.

---

## Structure du dépôt

- **`hardware_Kicad/`** : projet KiCad complet (`cnc_breakout_h743_v3.4.kicad_pro`, 8 feuilles schématiques hiérarchiques, PCB double face `200 × 148 mm`, symboles et empreintes `WeActStudio`, netlist `netlist_v34.net`, previews et rapports).
- **`fab_diy_v3.4/`** : dossier de fabrication DIY et usine — fichiers Gerber RS-274X, perçage Excellon, BOM (`bom_v3.4.csv`), positions (`positions_v3.4.csv`), typons PDF/SVG échelle **1:1** centrés sur **A4 paysage** (`diy_1to1/`), rapports ERC/DRC (`0` erreur). Voir également `README_FABRICATION_DIY.md`.
- **`firmware/Remora-STM32H7xx-PIO/`** : firmware Remora STM32H743 + W5500 (PlatformIO / STM32Cube HAL, USB CDC logs) et fichiers LinuxCNC dans `LinuxCNC/Remora-ETH/`.

---

## Caractéristiques matérielles v3.4 vérifiées

- **PCB double face DIY** : `200,0 × 148,0 mm`, plans de masse `GND` sur `F.Cu` et `B.Cu`, 4 trous M4 (`H1..H4`).
- **Largeurs de pistes & clairances** : pistes signal **`0,60 mm`** (`602` segments), `+5V` **`0,80 mm`** (`9` segments), puissance et ponts `GND` **`1,00 mm`** (`126` segments), isolement `GND ≥ 1,00 mm`, `76` vias traversants (`Ø 1,60/0,80 mm` et `1,80/0,80 mm`).
- **Validation KiCad** : **0 erreur ERC**, **0 erreur DRC**, **0 élément non connecté** (`--schematic-parity`).
- **4 axes indépendants** (`trivkins coordinates=XYZY` : Joint 0 = `X`, Joint 1 = `Y1`, Joint 2 = `Z`, Joint 3 = `Y2`) via buffers 3,3 V → 5 V `SN74HCT245N` (`U2`/`U3`), avec **4 signaux `ENABLE` séparés** et pull-up `10 kΩ` vers `+3V3` :
  - `X` : `STEP=PA0`, `DIR=PA4`, `ENA=PE1` (`R11` → `U3.2`)
  - `Y1` : `STEP=PA1`, `DIR=PA5`, `ENA=PB7` (`R49` → `U3.3`)
  - `Z` : `STEP=PA2`, `DIR=PA6`, `ENA=PA15` (`R50` + `TP5` → `U3.4`)
  - `Y2` : `STEP=PA3`, `DIR=PA7`, `ENA=PC7` (`R51` → `U3.5`)

---

## Environnements PlatformIO (SPI2 W5500)

| Environnement | Usage | Brochage SPI2 W5500 |
| :--- | :--- | :--- |
| **`WeAct_H743_ETH`** | Carte Breakout PCB v3.4 (socket `J8`) | `SCK=PB10`, `MISO=PC2`, `MOSI=PC3`, `CS=PB5`, `RST=PD8`, `INT=PD0` |
| **`WeAct_H743_ETH_TestBench`** | Banc de test sur table (câblage direct) | `SCK=PB13`, `MISO=PB14`, `MOSI=PB15`, `CS=PB12`, `RST=PB1`, `INT=PB0` |

---

## Réseau & démarrage rapide LinuxCNC

- **Réseau Ethernet W5500** : IP carte `10.10.10.10/24` (PC recommandé : `10.10.10.2/24`), protocole temps réel UDP port **`27181`**, téléversement de configuration TFTP port **`69`**.
- **Compiler / flasher le firmware** :
  ```bash
  cd firmware/Remora-STM32H7xx-PIO
  pio run -e WeAct_H743_ETH
  # ou pour le banc sur table :
  pio run -e WeAct_H743_ETH_TestBench -t upload
  ```
- **Téléverser la configuration Remora (script autonome sans dépendance externe)** :
  ```bash
  cd firmware/Remora-STM32H7xx-PIO/LinuxCNC/Remora-ETH
  python3 upload_config.py config.txt 10.10.10.10
  # ou sur banc sans PCB :
  python3 upload_config.py config_testbench.txt 10.10.10.10
  ```
- **Compiler le composant HAL (compatible GCC 14 / LinuxCNC 2.9) et lancer LinuxCNC** :
  ```bash
  cd firmware/Remora-STM32H7xx-PIO/LinuxCNC/Remora-ETH
  sudo halcompile --install remora-eth-3.0.c
  linuxcnc cnc_breakout_h743.ini
  ```

---

## Crédits & Projets utilisés

Ce projet s'appuie sur les travaux open-source suivants :

| Projet | Lien | Utilisation dans ce dépôt | Licence |
| :--- | :--- | :--- | :--- |
| **Remora-STM32H7xx-PIO** (Scott Alford / Remora CNC) | https://github.com/scottalford75/Remora-STM32H7xx-PIO | Base du firmware PlatformIO STM32H7xx et intégration LinuxCNC (`remora-core`, protocole UDP/TFTP) | GPL-3.0 |
| **WIZnet ioLibrary_Driver** | https://github.com/Wiznet/ioLibrary_Driver | Pilote matériel SPI du contrôleur Ethernet **W5500** (`lib/W5500_Networking/ioLibrary_Driver/`) | MIT / BSD |
| **WeActStudio MiniSTM32H7xx** | https://github.com/WeActStudio/MiniSTM32H7xx | Documentation matérielle, brochage et références de la carte **WeAct MiniSTM32H743VIT6** | Open-source (WeAct Studio) |

### Modifications apportées par rapport aux dépôts d'origine
- Adaptation matérielle pour la carte **WeAct Studio MiniSTM32H743VIT6** (HSE 25 MHz, USB CDC, bus SPI2 W5500 à 18,75 MHz) avec deux cibles PlatformIO (`WeAct_H743_ETH` et `WeAct_H743_ETH_TestBench`).
- Conception complète de la carte Breakout CNC v3.4 sous KiCad (`hardware_Kicad/` + dossier `fab_diy_v3.4/`) avec 4 signaux `ENABLE` séparés (`PE1`, `PB7`, `PA15`, `PC7`).
- Adaptation du composant LinuxCNC `remora-eth-3.0.c` pour GCC 14 / LinuxCNC 2.9 et script TFTP autonome `upload_config.py`.
