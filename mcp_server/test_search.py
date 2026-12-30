"""10 questions with known answers. Run: python mcp_server/test_search.py"""
from search import search

CASES = [
    ("Why is the battery too low?", "owner", "PR-01"),
    ("How much charge do I need?", "service", "PR-01"),
    ("The car is moving, what now?", "owner", "PR-02"),
    ("Can I update while driving?", "owner", "PR-02"),
    ("The install failed", "owner", "PR-03"),
    ("What happens after a rollback?", "service", "PR-03"),
    ("Package not verified", "service", "PR-04"),
    ("Signature verification problem", "service", "PR-04"),
    ("Package not verified", "owner", None),  # not allowed for this role
    ("What is the weather?", "service", None),
]

passed = 0
for question, role, expected in CASES:
    hits = search(question, role)
    got = hits[0]["id"] if hits else None
    passed += got == expected
    print("PASS" if got == expected else "FAIL", role, question, "->", got)
print(f"{passed} of {len(CASES)} passed")
raise SystemExit(passed != len(CASES))
