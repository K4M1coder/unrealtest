---
name: verifier-le-projet
description: Compiler, tester et verifier le projet UnrealMCPTest avec les scripts du depot (build.sh, test.sh, scenario.sh, verify.sh), juger par le code de sortie et le fichier result.json, lire un echec par le digest de journal.
---

# Verifier le projet

1. `export AGENT_NAME=<nom>`, `python Scripts/agent/coord.py claim build` (editeur ferme, 32 Go de RAM), `sh Scripts/agent/build.sh`.
2. `sh Scripts/agent/test.sh [filtre]` : lance `-AgentMode -nullrhi`, affiche le code de sortie, le `result.json` et le compte
   reussis/echoues. Succes = code 0, `reason` ok, aucun echec.
3. `sh Scripts/agent/scenario.sh Scripts/scenarios/gait.json` : jeu autonome, attend `PlanetScenario: PASS`.
4. `sh Scripts/agent/verify.sh` (liberer d'abord les reservations build et editor) : suivi, commits, lfs, unit, build, tests,
   scenario. En cas d'echec il affiche le digest compare a `Saved/Verify/baseline/`, a ne pas remplacer par un grep du journal.
5. Un seul `.cpp` change, editeur ouvert : Live Coding par MCP (`LiveCodingToolset`). Un en-tete reflechi ou un `.Build.cs` :
   compilation complete.
6. Plantage : `python "C:/Program Files/Epic Games/UE_5.9/Engine/Extras/AgentTools/ue_crash_triage.py" <projet>`.
Details : `docs/UE59_PRATIQUES.md`, `docs/INGENIERIE.md`.
