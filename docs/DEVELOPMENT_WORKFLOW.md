# Development workflow

1. Read current status, roadmap, decisions and git state. Pick next eligible feature.
2. Write feature spec before coding, identify decisions and dependencies. Request meaningful input only.
3. Create focused feature branch from verified baseline. Implement small increments with flags where needed.
4. Build and test; record exact commands/results, relevant memory/ROM budget, save compatibility and skips.
5. Provide runnable local build and Lab scenario (once available). Subjective gameplay requires owner approval before merge.
6. PR includes scope, test evidence, manual steps, rollback and compatibility. Merge only when gates satisfied; retain last stable version.
7. Update status, roadmap, decisions and changelog. Tag verified milestones. Record next action and blockers even on interrupted sessions.

## Owner communication preferences (2026-11-26)
Nudge the owner (chat message, plus a push notification where available) when:
- a decision or action is needed from them;
- the first patch, or any new build, is ready to pull down and test on Mac;
- a new feature is available to play with;
- work must pause for their testing before continuing (e.g. the battle overhaul). Stop and wait in that case.
Otherwise keep working through the approved order without asking. Keep messages short and actionable.

**Open questions go last (owner, 2026-12-16).** End every chat reply that has anything waiting on the owner with an **Open questions for you** section at the very bottom: every unanswered DECISION/ASSET/PLAYTEST/PERMISSION request, and every ChatGPT prompt the owner asked for, in full, even if it was asked before. The owner should never have to scroll back to find one. **Playtests go to the checklist (owner, 2026-12-17):** PLAYTEST items are not repeated in chat; they go on the Mission Control playtest checklist (action a056), marked with the PR and branch when not yet on main. The chat section keeps decisions, assets, permissions, prompts and questions.

Owner dashboard (Ascension Mission Control, https://claude.ai/artifact/TBcNe5AUVsVQBbduRuj2Wv): keep it current with ArtifactData (collections `data/ascension/{features,actions,activity,state}`; run `date -u` before writing timestamps). Requests for the owner go in `actions` (`status`: `open` = needed now, `soon` = pending). The owner can press **Done** on a request, which sets `status: done`, `done_by: owner`, `done_at`. At the start of every step, read `data/ascension/actions` and act on anything newly marked done.

## Branches (D021)
Feature branches are `feature/F0xx-short-name` (plus the session branch). Tooling and dev-only work merges to `main` when CI passes. Gameplay features awaiting owner sign-off stack on the previous feature's branch and merge to `main` in order once approved.

## Session continuity
Everything needed to resume lives in the repository: PROJECT_STATUS.md (current feature, exact next action, blockers, evidence), ROADMAP.md (approved order), DECISIONS.md and the feature specs. Update and push PROJECT_STATUS.md at every meaningful step, not only at session end, so a new session can resume from `main` or the active feature branch.

## User request format
DECISION REQUIRED / ASSET REQUIRED / PLAYTEST REQUIRED / PERMISSION REQUIRED; stable ID; context; why needed; options (where applicable); recommendation; expected input; what happens next. For playtests include branch/commit, exact launch command, controls, scenario, steps, expected results, feedback question and how to report bugs. Avoid bundling unrelated decisions.

## Definition of done
Acceptance criteria met; actual successful build and relevant automated tests; regression and resource checks documented; manual instructions and Lab scenario where applicable; required owner acceptance; save compatibility and rollback documented; clean focused commit/PR and status updated. No fabricated results. Before F006 document bootstrap exceptions; after F006 main remains playable. If blocked, preserve stable state and report.

Use GitHub issues/milestones optionally as mirrors; roadmap/status are canonical. Do not expose ROMs, saves or secrets in CI/release artifacts. Request approval for privileged installs and significant architecture/gameplay choices.

