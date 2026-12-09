# READY-TO-POST UPDATE — Issue #768 (shadow_view.h types-split)

**Status: BLOCKED (posting)** — no write credential; see PUBLICATION_STATUS.md.

---

**Status: INVESTIGATED — REFUTED BY EVIDENCE (negative result, preserved)**

- **Commit**: `c4778a3a` (branch `s16`, not pushed — recovery bundle at
  `miniandroid/evidence/session16/recovery/`).
- **Evidence**: `miniandroid/evidence/s16/issue768_types_split_investigation.md`.

**The negative result**: the split was IMPLEMENTED, MEASURED, and
REVERTED. It is blocked by genuine by-value dependencies:
- `layer_children_` embeds `ViewNode::CodeLayer` by value;
- inline `ViewNode::BgLayer` use in carrier code.

Every escape is either a no-op (include stays in place) or a
preservation-contract violation (PIMPL/layout change, nested-type API
rename). Fresh census: 20 of 25 consumers genuinely use ViewNode. The
nested-alias technique WAS validated as API-preserving (reusable for a
future split that has value-type freedom).

**Recommendation**: close as evidence-backed wontfix, or rescope to the
subset with genuine value-type independence (none found this pass —
would need a ViewNode layout redesign that violates the preservation
contract). No API/layout-breaking split was forced to manufacture a
positive result.

**Reproduction**: the census + the attempted-split patch are documented
in the evidence file; the revert is commit `c4778a3a` itself.
