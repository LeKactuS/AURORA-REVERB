# Aurora Reverb

Plugin de reverb VST3 (+ application Standalone) écrit en C++ avec JUCE 9.

[![Build](https://github.com/LeKactuS/AURORA-REVERB/actions/workflows/build.yml/badge.svg)](https://github.com/LeKactuS/AURORA-REVERB/actions/workflows/build.yml)
[![Licence : AGPL v3](https://img.shields.io/badge/licence-AGPL%20v3-blue.svg)](LICENSE)

<p align="center">
  <img src="docs/preview.png" alt="Interface d'Aurora Reverb : sélecteur d'algorithme, knobs Mix et Decay, orbe animé, panneaux Space / Tone / Motion / Output" width="900">
  <br>
  <sub>Preset <b>Aurora Hall</b></sub>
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

Prérequis : `wsl --install Ubuntu-24.04` (puis redémarrer et ouvrir Ubuntu une fois pour créer l'utilisateur).

Depuis PowerShell, à la racine du repo :

```powershell
wsl -d Ubuntu-24.04 -- bash scripts/wsl-build.sh        # build + tests + rendus
wsl -d Ubuntu-24.04 -- bash scripts/wsl-build.sh --run  # ouvre l'interface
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
