# Geranium Frequency 52 · v0.3.1

Geranium Frequency 52 atténue les résonances qui ressortent du spectre d’une voix, d’un instrument ou d’un mix. Le plugin suit les pics persistants et relâche la correction quand ils disparaissent. Il s’utilise en insert sur une piste mono ou stéréo, un bus ou la sortie principale.

**Mac Apple Silicon** · [Télécharger le VST3](https://github.com/CedricLawde/Geranium-Frequency-52/releases/download/v0.3.1/Geranium-Frequency-52-0.3.1-VST3-macOS.zip) · [Télécharger l’Audio Unit](https://github.com/CedricLawde/Geranium-Frequency-52/releases/download/v0.3.1/Geranium-Frequency-52-0.3.1-AU-macOS.zip) · [Voir la release](https://github.com/CedricLawde/Geranium-Frequency-52/releases/tag/v0.3.1)

**[Voir le site et écouter la démo](https://cedriclawde.github.io/Geranium-Frequency-52/)** (français et anglais)

![Interface de Geranium Frequency 52 avec le preset Lead Vocal](Geranium.png)

**Windows x64 (VST3)** · [Télécharger le plugin](https://github.com/CedricLawde/Geranium-Frequency-52/releases/download/v0.3.1/Geranium-Frequency-52-0.3.1-VST3-Windows-x64.zip) · [Installation et compilation Windows](WINDOWS.md)

## 1. Installer le plugin

1. Choisis le format pris en charge par ton logiciel audio (DAW). Pour Logic Pro, choisis **AU**. Si ton DAW accepte les deux formats, un seul suffit.
2. Décompresse le ZIP. Dans le Finder, appuie sur **⌘ ⇧ G** et colle le chemin correspondant ci-dessous.
3. Copie le paquet entier dans le dossier. Si tu mets à jour le plugin, ferme d’abord le DAW.
4. Relance le DAW et cherche **Geranium → Geranium Frequency 52** dans les effets audio. Si nécessaire, relance l’analyse des plugins. Ouvre **About** pour vérifier la version et le format chargé.

| Format | Paquet à copier | Dossier de destination |
| --- | --- | --- |
| VST3 | `Geranium Frequency 52.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| Audio Unit | `Geranium Frequency 52.component` | `~/Library/Audio/Plug-Ins/Components/` |

Les deux formats utilisent le même moteur. Les binaires sont signés localement et non notariés par Apple. macOS peut en bloquer le chargement.

## 2. Régler une voix pas à pas

1. **Trouve le passage gênant.** Mets en boucle quelques secondes contenant une syllabe agressive et une phrase plus douce. Insère le plugin sur la piste.
2. **Choisis un point de départ.** Clique sur le nom du preset en haut, puis sur **Vocals → Lead Vocal**. Sur une piste stéréo, garde **Stereo Link** à 100 % pour commencer.
3. **Écoute ce qui disparaît.** Active **Delta**. Tu entends la partie retirée avant le dosage de Mix. Si tu entends distinctement toute la mélodie, relève **Threshold** pour ne cibler que les pics les plus marqués.
4. **Dose la correction.** Désactive **Delta**, puis augmente doucement **Depth** jusqu’à ce que la syllabe s’intègre au reste de la phrase. Si la voix devient terne, réduis Depth ou Mix.
5. **Vérifie les attaques.** Si les consonnes perdent leur précision, augmente **Transient** ou allonge **Attack**. Si la correction reste audible sur la syllabe suivante, raccourcis **Release**.
6. **Compare dans le mix.** Alterne entre le signal traité et le bypass du DAW à volume perçu comparable. Vérifie aussi une autre partie du morceau avant de sauvegarder.

Le graphique estime le spectre traité en turquoise et la réduction en rouge. Il affiche 64 points et ne mesure pas directement le niveau de sortie. **Help** ouvre une fiche en anglais pendant que le son continue. **Back to Controls** ramène aux réglages.

## 3. Comprendre les commandes

Le moteur analyse le son avec deux tailles de fenêtre, 2 048 et 512 échantillons. Il compare chaque zone du spectre aux fréquences voisines, suit la persistance des pics et atténue moins les graves pour préserver les fondamentales. La latence déclarée est de **2 048 échantillons**, soit environ **42,7 ms à 48 kHz**.

| Commande | Effet quand tu augmentes la valeur |
| --- | --- |
| Depth | Renforce la réduction des résonances détectées. |
| Threshold | Rend la détection plus sélective. Les petits pics passent davantage. |
| Attack | Ralentit l’entrée en action de la correction. |
| Release | Prolonge le retour au niveau initial. |
| Harmonics | Protège davantage les harmoniques de la fondamentale estimée. Vérifie le résultat sur les accords complexes. |
| Transient | Préserve davantage les attaques brèves, par exemple le début d’un coup de caisse claire. |
| Presence | Concentre la détection autour de 3,4 kHz et réduit sa sensibilité ailleurs. |
| Mix | Augmente la proportion du signal traité. |
| Reference | Protège davantage les pics récurrents du profil appris avec Learn. |

## 4. Choisir le mode de traitement

| Mode | Utilisation |
| --- | --- |
| **Stereo** | Réglage initial. À 100 % de **Stereo Link**, la plus forte correction détectée à chaque fréquence s’applique aux deux canaux. À 0 %, ils sont indépendants. |
| **Dual Mono** | Traite gauche et droite séparément. Équivaut à Stereo à 0 % sans modifier la valeur mémorisée du lien. |
| **Mid/Side** | **Mid** règle la correction sur la somme gauche/droite et **Side** sur la différence. Réduis Side si l’ambiance paraît trop étroite. |
| **Mono** | Calcule la moyenne gauche/droite et la renvoie sur les deux sorties. Sur une piste mono, ce mode est automatique. |

**Attention en mode Mono** — la sommation reste active même à 0 % de Mix. Des sons en opposition de phase peuvent disparaître. Utilise le bypass du DAW pour retrouver la stéréo d’origine.

## 5. Parcourir et sauvegarder les presets

![Bibliothèque des 18 presets et commandes de sauvegarde](Presets.png)

Clique sur le **nom du preset** pour ouvrir les 18 réglages d’usine. Les deux flèches parcourent en boucle **Default**, les presets d’usine, puis les presets personnels triés par nom. Un astérisque indique une modification. Les anciens projets sans nom enregistré affichent **Custom**.

| Source | Point de départ | À écouter |
| --- | --- | --- |
| Voix | Lead Vocal | Les voyelles restent-elles naturelles ? |
| Guitare | Electric Bite | Le médiator garde-t-il son attaque ? |
| Basse | Fingerstyle | Les notes conservent-elles leur corps ? |
| Batterie | Snare Ring | La résonance diminue-t-elle sans affaiblir la frappe ? |
| Mix | Mix Bus | La voix reste-t-elle en place dans le refrain ? |
| Mastering | Transparent Master | À niveau égal, les détails et la largeur sont-ils préservés ? |

1. Avant de changer de preset, désactive **Learn** et **Delta** si tu veux retrouver une écoute normale au prochain chargement.
2. Clique sur le nom du preset, saisis un nom dans **Save Current Settings** puis clique sur **Save As**. Pour écraser un preset existant, confirme avec **Replace**.
3. Recharge-le depuis **User Presets**. Les versions AU et VST3 partagent les fichiers `.gf52` dans `~/Library/Audio/Presets/Geranium/Geranium Frequency 52/`.

## 6. Protéger le timbre d’une référence avec Learn

1. Choisis ton mode et ton preset avant la capture. Pour repartir sans profil, ouvre une nouvelle instance.
2. Fais passer dans cette instance un extrait représentatif du timbre à conserver. Active **Learn** pendant 5 à 10 secondes, puis désactive-le.
3. Reviens au passage à traiter. Commence avec **Reference** à 0 %, puis augmente progressivement sa valeur. Les pics récurrents appris seront moins atténués. Vérifie avec **Delta**.
4. Sauvegarde le preset pour conserver le profil. Garde la même fréquence d’échantillonnage et le même mode pour le réutiliser.

Une nouvelle capture actualise progressivement le profil existant. Les presets d’usine désactivent Learn et Delta et mettent Reference à zéro sans effacer le profil.

## 7. Compiler et tester depuis les sources

Le projet utilise CMake 3.31, Apple Clang et JUCE 8.0.6. Clone avec les sous-modules pour récupérer JUCE à la révision utilisée par le plugin.

```sh
git clone --recurse-submodules --branch v0.3.1 https://github.com/CedricLawde/Geranium-Frequency-52.git
cd Geranium-Frequency-52
sh build.sh
build/Check
```

Dans un dépôt déjà cloné, lance `git submodule update --init`. Les binaires se trouvent dans `build/GF52_artefacts/Release/`. Les tests de routage couvrent 44,1, 48 et 96 kHz. Pour tester un WAV stéréo sans modifier l’original, lance `sh compare.sh /chemin/absolu/morceau.wav`. La mesure `tone` utilise une sinusoïde à 3 173 Hz ajoutée en mémoire.

## 8. Licence

Copyright © 2026 Geranium Production. Geranium Frequency 52 est distribué sous [licence publique générale GNU Affero, version 3](LICENSE) (AGPLv3), sans aucune garantie.

Tu peux utiliser, modifier et redistribuer le plugin. Si tu en distribues une copie ou une version modifiée, fournis aussi son code source sous la même licence.

Le plugin utilise [JUCE](https://github.com/juce-framework/JUCE) sous AGPLv3 et le SDK VST3 de Steinberg sous GPLv3. Leurs auteurs conservent leurs droits.
