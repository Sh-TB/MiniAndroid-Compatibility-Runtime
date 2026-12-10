# SESSION HANDOFF TEMPLATE — copy, fill, commit

> Fill EVERY section. "N/A" must be justified, never blank. The next
> coder must be able to continue without your chat history or your
> sandbox. Save as
> `evidence/runtime_waves/<session>/SESSION<NN>_HANDOFF.md`.

---

## Session identity

- Session: S<N> · Date: <YYYY-MM-DD>
- Branch: `<branch>` @ `<full SHA>` (working tree: clean|dirty+what)
- Remote publication state: PUSHED to `origin/<branch>` | BLOCKED (reason)
  + recovery package path
- Issues updated this session (read-back URLs): …

## 1. What was completed?

- (Per gate/task, one line each, with the label IMPLEMENTED/TESTED.)

## 2. What was actually tested?

- Exact commands + evidence paths. Distinguish:
  - TESTED (executed, results recorded)
  - OBSERVED (source inspection / static evidence)
  - PARTIAL (partially verified — what part is missing)

## 3. What remains unverified?

- (Anything claimed but not executed: say exactly what would verify it.)

## 4. What failed?

- (Every failure, its first-failure boundary, and the reusable knowledge
  extracted. A failure without a lesson is not allowed.)

## 5. What was learned?

- (Laws, root causes, negative results — e.g. "#768 split REFUTED by
  by-value dependency measurement".)

## 6. Where is the evidence?

- `evidence/runtime_waves/<session>/…` (git-tracked) with the index entry
  in SESSION16_EVIDENCE_INDEX.md (or the session's own index).

## 7. Which commits are remotely recoverable?

- PUSHED: <SHAs> | ONLY-LOCALLY: <SHAs> (bundle + patches at <path>)

## 8. Which Issues were updated and verified?

- #<n>: <URL> — verified read-back | prepared but BLOCKED (reason)

## 9. The single safest next action

- (ONE action, exactly reproducible: the command, the file, the expected
  outcome. If it needs authorization, name what to authorize.)

## 10. Recovery instructions if the sandbox disappears

- (The bundle path, the fetch commands, what is NOT yet remotely
  recoverable, and whom/what to ask for authorization.)
