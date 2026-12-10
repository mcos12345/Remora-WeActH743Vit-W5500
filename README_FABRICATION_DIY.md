# Dossier de Fabrication DIY — CNC Breakout WeAct STM32H743 v3.4 (LinuxCNC + Remora + W5500)

Ce dossier contient l'ensemble complet des fichiers de fabrication (Gerber/Excellon, typons PDF/SVG échelle **1:1**, nomenclature BOM, positions et rapports de validation) prêts pour **gravure DIY double face** (transfert toner, insolation UV, ou fraisage CNC) ou **commande usine** (JLCPCB / PCBWay).

---

## 1. Caractéristiques techniques vérifiées (PCB v3.4 finalisé)

| Paramètre | Valeur mesurée / appliquée |
| :--- | :--- |
| **Dimensions hors-tout** | **200,0 × 148,0 mm** (coins arrondis R = 3 mm, 4 trous de fixation M4 Ø 4,3 mm) |
| **Couches cuivre** | Double face (**`F.Cu`** + **`B.Cu`**) avec plans de masse **`GND`** sur les deux faces |
| **Largeur minimale des pistes** | **0,60 mm** (signaux : `602` segments à `0,60 mm`, dont `557` ramenés de `0,80 mm`) · **0,80 mm** (`+5V` : `9` segments) · **1,00 mm** (alimentations & ponts `GND` : `126` segments à `1,00 mm`) |
| **Total segments de pistes** | **737 segments** (`349` sur `F.Cu`, `388` sur `B.Cu`) |
| **Clairance minimale** | **0,35 mm** (signal ↔ signal) · **1,00 mm** (`GND` ↔ tout autre net) · **0,80 mm** du bord |
| **Vias traversants** | **76 vias** au total (`58` vias `Ø 1,60 / 0,80 mm` + `18` vias `GND Ø 1,80 / 0,80 mm`, anneau cuivre `≥ 0,40 mm`) |
| **Empreintes / Composants** | **103 empreintes** (`99` composants traversants THT + `4` trous M4 `H1..H4`) |
| **Validation KiCad DRC** | **0 erreur DRC**, **0 élément non connecté**, **0 warning sérigraphie** (`fab_diy_v3.4/drc_v3.4.json`) |
| **Validation KiCad ERC** | **0 erreur**, **0 warning** (`fab_diy_v3.4/erc_v3.4.json`) |

---

## 2. Contenu du dossier `fab_diy_v3.4/`

- **`cnc_breakout_h743_v3.4_gerbers.zip`** & **`gerbers/`** : fichiers Gerber RS-274X (`F.Cu`, `B.Cu`, `F.Mask`, `B.Mask`, `F.Silkscreen`, `B.Silkscreen`, `Edge.Cuts`) + perçage Excellon (`.drl`) + carte de perçage PDF.
- **`diy_1to1/`** (impression échelle **100 % / Taille réelle** sur **A4 paysage** `297 × 210 mm`, *ne pas ajuster à la page* — les 6 PDF sont centrés exactement au milieu de la page avec marges de `~48,5 mm` gauche/droite et `~31,0 mm` haut/bas pour le PCB `200 × 148 mm`) :
  - `F_Cu_1to1_normal.pdf` / `F_Cu_1to1_miroir.pdf` : typon face dessus (`F.Cu`)
  - `B_Cu_1to1_normal.pdf` / `B_Cu_1to1_miroir.pdf` : typon face dessous (`B.Cu`)
  - `Implantation_Top_1to1.pdf` : plan d'implantation sérigraphie + contours composants
  - `Plan_Percage_1to1.pdf` : carte des perçages et légende des diamètres
  - `F_Cu.svg` / `B_Cu.svg` : exports vectoriels (CNC / FlatCAM / gravure laser)
- **`bom_v3.4.csv`** : nomenclature complète des composants (`99` composants, incluant les `4` pull-ups `10 kΩ` `R11`, `R49`, `R50`, `R51` des 4 signaux `ENABLE` séparés).
- **`positions_v3.4.csv`** : coordonnées X/Y/rotation de chaque composant.
- **`drc_v3.4.json`** & **`erc_v3.4.json`** : rapports de validation électrique et physique.

---

## 3. Tableau des forets de perçage (Excellon `.drl`)

| Foret KiCad | Regroupement pratique DIY | Usage principal |
| :---: | :---: | :--- |
| `0,70 mm` | **0,80 mm** | Points de test `TP1..TP7` |
| `0,78 – 0,82 mm` | **0,80 mm** (ou **0,95 – 1,00 mm***) | **76 vias**, résistances (`R11`, `R49`, `R50`, `R51` incluses), condensateurs, `U2/U3/U4` (`0,80 mm`) ; `U1`, `J8`, `J17` (`0,82 mm` dans Excellon*) |
| `1,01 – 1,10 mm` | **1,00 – 1,10 mm** | Fusible `F1`, diode `D4` (`1N5819`), `D1/D2` |
| `1,20 – 1,30 mm` | **1,20 – 1,30 mm** | Diodes TVS `D3`/`D5` (`P6KE15A`), borniers Phoenix `5,08 mm` (`J1..J7`, `J9..J11`, `J16`, `J18`) |
| `4,30 mm` | **4,30 – 4,50 mm** | 4 trous de fixation `M4` (`H1..H4`) |

> \* **Note perçage DIY (`U1`, `J8`, `J17`)** : les pastilles KiCad de `U1`, `J8` et `J17` sont générées à `0,82 mm` (adapté aux **barrettes tulipe rondes**). Si vous soudez des connecteurs femelles standard à **broches carrées `0,64 × 0,64 mm`** (diagonale `0,90 mm`), percez plutôt à **0,95 – 1,00 mm**.

