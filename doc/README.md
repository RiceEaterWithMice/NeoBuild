# Project conversation and development archive

This folder preserves the available project conversation history, working memory, engineering decisions, and implementation progress for NeoBuild.

## Documents

- CONVERSATION_ARCHIVE.md — chronological reconstruction of relevant conversations, decisions, questions, and actions.
- PROJECT_MEMORY.md — retained project context, architecture goals, coding preferences, edition compatibility decisions, and cross-project continuity notes.
- DUKE3D_SESSION_HANDOFF_2026-12-02.md — current PR #10/#11 status, shareware/retail/Atomic audio behavior, CI regression evidence, next actions, and the automatic-merge guideline.
- PROGRESS.md — repository milestones, completed work, pull requests, CI results, current branch state, and next actions.
- RENDERING_INVESTIGATION.md — screenshot observations, source-level findings, renderer fixes, performance work, and remaining visual limitations.
- DUKE3D_MUSIC.md — map-to-MIDI manifest format and music playback integration.
- DUKE3D_ART_ANIMATIONS.md — ART animation metadata and the intentional 4894 -> 4895 empty-frame exception.

## Archive coverage and provenance

Updated on 2026-12-02 from repository state, GitHub PR/CI evidence, messages visible in the active conversation, and project memory/context available in this session.

This is a faithful reconstruction and engineering handoff, not a verbatim export of every historical ChatGPT message. Earlier conversations represented only by summaries are recorded as summaries. Exact user requests are quoted only where their wording was available. Unavailable historical messages have not been fabricated.

The notes distinguish changes confirmed in the repository or GitHub, findings inferred from source inspection, and items that still require runtime testing with original game data.

## Current repository snapshot

- Repository: https://github.com/RiceEaterWithMice/NeoBuild
- Default branch: main
- Main SHA observed on 2026-12-02: 8364765eec6a44882a47d68237eaf92cbe27b8e7 (CI log/digest publication commit; parent is the PR #10 merge).
- PR #7 — documentation archive — merged; merge commit: 2c59371d3d0a472e8db8059772aac11691d03ccb.
- PR #10 — Duke3D shareware edition compatibility — merged; merge commit: fe787fc3bd7480737a37071384401b77cb01dd4f.
- PR #11 — edition-specific weapon audio — open on branch fix/duke3d-edition-weapon-audio, head d02879c6f824ab95b343f3515258b8df15f77709.
- PR #11 Windows CI run 46800097691 failed its CTest step in all four x86/x64 Debug/Release configurations because duke3d_shareware_module_smoke could not initialize E1L1.MAP. Do not merge until fixed and green.

The archive was originally introduced by PR #7 and is already merged. This update extends that archive with the latest PR history and merge policy.

For future work, update the relevant document whenever a significant decision, implementation, regression, test result, or remaining limitation changes.
