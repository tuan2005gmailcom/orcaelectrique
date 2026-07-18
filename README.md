# ORCA Electric

**ORCA Electric** est un prototype académique de propulsion et de direction télécommandées pour une structure aquatique en forme d’orque. Le système reçoit les commandes d’une radiocommande ExpressLRS, les traite sur un ESP32-C6, pilote un moteur brushless 48 V et commande un vérin électrique pour la direction.

**Technologies principales :** ESP32-C6 · Arduino/C++ · ExpressLRS · CRSF · UART · SPI · I²C · MCP4921 · PCF8574 · Autodesk EAGLE

> **Sécurité :** ce dépôt décrit un prototype pédagogique testé sur banc. Il ne constitue pas un système certifié pour transporter ou tracter des personnes. Une utilisation réelle exige des validations électrique, mécanique, radio, logicielle, d’étanchéité et réglementaire, ainsi qu’une coupure de puissance matérielle indépendante du logiciel.

## Sommaire

- [Contexte et partenaires](#contexte-et-partenaires)
- [Cahier des charges](#cahier-des-charges)
- [Construction et modélisation de l’orque](#construction-et-modélisation-de-lorque)
- [Architecture du système](#architecture-du-système)
- [Matériel utilisé](#matériel-utilisé)
- [Câblage du contrôleur moteur](#câblage-du-contrôleur-moteur)
- [Communication ExpressLRS et CRSF](#communication-expresslrs-et-crsf)
- [Fonctionnement du firmware](#fonctionnement-du-firmware)
- [Affectation de la radiocommande](#affectation-de-la-radiocommande)
- [Commande des sorties](#commande-des-sorties)
- [Carte électronique et alimentation](#carte-électronique-et-alimentation)
- [Structure du dépôt](#structure-du-dépôt)
- [Installation et calibration](#installation-et-calibration)
- [Tests et validation](#tests-et-validation)
- [Contribution et organisation du projet](#contribution-et-organisation-du-projet)
- [Points à vérifier et améliorations](#points-à-vérifier-et-améliorations)

## Contexte et partenaires

Le projet a été développé dans le cadre du **BTS CIEL, option B Électronique et Réseaux, session 2025**, au **Groupe Scolaire La Croix Rouge La Salle à Brest**.

Il s’inscrit dans une coopération avec :

- le **chantier naval Thanh Tu**, à Bà Rịa–Vũng Tàu au Vietnam ;
- l’**Université Industrielle de Hô Chi Minh-Ville** ;
- le lycée **La Croix Rouge La Salle** pour la partie télécommande, électronique et logiciel embarqué.

L’objectif est d’étudier la faisabilité d’un système de traction aquatique entièrement électrique. L’orque en composite, d’environ **50 kg**, doit tracter une petite embarcation pouvant accueillir jusqu’à deux personnes. L’utilisateur installé dans le bateau pilote l’orque à distance.

Ce dépôt se concentre sur la partie **électronique et embarquée** : réception radio, propulsion, changement de sens, sélection de vitesse, arrêt de sécurité, direction et cartes électroniques.

## Cahier des charges

| Exigence                | Objectif du projet                                                   |
| ----------------------- | -------------------------------------------------------------------- |
| Propulsion              | Commander un moteur brushless d’au moins**1500 W**            |
| Déplacement            | Marche avant et marche arrière                                      |
| Vitesse                 | Accélération progressive et plusieurs niveaux de vitesse           |
| Freinage                | Commande de freinage ou d’arrêt de sécurité                      |
| Direction               | Tourner à gauche et à droite avec un vérin électrique            |
| Portée radio           | Au moins**50 m**                                               |
| Autonomie               | Au moins**1 heure**                                            |
| Charge tractée         | Embarcation prévue pour deux personnes                              |
| Alimentation            | Batterie lithium**48 V** avec BMS intégré                    |
| Actionneur de direction | Vérin électrique 12 V, course annoncée d’environ**300 mm** |

Le cahier des charges demandait un moteur d’au moins 1500 W. La configuration documentée dans ce dépôt utilise un kit VEVOR annoncé à **48 V et 1800 W**.

## Construction et modélisation de l’orque

La partie mécanique a été étudiée et construite avec les partenaires vietnamiens. Les images ci-dessous montrent l’évolution entre la fabrication de la coque et la modélisation d’intégration.

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/project/orca-under-construction.png" alt="Orque en composite pendant sa construction" width="430"><br>
      <strong>Orque en cours de construction</strong><br>
      <sub>Coque en composite réalisée au chantier naval partenaire.</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/project/orca-3d-model.png" alt="Modélisation 3D de l’orque et de son système de propulsion" width="430"><br>
      <strong>Modélisation 3D</strong><br>
      <sub>Étude de l’implantation interne et de la propulsion.</sub>
    </td>
  </tr>
</table>

## Architecture du système

Le chemin principal de la commande est le suivant :

```text
Radiocommande BetaFPV LiteRadio 3
                │
                │ ExpressLRS 2,4 GHz
                ▼
       Récepteur ELRS Nano
                │
                │ CRSF / UART
                ▼
            ESP32-C6
             ├── SPI ──> MCP4921 ──> MCP6V01 ──> Entrée accélérateur
             │                                      du contrôleur moteur
             │
             └── I²C ──> PCF8574 ──> Relais :
                                      mise en marche, frein,
                                      marche arrière, vitesses et vérin
```

L’ESP32-C6 centralise les informations radio et répartit les commandes vers deux sous-systèmes :

- la **propulsion**, pilotée par une tension analogique et plusieurs contacts de relais ;
- la **direction**, pilotée par deux relais commandant le déplacement du vérin.

![Diagramme des blocs internes](assets/system-design/internal-block-diagram.png)

Autres diagrammes disponibles :

- [Diagramme des exigences](assets/system-design/requirements-diagram.png)
- [Diagramme des cas d’utilisation](assets/system-design/use-case-diagram.jpg)
- [Diagramme de définition des blocs](assets/system-design/block-definition-diagram.png)

## Matériel utilisé

| Élément                                     | Rôle dans le système                                                      |
| --------------------------------------------- | --------------------------------------------------------------------------- |
| **XIAO ESP32-C6**                       | Traitement des commandes et communications UART, SPI et I²C                |
| **BetaFPV LiteRadio 3**                 | Radiocommande utilisée par l’opérateur                                   |
| **Récepteur ExpressLRS Nano 2,4 GHz**  | Réception radio et transmission des canaux en CRSF                         |
| **Moteur brushless VEVOR 48 V, 1800 W** | Propulsion principale                                                       |
| **Contrôleur brushless**               | Commande électrique du moteur, sens, frein et sélection de vitesse        |
| **Batterie lithium 48 V avec BMS**      | Source d’énergie principale                                               |
| **MCP4921**                             | DAC 12 bits pour générer la consigne analogique d’accélération         |
| **MCP6V01**                             | Adaptation et amplification de la tension issue du DAC                      |
| **PCF8574 / PCF8574A**                  | Extension de huit sorties numériques par I²C                              |
| **Relais**                              | Création des contacts secs attendus par le contrôleur moteur et le vérin |
| **Vérin électrique 12 V**             | Orientation mécanique de l’orque                                          |
| **Carte conçue sous EAGLE**            | Intégration des interfaces, relais et alimentations                        |

### Aperçu des composants réels

<table>
  <tr>
    <td align="center" width="33%">
      <img src="assets/components/brushless-motor-vevor.png" alt="Moteur brushless VEVOR 48 V" width="220"><br>
      <strong>Moteur brushless VEVOR</strong><br>
      <sub>Propulsion principale, 48 V et 1800 W dans la configuration du projet.</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/components/linear-actuator.png" alt="Vérin électrique de direction" width="220"><br>
      <strong>Vérin électrique</strong><br>
      <sub>Commande de l’orientation à gauche et à droite.</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/components/lithium-battery-48v.png" alt="Batterie lithium 48 V" width="220"><br>
      <strong>Batterie lithium 48 V</strong><br>
      <sub>Alimentation principale avec système de gestion de batterie.</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="33%">
      <img src="assets/components/betafpv-literadio-3.png" alt="Radiocommande BetaFPV LiteRadio 3" width="220"><br>
      <strong>BetaFPV LiteRadio 3</strong><br>
      <sub>Interface de pilotage utilisée par l’opérateur.</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/components/expresslrs-nano-receiver.png" alt="Récepteur ExpressLRS Nano" width="220"><br>
      <strong>Récepteur ExpressLRS Nano</strong><br>
      <sub>Réception radio et sortie CRSF vers l’ESP32-C6.</sub>
    </td>
    <td align="center" width="33%">
      <img src="assets/components/control-board-prototype.png" alt="Carte électronique ORCA Electric assemblée" width="220"><br>
      <strong>Carte ORCA assemblée</strong><br>
      <sub>Prototype intégrant le microcontrôleur, les interfaces et les relais.</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="assets/components/mcp4921-dac.png" alt="Convertisseur numérique analogique MCP4921" width="180"><br>
      <strong>MCP4921</strong><br>
      <sub>Conversion de la consigne numérique en tension analogique.</sub>
    </td>
    <td align="center" width="50%" colspan="2">
      <img src="assets/components/mcp6v01-op-amp.png" alt="Amplificateur opérationnel MCP6V01" width="150"><br>
      <strong>MCP6V01</strong><br>
      <sub>Adaptation de la plage de tension pour l’entrée accélérateur.</sub>
    </td>
  </tr>
</table>

> Les visuels commerciaux proviennent des documents de travail du projet. Pour une publication publique définitive, des photographies personnelles du matériel sont préférables lorsqu’elles sont disponibles.

Caractéristiques annoncées pour le moteur utilisé :

- tension d’entrée : **48 V continu** ;
- puissance nominale : **1800 W** ;
- courant nominal : **34 A** ;
- courant maximal : **37,5 A** ;
- vitesse maximale : **4500 tr/min**.

## Câblage du contrôleur moteur

Le contrôleur du kit moteur dispose de plusieurs connecteurs de commande à faible courant. La carte ORCA reproduit les actions des interrupteurs d’origine au moyen de relais.

> **Attention :** les couleurs indiquées correspondent au contrôleur étudié. Elles doivent être vérifiées sur le matériel réel avant tout branchement. Les entrées de commande ne doivent jamais être reliées directement aux GPIO de l’ESP32. Utiliser des contacts secs, une isolation adaptée et une masse commune uniquement lorsque le schéma du contrôleur l’autorise.

### Tableau de correspondance

| Fonction                             | Fils du contrôleur                              | Action électrique                                                              | Raccordement au relais                                               | Sortie utilisée dans le firmware                    |
| ------------------------------------ | ------------------------------------------------ | ------------------------------------------------------------------------------- | -------------------------------------------------------------------- | ---------------------------------------------------- |
| **Mise en marche / Keyswitch** | Rouge`P+` et orange `VCC`                    | Relier le positif batterie à l’entrée d’alimentation logique du contrôleur | Rouge sur`COM`, orange sur `NO`                                  | Bit 0 du PCF8574                                     |
| **Frein bas niveau**           | Violet`Brake` et noir `GND`                  | Mettre le fil violet à la masse                                                | Violet sur`COM`, noir sur `NO`                                   | Bit 4, associé à l’arrêt d’urgence dans le code |
| **Marche arrière**            | Marron`Reverse` et noir `GND`                | Mettre le fil marron à la masse                                                | Marron sur`COM`, noir sur `NO`                                   | Bit 3                                                |
| **Vitesse moyenne K1**         | Bleu`K1` et noir `GND`                       | Mettre le fil bleu à la masse                                                  | Bleu sur`COM`, noir sur `NO`                                     | Relais associé au bit 1 à vérifier                |
| **Vitesse faible K2**          | Jaune`K2` et noir `GND`                      | Mettre le fil jaune à la masse                                                 | Jaune sur`COM`, noir sur `NO`                                    | Bit 2                                                |
| **Accélérateur**             | Rouge`+4,3 V`, noir `GND`, marron `Signal` | Appliquer une tension analogique sur le fil signal                              | Sortie analogique adaptée vers le marron, masse commune sur le noir | MCP4921 piloté en SPI                               |

### Frein et marche arrière

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/wiring/motor-brake.png" alt="Connecteur de frein du contrôleur moteur" width="390"><br>
      <strong>Frein bas niveau</strong><br>
      <sub>Le contact relie le fil violet au fil noir.</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/wiring/motor-reverse.png" alt="Connecteur de marche arrière du contrôleur moteur" width="390"><br>
      <strong>Marche arrière</strong><br>
      <sub>Le contact relie le fil marron au fil noir.</sub>
    </td>
  </tr>
</table>

### Sélection des trois vitesses

![Câblage des trois niveaux de vitesse](assets/wiring/motor-speed-modes.png)

D’après le relevé du contrôleur :

| État de K1 et K2            | Vitesse physique attendue             |
| ---------------------------- | ------------------------------------- |
| Bleu K1 relié au GND        | Vitesse**moyenne**              |
| Jaune K2 relié au GND       | Vitesse**faible**               |
| Aucun des deux relié au GND | Vitesse**élevée** par défaut |

> **Point important :** le firmware intégré actuel nomme `Normal` l’état où K1 et K2 sont ouverts et `Max` l’état où le relais du bit 1 est actif. Ce comportement semble inverser les modes **Normal** et **Max** par rapport au relevé de câblage ci-dessus. Il faut confirmer le câblage des relais puis corriger la table ou le firmware avant un essai de puissance.

### Accélérateur analogique et mise en marche

<table>
  <tr>
    <td align="center" width="50%">
      <img src="assets/wiring/motor-throttle.png" alt="Connecteur accélérateur du contrôleur moteur" width="390"><br>
      <strong>Accélérateur</strong><br>
      <sub>Rouge : référence +4,3 V ; noir : masse ; marron : signal.</sub>
    </td>
    <td align="center" width="50%">
      <img src="assets/wiring/motor-keyswitch.png" alt="Connecteur keyswitch du contrôleur moteur" width="390"><br>
      <strong>Keyswitch</strong><br>
      <sub>Le relais relie le fil rouge P+ au fil orange VCC.</sub>
    </td>
  </tr>
</table>

Le DAC et l’amplificateur doivent uniquement produire la consigne sur le fil **signal** de l’accélérateur. La référence `+4,3 V` fournie par le contrôleur ne doit pas être court-circuitée ni injectée dans l’ESP32.

## Communication ExpressLRS et CRSF

### Liaison radio et liaison filaire

ExpressLRS assure la liaison radio 2,4 GHz entre la LiteRadio 3 et le récepteur Nano. Le récepteur transmet ensuite les commandes à l’ESP32 au format **CRSF** sur une liaison UART.

Dans ce projet, le CRSF est utilisé en **full duplex** :

- un fil `TX` et un fil `RX` ;
- polarité UART normale ;
- format `8N1` ;
- aucun contrôle de flux matériel `RTS/CTS` ;
- possibilité de transmettre simultanément les commandes et la télémétrie.

Pour une utilisation uniquement descendante, le `TX` du récepteur vers le `RX` de l’ESP32 suffit à recevoir les canaux. La connexion inverse est nécessaire lorsque l’ESP32 doit renvoyer de la télémétrie.

### Vitesse série utilisée

Le port USB de diagnostic du programme est initialisé à **115200 bauds**. La liaison CRSF n’utilise pas cette valeur directement : le firmware appelle la constante `CRSF_BAUDRATE` fournie par la bibliothèque `AlfredoCRSF`. La capture réalisée à l’oscilloscope indique une analyse UART à **420000 bauds**, valeur couramment utilisée par CRSF.

![Capture CRSF à l’oscilloscope](assets/protocols/crsf-oscilloscope.png)

### Format simplifié d’une trame

```text
[adresse / synchronisation] [longueur] [type] [payload] [CRC8]
```

| Champ                     |              Taille | Description                                                                                               |
| ------------------------- | ------------------: | --------------------------------------------------------------------------------------------------------- |
| Adresse / synchronisation |             1 octet | Identifie la destination ou le début de la trame ;`0xC8` est couramment associé au contrôleur de vol |
| Longueur                  |             1 octet | Nombre d’octets qui suivent : type, payload et CRC                                                       |
| Type                      |             1 octet | Nature des données transportées                                                                         |
| Payload                   | Jusqu’à 60 octets | Données utiles                                                                                           |
| CRC8                      |             1 octet | Contrôle d’intégrité, polynôme`0xD5`, calculé du type jusqu’à la fin du payload                 |

La taille totale maximale documentée est de **64 octets**.

### Types de trames utiles

|     Type | Nom                   | Utilisation                                                                         |
| -------: | --------------------- | ----------------------------------------------------------------------------------- |
| `0x16` | Canaux RC compressés | Jusqu’à 16 canaux, codés sur 11 bits et compactés dans le payload               |
| `0x14` | Link Statistics       | RSSI, qualité de liaison, SNR, puissance RF et statistiques montantes/descendantes |
| `0x08` | Battery Sensor        | Tension, courant, capacité consommée et pourcentage restant                       |
| `0x02` | GPS                   | Latitude, longitude, vitesse, cap et altitude                                       |
| `0x29` | Device Information    | Nom du périphérique, version du firmware et révision matérielle                 |

### Adresses CRSF utiles

Les valeurs suivantes sont des **adresses de périphériques CRSF**, et non des adresses I²C :

|  Adresse | Périphérique                                    |
| -------: | ------------------------------------------------- |
| `0x00` | Diffusion générale                              |
| `0xC8` | Contrôleur de vol / contrôleur principal        |
| `0xEA` | Radiocommande ou handset EdgeTX                   |
| `0xEC` | Récepteur CRSF / ExpressLRS                      |
| `0xEE` | Module émetteur CRSF                             |
| `0xEF` | Adresse non standard utilisée par ExpressLRS Lua |

Broches UART utilisées dans le programme :

| Signal | GPIO ESP32-C6 |
| ------ | ------------: |
| RX     |            17 |
| TX     |            16 |

![Illustration du protocole CRSF](assets/protocols/crsf.png)

## Fonctionnement du firmware

Le programme intégré principal se trouve ici :

[`firmware/orca-controller/orca-controller.ino`](firmware/orca-controller/orca-controller.ino)

Il utilise une machine à états :

```text
INIT
  ↓
Vérification du PCF8574
  ↓
Lecture des canaux CRSF
  ↓
Vérification de la mise en marche
  ↓
Gestion de l’arrêt d’urgence
  ↓
Gestion avant / arrière et temporisation
  ↓
Sélection du mode de vitesse
  ↓
Commande de la direction
  ↓
Mise à jour des sorties du PCF8574
```

### Initialisation

Au démarrage, le programme configure :

- le port série de diagnostic à **115200 bauds** ;
- l’UART CRSF avec `CRSF_BAUDRATE` ;
- le bus I²C destiné au PCF8574 ;
- le bus SPI destiné au MCP4921.

### Réception des commandes

La bibliothèque `AlfredoCRSF` décode les trames du récepteur ExpressLRS. Les valeurs des canaux sont généralement comprises entre environ **1000 et 2000**.

### Génération de la consigne d’accélération

Le canal d’accélération est converti vers la plage 12 bits du MCP4921 :

```text
Canal CRSF : environ 990 à 2011
Valeur DAC : 906 à 3479
```

Pendant les essais :

```text
Sortie DAC : environ 0,72 à 2,78 V
Après adaptation : environ 1,00 à 3,83 V
```

La tension adaptée est envoyée vers le fil marron `Signal` de l’accélérateur du contrôleur moteur.

### Changement de sens

Lors d’un passage avant/arrière ou arrière/avant :

1. la consigne d’accélération est ramenée au minimum ;
2. le relais de sens est modifié ;
3. l’accélération reste bloquée pendant **7 secondes** ;
4. la commande progressive est ensuite rétablie.

Cette temporisation limite le risque d’une inversion brutale pendant que le moteur tourne encore.

### Direction

Le canal de direction commande deux sorties :

- valeur supérieure à `1600` : déplacement du vérin dans un sens ;
- valeur inférieure à `1200` : déplacement dans l’autre sens ;
- entre les deux seuils : les deux relais sont désactivés.

## Affectation de la radiocommande

|  Canal CRSF | Fonction                  | Valeurs utilisées dans le code                                        |
| ----------: | ------------------------- | ---------------------------------------------------------------------- |
| **1** | Direction                 | `< 1200`, zone neutre, `> 1600`                                    |
| **3** | Accélération            | Environ`990` à `2011`                                             |
| **5** | Mise en marche            | `1000` = arrêt, `2000` = marche                                   |
| **6** | Mode de vitesse           | `1000` = Éco, `1503` = Normal, `2000` = Max dans le code actuel |
| **7** | Marche arrière           | `≤ 1000` = avant, `> 1000` = arrière                             |
| **8** | Arrêt d’urgence / frein | `2000` = activation                                                  |

Ces seuils doivent être recalibrés si la radiocommande, les mixages ou la configuration ExpressLRS changent. Il est préférable d’utiliser des plages avec tolérance plutôt que des comparaisons exactes à `1000`, `1503` ou `2000`.

## Commande des sorties

Le programme construit un octet `relayState`, puis l’envoie au PCF8574 à l’adresse I²C `0x38`.

| Bit PCF8574 |         Masque | Fonction dans le programme                                         |
| ----------: | -------------: | ------------------------------------------------------------------ |
| **0** | `0b00000001` | Mise en marche générale / keyswitch                              |
| **1** | `0b00000010` | Relais K1 de sélection de vitesse, nommé Max dans le code actuel |
| **2** | `0b00000100` | Relais K2, mode Éco / vitesse faible                              |
| **3** | `0b00001000` | Marche arrière                                                    |
| **4** | `0b00010000` | Frein ou arrêt d’urgence                                         |
| **5** | `0b00100000` | Vérin dans un sens                                                |
| **6** | `0b01000000` | Vérin dans l’autre sens                                          |
| **7** | `0b10000000` | Non utilisé dans le programme actuel                              |

Le niveau logique réellement actif dépend de l’étage de commande et du câblage des relais. Il faut vérifier chaque sortie hors puissance avant de connecter le moteur et le vérin.

### SPI vers le MCP4921

Le DAC reçoit une commande 16 bits contenant les bits de configuration et la valeur 12 bits.

| Signal SPI | GPIO ESP32-C6 |
| ---------- | ------------: |
| MOSI       |            18 |
| SCK        |            19 |
| CS         |             0 |
| MISO       |  Non utilisé |

![Illustration SPI](assets/protocols/spi.png)

### I²C vers le PCF8574

Le PCF8574 est configuré à l’adresse :

```text
0x38
```

Le programme vérifie sa présence avant d’envoyer l’état des relais.

![Illustration I²C](assets/protocols/i2c.png)

## Carte électronique et alimentation

Le système utilise une batterie principale de **48 V**. La carte d’alimentation comporte deux branches identifiées **24 V** et **5 V** pour les relais, les actionneurs et l’électronique de commande.

![Schéma d’alimentation](assets/hardware/power-supply-schematic.png)

> **À vérifier avant fabrication :** la référence exacte des régulateurs, leur tension de sortie réellement configurée, le courant maximal, la dissipation thermique, le dimensionnement des inductances et diodes, la section des pistes, la protection par fusibles, les surtensions du moteur et la séparation entre puissance 48 V et logique basse tension.

### Carte électronique assemblée

<p align="center">
  <img src="assets/components/control-board-prototype.png" alt="Prototype de la carte ORCA Electric" width="560">
</p>

La carte centralise l’ESP32-C6, les interfaces UART/SPI/I²C, les circuits d’adaptation et les relais. Les borniers assurent la connexion au contrôleur moteur, au vérin et aux alimentations.

### Schéma de la carte de commande

La carte de commande est divisée en deux parties complémentaires : la partie logique, chargée du traitement des commandes, et la partie puissance, chargée de piloter les relais du moteur et du gouvernail.

#### Partie logique et génération de la consigne moteur

Cette première partie regroupe l’ESP32-C6, le récepteur ExpressLRS, le DAC MCP4921, l’amplificateur MCP6V01 et l’expandeur d’entrées-sorties PCF8574.

![Partie logique de la carte de commande](assets/hardware/controller-board_1.png)

L’ESP32-C6 reçoit les commandes de la radiocommande par l’intermédiaire du récepteur ExpressLRS et du protocole CRSF. Il traite ensuite les valeurs des canaux pour commander le moteur et le gouvernail.

Le DAC MCP4921 convertit la consigne numérique de l’ESP32 en une tension analogique. Cette tension est adaptée par l’amplificateur opérationnel MCP6V01 avant d’être envoyée vers l’entrée `ACCELERATOR` du contrôleur moteur.

Le PCF8574 communique avec l’ESP32 par le bus I²C. Il permet de commander plusieurs fonctions supplémentaires sans utiliser directement toutes les broches du microcontrôleur :

- mise en marche du contrôleur ;
- marche arrière ;
- freinage et arrêt ;
- sélection des vitesses ;
- éclairage ;
- signal d’avertissement ;
- direction gauche et droite.

#### Partie puissance et commande des relais

La deuxième partie contient les étages de commande des relais 24 V.

![Partie puissance et relais de la carte](assets/hardware/controller-board_2.png)

Chaque relais est piloté par un transistor MOSFET `2N7000`. L’ESP32 ou le PCF8574 commande la grille du transistor, qui permet ensuite d’alimenter la bobine du relais.

Une diode de roue libre `1N5817` est placée en parallèle avec chaque bobine afin de protéger le transistor contre la surtension générée lors de la coupure du relais.

Les relais assurent les fonctions suivantes :

| Relais   | Fonction                                |
| -------- | --------------------------------------- |
| K1       | Mise en marche du contrôleur moteur    |
| K2       | Marche arrière                         |
| K3       | Arrêt ou freinage                      |
| K4       | Signal d’avertissement                 |
| K5       | Éclairage                              |
| K6 et K7 | Sélection des niveaux de vitesse       |
| K8 et K9 | Commande gauche et droite du gouvernail |

Les relais K8 et K9 permettent d’inverser la polarité appliquée au vérin électrique. Cette inversion commande la sortie ou la rentrée de la tige du vérin et permet de diriger l’orque.

### Fichiers Autodesk EAGLE

#### Carte de commande moteur et gouvernail

- [`orca-control-board.sch`](hardware/eagle/control-board/orca-control-board.sch) : schéma électronique ;
- [`orca-control-board.brd`](hardware/eagle/control-board/orca-control-board.brd) : routage du circuit imprimé ;

#### Carte d’alimentation

- [`orca-power-supply.sch`](hardware/eagle/power-supply/orca-power-supply.sch) : schéma des alimentations.

Les fichiers `.sch` et `.brd` sont les sources essentielles. Les fichiers temporaires et sauvegardes EAGLE ne sont pas inclus.

## Structure du dépôt

```text
ORCA-Electric/
├── README.md
├── .gitignore
│
├── firmware/
│   ├── orca-controller/
│   │   └── orca-controller.ino
│   ├── examples/
│   │   ├── motor-controller/
│   │   │   └── motor-controller.ino
│   │   └── steering-controller/
│   │       └── steering-controller.ino
│   └── tests/
│       └── spi-dac-test/
│           └── spi-dac-test.ino
│
├── hardware/
│   └── eagle/
│       ├── control-board/
│       │   ├── orca-control-board.sch
│       │   ├── orca-control-board.brd
│       │   └── orca-control-board.pro
│       └── power-supply/
│           └── orca-power-supply.sch
│
└── assets/
    ├── components/       # Photos et visuels des composants
    ├── hardware/         # Schémas exportés en image
    ├── project/          # Construction et modélisation de l’orque
    ├── protocols/        # CRSF, SPI, I²C et mesure à l’oscilloscope
    ├── system-design/    # Diagrammes SysML
    └── wiring/           # Brochage du contrôleur moteur
```

Le dépôt ne contient ni présentation PowerPoint ni dossier de documentation séparé. Les informations techniques utiles ont été synthétisées dans ce README.

## Installation et calibration

### Prérequis

- Arduino IDE 2.x ou environnement équivalent ;
- support de cartes ESP32 installé ;
- carte compatible ESP32-C6 ;
- bibliothèque Arduino **AlfredoCRSF** ;
- bibliothèques `Wire` et `SPI`, incluses avec l’environnement ESP32 Arduino.

### Ouverture du programme

1. Cloner ou télécharger le dépôt.
2. Ouvrir :

   ```text
   firmware/orca-controller/orca-controller.ino
   ```
3. Sélectionner la carte ESP32-C6 appropriée.
4. Vérifier toutes les broches selon le schéma et la carte réelle.
5. Compiler et téléverser le programme.
6. Effectuer les premiers essais sans hélice, sans charge mécanique et avec une alimentation limitée en courant.
7. Contrôler les valeurs CRSF et les états des relais avant d’autoriser la puissance moteur.

### Calibration recommandée

1. Afficher les valeurs brutes des canaux CRSF.
2. Noter les minimums, centres et maximums.
3. Remplacer les comparaisons exactes par des plages adaptées.
4. Vérifier la tension de sortie du MCP4921.
5. Vérifier la tension après amplification.
6. Confirmer la plage acceptée par l’entrée accélérateur.
7. Tester séparément le frein, la marche arrière, K1 et K2 avec un multimètre.
8. Vérifier qu’une perte de liaison place toutes les commandes dans un état sûr.

## Tests et validation

Mesures relevées pendant les essais du prototype :

| Test                                     |               Valeur attendue |                           Valeur obtenue | Résultat             |
| ---------------------------------------- | ----------------------------: | ---------------------------------------: | --------------------- |
| Alimentation 3,3 V                       |                         3,3 V |                                   3,29 V | Validé               |
| Alimentation 5 V                         |                           5 V |                                   5,11 V | Validé               |
| Sortie DAC                               |                0,73 à 2,80 V |                           0,72 à 2,78 V | Validé               |
| Entrée accélérateur après adaptation |                1,00 à 3,84 V |                           1,00 à 3,83 V | Validé               |
| Réception des trames CRSF               |            Trames décodables |            Observation UART à 420 kbaud | Validé sur banc      |
| Rotation normale du moteur               |        Fonctionnement attendu |                                       OK | Validé               |
| Inversion du sens                        |        Fonctionnement attendu |                                       OK | Validé               |
| Changement de mode de vitesse            | Variation selon la sélection | OK, correspondance des noms à vérifier | Partiellement validé |
| Arrêt d’urgence / frein                |                Arrêt attendu |                    OK pendant les essais | Validé sur prototype |
| Stabilité de vitesse                    |             Vitesse constante |             Légère variation observée | À améliorer         |

Ces résultats concernent des essais de prototype. Ils ne remplacent pas une qualification en charge, une validation thermique, des essais d’étanchéité ni des essais aquatiques encadrés.

## Contribution et organisation du projet

Le projet a été réparti entre trois étudiants.

### Partie propulsion — Dinh Cong Tuan

- prise en main du cahier des charges et planification individuelle ;
- mise en œuvre de la radiocommande et du récepteur Nano ExpressLRS ;
- observation et décodage des commandes CRSF ;
- essais manuels du contrôleur moteur VEVOR ;
- routage et implantation de la carte électronique ;
- commande de la mise en marche, de l’accélération, du frein, du sens et des vitesses ;
- développement des programmes de test et du firmware intégré ;
- câblage du contrôleur, de la batterie et de la carte ;
- intégration avec les parties direction et alimentation ;
- tests du fonctionnement global sur banc.

### Partie direction — Corentin Le Lagadec

- commande du vérin électrique ;
- gestion gauche, neutre et droite ;
- câblage et essais de l’actionneur ;
- intégration des sorties de direction sur la carte.

### Partie alimentation et supervision — Mathis Bigot

- alimentation de la carte et contrôle des tensions ;
- routage et implantation de la partie alimentation ;
- mesure de la batterie et des rails basse tension ;
- étude d’une communication Bluetooth et d’une interface mobile ;
- intégration et finalisation du prototype.

Le budget annoncé d’environ **40 €** dans le dossier concernait les composants électroniques de la carte et le PCB, et non l’ensemble du moteur, de la batterie, de la radiocommande et du vérin.

## Points à vérifier et améliorations

### Points techniques connus

- Vérifier la correspondance physique **Normal / Max** avec K1 et K2.
- Vérifier si les relais sont actifs à l’état haut ou bas sur la carte assemblée.
- Remplacer les tests d’égalité exacte des canaux par des plages et de l’hystérésis.
- Confirmer le comportement du frein bas niveau lors d’une perte de liaison.
- Vérifier que le contact du keyswitch supporte la tension et les transitoires présents sur `P+`.
- Confirmer la référence et le réglage des régulateurs d’alimentation avant fabrication.

### Améliorations recommandées

- ajouter un **failsafe** logiciel et matériel en cas de perte radio ;
- ajouter une rampe d’accélération et de décélération ;
- ajouter une coupure de puissance indépendante de l’ESP32 ;
- surveiller tension, courant, température et erreurs du contrôleur/BMS ;
- renvoyer la télémétrie batterie par CRSF ;
- ajouter un retour de position du vérin et des fins de course ;
- protéger les cartes contre l’humidité, la corrosion et les surtensions ;
- ajouter fusibles, précharge, protection contre l’inversion de polarité et arrêt d’urgence physique ;
- réaliser des tests unitaires, des tests sur banc automatisés et une validation en charge.

## Statut

Le dépôt correspond à un **prototype académique fonctionnel testé sur banc**. Les fonctions principales ont été démontrées, mais plusieurs vérifications et sécurités restent nécessaires avant toute utilisation réelle sur l’eau.