---

## 4. Guide rapide de gravure et d'assemblage DIY

1. **Impression 1:1** : imprimer à **100 % exact** (vérifier au réglet que le contour `Edge.Cuts` mesure bien **200,0 × 148,0 mm**).
   - *Transfert toner sur cuivre* : utiliser **`F_Cu_1to1_miroir.pdf`** sur la face `Top` et **`B_Cu_1to1_normal.pdf`** sur la face `Bottom` (ou inversement selon votre méthode d'insolation film UV : face encrée contre le cuivre).
2. **Alignement des deux faces** : percer d'abord les 4 trous de coin `H1..H4` ou 2 pastilles diagonales comme repères d'alignement avant gravure ou avant transfert de la seconde face.
3. **Rivetage / soudure des 76 vias** : insérer des rivets cuivre `Ø 0,8 mm` ou du fil de cuivre étamé `Ø 0,5–0,6 mm` (chutes de pattes de résistances) et **souder proprement des deux côtés (`F.Cu` et `B.Cu`)**.
4. **Soudure des composants traversants** :
   - En gravure DIY sans trous métallisés, **souder des deux côtés** les pattes des embases (`U1`, `J8`, `J17`) et des borniers si des pistes arrivent sur `F.Cu` (ou monter des supports tulipe / barrettes femelles surélevées de 1–2 mm pour accéder aux soudures côté `F.Cu`).
   - Respecter la polarité des condensateurs `C6` (`1 µF`), `C15`, `C16` (`100 µF`), `C17` (`10 µF`), des LEDs `D1`/`D2` et des diodes `D3`/`D4`/`D5`.
5. **Contrôle multimètre AVANT d'enficher WeAct H743 (`U1`) et W5500 (`J8`)** :
   - Vérifier l'absence de court-circuit entre `+5V`/`GND`, `+3V3`/`GND`, `+12V`/`GND` et entre `+5V`/`+3V3`.
   - Mettre sous tension (`J1` `+5V`, `J2` `+3V3` et `+12V` uniquement ; `D3` TVS `P6KE15A` écrête au-dessus de ~15 V sur l'entrée de `J2`, **ne pas alimenter `J2.3` en 24 VDC**, utiliser impérativement **12 VDC**).
   - Vérifier les tensions sur `TP1` (`+5V`), `TP2` (`+3.3V`), `TP3` (`+12V`) par rapport à `TP4` (`GND`), ainsi que `D1` (verte 3,3 V) et `D2` (rouge 5 V).

---

## 5. Notes techniques & sécurité matérielle (recommandations optionnelles de câblage)

Les schémas et la BOM (`99` composants) intègrent la séparation des 4 signaux `ENABLE` (`X=PE1`, `Y1=PB7`, `Z=PA15`, `Y2=PC7`) via `U3` (`A0..A3`) avec pull-up individuels `10 kΩ` (`R11`, `R49`, `R50`, `R51`) vers `+3V3`. Pour une mise en service optimale :
- **Entrées opto-isolées (`J9`/`J10`)** : retirer les 8 cavaliers rouges sur le module externe `8× PC817C`, et ponter ses 8 bornes `GND` de sortie vers `J16.3`/`J16.4` (`GND`).
- **Arrêt d'urgence `E-Stop` (`J18`)** : `J18` est câblé en parallèle directe sur `PE9` (`E_STOP_MCU`) en aval du filtre `R19`/`C12` de `J10.2`. Utiliser un câble court et blindé pour un bouton NC sur `J18`, ou raccorder le bouton NC via le canal opto-isolé `J10.2` (plus robuste en milieu industriel bruité).
- **Rail `+3V3` externe (`J2.1`)** : `U1.1` et `U1.42` (`3V3` interne WeAct) sont laissés NC ; veiller à alimenter `+5V` (`J1`) et `+3V3` (`J2.1`) simultanément.
- **Sorties auxiliaires `J7` (`PC4`, `PB0`, `PE7`) et PWM broche (`PA8`)** : au tout début du reset STM32 (quelques millisecondes avant l'initialisation des broches), les sorties GPIO sont en haute impédance. Alimenter les drivers/VFD via un relais de sécurité asservi ou vérifier l'état de repos avant d'armer la broche.

---

## 6. Cohérence Firmware & LinuxCNC (`firmware/Remora-STM32H7xx-PIO/`)

- **Environnement PlatformIO** : `WeAct_H743_ETH` (`pio run -e WeAct_H743_ETH` — compilé avec succès).
- **Bus SPI2 W5500** : `PC3` (MOSI), `PC2` (MISO), `PB10` (SCK), `PB5` (CS), `PD8` (RST), `PD0` (INT), optimisé à **18,75 MHz** (`SPI_BAUDRATEPRESCALER_8`) dans `Src/remora-hal/STM32H7_EthComms.cpp`.
- **LinuxCNC** (`LinuxCNC/Remora-ETH/`) :
  - `cnc_breakout_h743.ini` configuré avec **`KINEMATICS = trivkins coordinates=XYZY kinstype=BOTH`** (correspondant exactement au brochage `Joint 0=X PA0/PA4`, `Joint 1=Y1 PA1/PA5`, `Joint 2=Z PA2/PA6`, `Joint 3=Y2 PA3/PA7`).
  - `config.txt` validé (`17` modules, `IP = 10.10.10.10`, port UDP `27181`, TFTP port `69`).
