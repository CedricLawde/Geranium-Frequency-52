# Geranium Frequency 52 0.3.1 — Windows x64

## Installation

1. Ferme ton logiciel audio et décompresse le ZIP.
2. Copie le dossier entier `Geranium Frequency 52.vst3` dans
   `C:\Program Files\Common Files\VST3\` (Windows peut demander les droits administrateur).
3. Relance ton logiciel audio et lance une nouvelle analyse des plugins si nécessaire.
4. Charge **Geranium → Geranium Frequency 52** sur une piste mono ou stéréo.

Le dossier `.vst3` contient un binaire Windows : conserve toute son arborescence.
Il faut un logiciel audio 64 bits compatible VST3. Le format AU est réservé à macOS.
Cette version utilise le runtime C++ statique et ne demande pas de redistribuable Visual C++ séparé.

Les presets personnels sont enregistrés dans
`%APPDATA%\Geranium\Geranium Frequency 52\Presets\`.
Les fichiers `.gf52` Mac et Windows sont compatibles : copie-les dans ce dossier pour les transférer.
Le moteur et la latence déclarée de 2 048 échantillons sont identiques à la version Mac.

## Compiler

Prérequis : Git, CMake 3.22 ou ultérieur et Visual Studio 2022 ou ultérieur avec
la charge de travail **Développement Desktop en C++** et un SDK Windows.
Utilise un CMake prenant en charge ta version de Visual Studio.

Depuis PowerShell dans le dépôt :

```powershell
git submodule update --init --recursive
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
```

Le script compile en x64 et exécute les tests audio, presets et interface.
Le VST3 se trouve dans `build-windows\GF52_artefacts\Release\VST3\`.
Pour compiler, tester et créer un ZIP :

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\package.ps1
```

Le plugin est distribué sous [licence AGPLv3](LICENSE). Toute redistribution doit en respecter les conditions.
