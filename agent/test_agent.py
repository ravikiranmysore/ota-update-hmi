"""Tests the citation check. No key and no tokens needed."""
from agent import UNSURE, check_answer

FOUND = [{"id": "PR-01"}]
CASES = [("Charge it (PR-01).", True), ("See PR-09.", False), ("Just retry.", False)]

for answer, accepted in CASES:
    result = check_answer({"answer": answer, "procedures": FOUND})["answer"]
    assert (result != UNSURE) == accepted, answer
print(f"{len(CASES)} of {len(CASES)} passed")
