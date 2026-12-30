"""Keyword search over the update procedures, filtered by role."""
import json
import re
from pathlib import Path

PROCEDURES = Path(__file__).resolve().parent.parent / "docs" / "procedures.json"


def search(query: str, role: str) -> list[dict]:
    words = set(re.findall(r"[a-z]+", query.lower()))
    hits = []
    for doc in json.loads(PROCEDURES.read_text(encoding="utf-8")):
        if role not in doc["roles"]:
            continue  # filter first, so hidden text is never searched
        score = len(words & set(doc["keywords"]))
        if score:
            hits.append((score, doc))
    hits.sort(key=lambda hit: -hit[0])
    return [{k: doc[k] for k in ("id", "title", "text")} for _, doc in hits[:2]]
