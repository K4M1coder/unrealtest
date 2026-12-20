"""Lots : jusqu'où avancer chaque fonction avant de passer à la suivante (docs/LOTS.md).

python Scripts/agent/lots.py          lot en cours et critères qui manquent
python Scripts/agent/lots.py --all    état de chaque lot
"""
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


def targets(lot, criteria):
    """Niveau visé par critère, dans l'ordre du suivi."""
    known = {c["id"] for c in criteria}
    if "all" in lot:
        return {c["id"]: lot["all"] for c in criteria if c["id"][0] in lot["areas"] and c["id"] not in lot.get("except", [])}
    for ident in lot["targets"]:
        if ident not in known:
            raise KeyError(f"{lot['id']} : critère inconnu {ident}")
    return dict(lot["targets"])


def missing(lot, criteria):
    """(critère, note actuelle, note visée) pour chaque critère sous la cible du lot."""
    goal = targets(lot, criteria)
    return [(c["id"], c["score"], goal[c["id"]]) for c in criteria if c["id"] in goal and c["score"] < goal[c["id"]]]


def current(plan, criteria):
    """Premier lot dont la cible n'est pas atteinte ; None si tous le sont."""
    return next((lot for lot in plan if missing(lot, criteria)), None)


def main(argv):
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8")
    plan = json.loads((ROOT / "docs/lots.json").read_text(encoding="utf-8"))["lots"]
    criteria = json.loads((ROOT / "docs/tracking.json").read_text(encoding="utf-8"))["criteria"]
    text = {c["id"]: c["text"] for c in criteria}
    shown = plan if "--all" in argv else [current(plan, criteria)]
    if shown == [None]:
        print("Tous les lots sont atteints.")
        return 0
    for lot in shown:
        gaps = missing(lot, criteria)
        print(f"{lot['id']} · {lot['title']} : {len(targets(lot, criteria)) - len(gaps)}/{len(targets(lot, criteria))} atteints")
        for ident, score, goal in gaps:
            print(f"  {ident} {score} → {goal}  {text[ident][:90]}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
