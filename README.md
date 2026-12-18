# Aurora Reverb

Plugin de reverb VST3 (+ application Standalone) écrit en C++ avec JUCE 9.
Style visuel : soft-futuriste, néon, verre dépoli, orbe animé qui réagit au son.

[![Build](https://github.com/LeKactuS/AURORA-REVERB/actions/workflows/build.yml/badge.svg)](https://github.com/LeKactuS/AURORA-REVERB/actions/workflows/build.yml)
[![Licence : AGPL v3](https://img.shields.io/badge/licence-AGPL%20v3-blue.svg)](LICENSE)

<p align="center">
  <img src="docs/preview.png" alt="Interface d'Aurora Reverb : sélecteur d'algorithme, knobs Mix et Decay, orbe animé, panneaux Space / Tone / Motion / Output" width="900">
  <br>
  <sub>Interface avec le preset <b>Aurora Hall</b> (rendu fidèle à la mise en page du code ; l'orbe central est animé en temps réel dans le plugin).</sub>
</p>

## Installer (Windows 64 bits)

1. Télécharger `Aurora-Reverb-<version>-win64.zip` dans les [Releases](https://github.com/LeKactuS/AURORA-REVERB/releases).
2. Dézipper et copier le dossier `Aurora Reverb.vst3` dans `C:\Program Files\Common Files\VST3`.
3. Dans le DAW, relancer la recherche de plugins (FL Studio : *Options → Manage plugins → Find installed plugins*).

> Tant que les versions ne sont pas signées, **Windows Smart App Control** (s'il est activé)
> bloque le plugin. Voir [Signature du code](#signature-du-code).

## Compiler

Prérequis : Visual Studio 2022 (ou Build Tools) avec le C++, CMake ≥ 3.22, Git.
JUCE est téléchargé automatiquement dans `libs/JUCE` au premier build.

```powershell
.\build.ps1          # build Release incrémental
.\build.ps1 -Clean   # repart de zéro
```

Résultats :

| Quoi | Où |
|---|---|
| Plugin VST3 | `dist\VST3\Aurora Reverb.vst3` |
| Standalone (test sans DAW) | `build\AuroraReverb_artefacts\Release\Standalone\Aurora Reverb.exe` |
| Tests DSP | `build\Release\AuroraDspTests.exe` |

> **Windows Smart App Control** bloque tout exécutable / DLL non signé compilé localement
> (y compris l'outil `juceaide` de JUCE pendant le build, et le plugin dans FL Studio).
> Il faut le désactiver pour développer : *Paramètres → Confidentialité et sécurité →
> Sécurité Windows → Contrôle des applications et du navigateur → Smart App Control → Désactivé*.

## Tester sans désactiver Smart App Control (WSL)

Depuis PowerShell, à la racine du repo :

```powershell
wsl -d Ubuntu -- bash scripts/wsl-build.sh        # build + tests + rendus
wsl -d Ubuntu -- bash scripts/wsl-build.sh --run  # ouvre l'interface
```

- `renders\*.wav` : une démo (batterie, accords, mélodie) passée dans chaque preset, à écouter sous Windows.
- Pour ton propre fichier : `~/aurora-build/AuroraRender "/mnt/c/chemin/fichier.wav" "/mnt/c/chemin/renders"`.

## Tester dans FL Studio

1. Fermer FL Studio pendant le build (il verrouille le `.vst3` chargé).
2. *Options → Manage plugins → Plugin search paths* : ajouter le dossier `dist\VST3` du repo.
3. *Find installed plugins* (ou *Find more plugins*), puis rechercher **Aurora Reverb**.
4. Dans le Mixer, sur une piste d'insert : slot → **Aurora Reverb**.

Les presets d'usine apparaissent aussi dans le menu de presets de FL Studio (programmes VST).
Les presets utilisateur (bouton SAVE) sont stockés dans `Documents\Aurora Reverb\Presets\*.aurora`.

## Architecture

```
Source/
├── DSP/                      ← cœur audio, C++ pur, SANS JUCE (testable, portable)
│   ├── Primitives/           DelayLine, Allpass, filtres (one-pole, SVF TPT), LFO, Smoother
│   ├── Algorithms/
│   │   ├── ReverbAlgorithm.h     interface commune des "queues" de reverb
│   │   ├── AlgorithmRegistry.cpp liste des algorithmes (1 ligne par algo)
│   │   ├── FdnHall               HALL  : Feedback Delay Network 8 lignes, matrice Householder
│   │   ├── FreeverbRoom          ROOM  : Schroeder/Moorer (Freeverb)
│   │   └── DattorroPlate         PLATE : tank en "8" de Dattorro
│   ├── EarlyReflections.h    multi-tap delay (premières réflexions)
│   └── ReverbEngine          chaîne complète + crossfade entre algorithmes
├── Params/                   définition des paramètres (IDs, plages, formatage)
├── Presets/                  presets d'usine + utilisateur, exposés à l'hôte
├── UI/                       LookAndFeel néon, knobs, fond, visualiseur
├── PluginProcessor.*         pont JUCE ↔ moteur DSP
└── PluginEditor.*            mise en page (1000×640 mise à l'échelle, redimensionnable)
tests/DspTests.cpp            tests offline : stabilité, RT60 mesuré, niveau, freeze
```

Chaîne de traitement :

```
in ──┬──────────────────────────────────────────────────────┐ dry
     └─ pre-delay ─┬─ early reflections ───┐                 │
                   └─ algorithme (queue) ──┴─ low/high cut ─ width ─ mix ─ output
```

### Ajouter un algorithme (ex. "Shimmer")

1. Créer `Source/DSP/Algorithms/ShimmerHall.h/.cpp` qui dérive de `ReverbAlgorithm`
   (`prepare`, `reset`, `setParams`, `process`).
2. Ajouter **une ligne** à la fin de `AlgorithmRegistry.cpp` (jamais au milieu : l'index est sauvegardé dans les projets).
3. Ajouter le `.cpp` dans `add_library(aurora_dsp ...)` du `CMakeLists.txt`.

Le paramètre "Algorithm", les boutons de l'interface, le crossfade et les tests le prennent en compte automatiquement.

### Ajouter un paramètre

1. ID dans `Params/Parameters.h` + déclaration dans `createParameterLayout()`.
2. Lecture dans `ParameterSnapshot::read()` → champ de `EngineParams`/`TailParams`.
3. Un `NeonKnob` dans `PluginEditor`.

### Règles temps réel respectées

- aucune allocation / verrou / I/O dans `processBlock` (tout est alloué dans `prepare`)
- traitement interne par tranches de 256 échantillons : toute taille de bloc hôte est acceptée
- lissage de tous les paramètres sensibles (pas de clics), `ScopedNoDenormals`
- longueurs de délai exprimées en ms → indépendantes du sample rate
- gains de feedback calculés depuis le RT60 : `g = 10^(-3·L / (RT60·fs))`

## Pistes pour la suite

- algorithme Shimmer (pitch-shift ×2 dans la boucle), reverb à convolution (IR)
- ducking (la reverb baisse quand le signal joue), EQ de la queue par bande
- oversampling optionnel, mode "eco" CPU
- rendu OpenGL du visualiseur, thèmes de couleurs

## Signature du code

Les versions Windows sont compilées par [GitHub Actions](.github/workflows/build.yml) à partir
de ce dépôt public. La signature des binaires via la SignPath Foundation est en cours de mise en place ;
tant qu'elle n'est pas active, les fichiers des Releases ne sont pas signés.

Rôles :

- Auteur, relecteur et approbateur des signatures : [@LeKactuS](https://github.com/LeKactuS)

Confidentialité : Aurora Reverb ne collecte aucune donnée et n'établit aucune connexion réseau.

## Licence

Aurora Reverb est un logiciel libre distribué sous la
[GNU Affero General Public License v3.0](LICENSE).

Il utilise le framework [JUCE](https://juce.com), lui-même utilisé ici sous licence AGPLv3.
VST est une marque déposée de Steinberg Media Technologies GmbH.
