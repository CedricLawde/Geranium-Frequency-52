# Geranium Frequency 52 · v0.3.1

[Télécharger le VST3 et l’Audio Unit pour Mac Apple Silicon](dist/Geranium-Frequency-52-0.3.1-macOS.zip?raw=1)

![Interface de Geranium Frequency 52](Geranium.png)

## Installation

Effet mono ou stéréo pour macOS Apple Silicon. Les deux formats partagent le même moteur. Pour une installation locale, copier le paquet .vst3 dans ~/Library/Audio/Plug-Ins/VST3 ou le paquet .component dans ~/Library/Audio/Plug-Ins/Components, puis relancer le logiciel audio. Les paquets sont signés localement et sans notarisation.

## Routage

- **Stereo** est le mode par défaut. À 100 % de Stereo Link, chaque fréquence reçoit la même réduction des deux côtés, selon la plus forte détection. À 0 %, les canaux sont indépendants. Les positions intermédiaires interpolent les réductions en dB.
- **Dual Mono** traite gauche et droite indépendamment. Il équivaut à Stereo à 0 % tout en conservant la valeur du lien pour le retour en Stereo.
- **Mid/Side** applique deux détecteurs indépendants à la somme et à la différence. Les sessions de la version 0.1.0 rappellent ce mode. Les changements du détecteur peuvent modifier le rendu de ces sessions.
- **Mono** calcule (G + D)/2 et duplique le résultat sur les deux sorties. Cette sommation reste active à Mix zéro. Des éléments en opposition de phase peuvent disparaître. Une piste à une seule entrée utilise automatiquement le moteur mono.

Lors du changement de mode, la correction s’efface puis revient progressivement après remplissage des fenêtres. Le profil Learn est partagé entre modes. Choisir le mode avant l’apprentissage. Le détecteur privilégie les pics persistants et réduit son action sous 1,21 kHz pour protéger les fondamentales graves.

## Première écoute

1. Sur une voix, activer Delta pour écouter la partie retirée avant Mix. Si des notes entières disparaissent, monter Threshold ou réduire Depth. Désactiver Delta pour écouter le résultat.
2. Attack et Release règlent les durées de réaction et de retour en millisecondes. Transient protège les attaques détectées par la hausse d’énergie spectrale. Harmonics protège les multiples d’une fondamentale estimée. Presence accentue la détection autour de 3,4 kHz et la réduit ailleurs.
3. Mid et Side règlent séparément la réduction au centre et sur les côtés. Mix dose le signal traité. La latence déclarée de 2048 échantillons vaut 42,7 ms à 48 kHz.
4. Activer Learn pendant 5 à 10 secondes sur une référence passant dans cette instance, puis le désactiver. Reference protège les pics récurrents appris. À 0 %, le profil est ignoré. Une nouvelle capture actualise progressivement le profil précédent. Utiliser une instance neuve pour repartir de zéro. Garder la même fréquence d’échantillonnage. La session mémorise le profil.

Le graphe est une estimation à 64 points des niveaux et réductions des canaux actifs. Il ne mesure pas directement la sortie. La protection tonale reste expérimentale sur les accords. Comparer à niveau égal et vérifier le rendu sur vos sources avant tout usage en production.

## Développement

Le sous-module JUCE est fixé à la version 8.0.6. Pour récupérer le projet complet avec Git, utiliser la commande suivante.

```sh
git clone --recurse-submodules https://github.com/CedricLawde/Geranium-Frequency-52.git
cd Geranium-Frequency-52
```

Dans un dépôt déjà cloné, lancer `git submodule update --init`.

JUCE 8.0.6 dans JUCE/, CMake 3.31 et Apple Clang. Depuis la racine, lancer `sh build.sh` puis `build/Check`. Les fichiers sont dans `build/GF52_artefacts/Release`. Vérifier les conditions de licence de JUCE avant distribution.

Les tests de routage couvrent 44,1, 48 et 96 kHz. Pour mesurer des passages de fichiers WAV stéréo, utiliser `sh compare.sh /chemin/absolu/morceau.wav`. La mesure tone utilise une sinusoïde à 3 173 Hz ajoutée en mémoire. Les fichiers sources restent inchangés.

## Aide intégrée

HELP remplace les réglages par un guide en anglais. ABOUT indique la version, le format chargé et la latence. BACK TO CONTROLS ramène aux réglages. Le traitement continue pendant la consultation, y compris Learn si cette fonction est active.

## Presets

Dans PRESETS, cliquer sur un des 18 réglages d’usine pour l’appliquer et revenir au traitement. Default restaure les paramètres de départ. Les réglages d’usine désactivent Learn et Delta et mettent Reference à zéro. Ils conservent le profil appris en mémoire.

Pour enregistrer un son, saisir son nom dans Save Current Settings puis cliquer sur Save As. Pour remplacer un son existant, saisir le même nom et confirmer avec Replace. Pour recharger un son, le sélectionner dans User Presets. Les fichiers .gf52 sont communs aux deux formats et enregistrés dans ~/Library/Audio/Presets/Geranium/Geranium Frequency 52/. Ils mémorisent les réglages, le profil appris et les états Learn et Delta. Désactiver ces deux boutons avant de sauvegarder pour retrouver une écoute normale. Utiliser la même fréquence d’échantillonnage pour les profils appris.

## Navigation rapide

Le nom du preset en haut de la fenêtre ouvre la bibliothèque. Les flèches parcourent Default, les 18 sons d’usine et les presets personnels triés par nom, puis reviennent au début. Un astérisque indique un changement de réglage. Sauvegarder ces modifications avant de changer de son pour les conserver. Le nom est enregistré dans la session. Les anciennes sessions sans nom de preset affichent Custom.
