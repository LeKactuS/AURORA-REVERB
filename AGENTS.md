# AGENTS.md

Notes pour les contributeurs et les agents IA qui travaillent sur Aurora Reverb.
Le README est destiné aux utilisateurs ; les détails internes sont ici.

## Identité visuelle

Style soft-futuriste : néon, verre dépoli, orbe animé qui réagit au son.
Couleurs et dimensions de référence dans `Source/UI/Theme.h`.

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
