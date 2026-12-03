# Zénith Rack — étape 0 : prototype sur plaque d'essai

Le but est de vérifier deux choses avant d'acheter le boîtier :
1. le moteur de Zénith (OTT 3 bandes, EQ et limiteur) sonne pareil sur la Daisy que dans le plugin ;
2. la Daisy a assez de puissance (charge CPU affichée en direct).

Le compresseur est coupé, puisqu'il sera analogique dans le rack.

## Pièces (~60–90 €)

| Qté | Pièce | Remarque |
|---|---|---|
| 1 | Daisy Seed **65 Mo, avec connecteurs soudés** | Electro-Smith, ou revendeurs (Thomann, Schneidersladen…) |
| 1 | Plaque d'essai 830 points + fils Dupont mâle-mâle | |
| 6 | Potentiomètres **10 kΩ linéaires (B10K)** | à pattes pour plaque d'essai |
| 2 | Embases jack 6,35 stéréo, ou un câble jack → fils | une pour l'entrée, une pour la sortie |
| 1 | Câble micro-USB **données** | les câbles « charge seule » ne marchent pas |

Pour l'étape 1 (à ne pas acheter tout de suite) : écran OLED SSD1306 I2C, encodeurs, multiplexeur CD4051.

## Câblage

Daisy vue de dessus, prise USB en haut. Broches 1 à 20 à gauche (de haut en bas), 21 à 40 à droite (de bas en haut).

| Daisy | Va vers |
|---|---|
| 16 (entrée audio G) | pointe du jack d'entrée (gauche) |
| 17 (entrée audio D) | anneau du jack d'entrée (droite), ou 16 si mono |
| 18 (sortie audio G) | pointe du jack de sortie |
| 19 (sortie audio D) | anneau du jack de sortie |
| 20 (AGND) | corps des deux jacks **et** patte gauche des 6 potards |
| 21 (3V3A) | patte droite des 6 potards |
| 22 (A0) | curseur potard 1 : **INTENSITY** |
| 23 (A1) | curseur potard 2 : **DEPTH** |
| 24 (A2) | curseur potard 3 : **TIME** (attaque et release de l'OTT) |
| 25 (A3) | curseur potard 4 : **LOW** (quantité d'OTT sur les graves) |
| 26 (A4) | curseur potard 5 : **MID** |
| 27 (A5) | curseur potard 6 : **HIGH** |

Points à respecter :
- Alimenter uniquement par l'USB pour l'instant.
- Potards : n'utiliser que **3V3A (21)** et **AGND (20)**, jamais le 5 V. Une entrée analogique au-dessus de 3,3 V peut griller la puce.
- Niveau d'entrée : un niveau ligne grand public (sortie carte son à −10 dBV, téléphone). Pas de niveau pro +4 dBu à fond ni de signal micro : l'entrée sature vers 3,6 V crête à crête. C'est le préampli à transfo qui s'en chargera dans le rack.
- Sortie : vers une entrée ligne de carte son ou un ampli casque. Pas directement dans un casque.

## Récupérer le firmware

1. Sur GitHub, dépôt Zenith-Master → onglet **Actions** → **Build Rack (Daisy Seed)** → dernier passage vert.
2. En bas de la page, télécharger **Zenith-Rack-proto-firmware** puis dézipper : on obtient `zenith_rack_proto.bin`.

## Flasher la Daisy (navigateur Chrome ou Edge)

1. Brancher la Daisy en USB.
2. Mode programmation : maintenir **BOOT**, appuyer et relâcher **RESET**, relâcher **BOOT**.
3. Ouvrir https://flash.daisy.audio → **Connect** → choisir *DFU in FS Mode*.
4. Charger `zenith_rack_proto.bin`, puis **Program**.
5. La LED de la carte clignote deux fois par seconde : le programme tourne.

## Lire la charge CPU

La Daisy apparaît comme un port série USB. Ouvrir n'importe quel moniteur série à 115200 bauds (celui de l'IDE Arduino par exemple). Deux fois par seconde, il affiche une ligne :

```
CPU moy 38.2 % max 45.0 % | INT 0.50 DEPTH 1.00 TIME 0.50 LOW 0.50 MID 0.50 HIGH 0.50 | GR lim 1.2 dB
```

Ce qu'il faut regarder :
- **max** doit rester sous 80 %. Au-delà, il y aura des craquements et il faudra alléger (par exemple l'EQ ou le suréchantillonnage).
- Tourner chaque potard doit faire bouger sa valeur entre 0 et 1.

## Ce qu'on doit entendre

- Tout à zéro : son neutre, seul le limiteur veille. Démarrage volontairement neutre, comme les plugins.
- INTENSITY monte : l'OTT arrive (« squashy »).
- LOW / MID / HIGH : 0,5 correspond au réglage d'usine de la bande, 0 l'éteint, 1 la double.
- Comparer avec le plugin Zénith sur le même morceau : même caractère attendu.
