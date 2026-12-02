# Project conversation and development archive

This folder preserves the available project conversation history, working memory, engineering decisions, and implementation progress for NeoBuild.

## Documents

- CONVERSATION_ARCHIVE.md — chronological reconstruction of relevant conversations, decisions, questions, and actions.
- PROJECT_MEMORY.md — retained project context, architecture goals, coding preferences, and cross-project continuity notes.
- PROGRESS.md — repository milestones, completed work, pull requests, CI results, current branch state, and next actions.
- RENDERING_INVESTIGATION.md — screenshot observations, source-level findings, renderer fixes, performance work, and remaining visual limitations.
- DUKE3D_MUSIC.md — map-to-MIDI manifest format and music playback integration.
- DUKE3D_ART_ANIMATIONS.md — ART animation metadata and the intentional 4894 -> 4895 empty-frame exception.

## Archive coverage and provenance

Prepared on 2026-12-01 from repository state, messages visible in the active conversation, and project memory/context available in this session.

This is a faithful reconstruction and engineering handoff, not a verbatim export of every historical ChatGPT message. Earlier conversations represented only by summaries are recorded as summaries. Exact user requests are quoted only where their wording was available. Unavailable historical messages have not been fabricated.

The notes distinguish changes confirmed in the repository or GitHub, findings inferred from source inspection, and items that still require runtime testing with original game data.

## Current repository snapshot

- Repository: https://github.com/RiceEaterWithMice/NeoBuild
- Default branch at archive time: main
- Main SHA observed during archive preparation: 7aafcbfcd8c988b396557eff090242149f019c0a
- Main SHA observed during the gameplay-rendering follow-up: 627c0934d955da0886535989f3572b471e33929a
- Gameplay/rendering follow-up branch: fix/duke3d-runtime-rendering
- Duke3D rendering fixes: PR #6, open and not merged at archive time.
- Rendering-fix CI: run 46753238353, successful on all four Windows configurations.

For future work, update the relevant document whenever a significant decision, implementation, regression, test result, or remaining limitation changes.


The documentation archive is proposed in [PR #7](https://github.com/RiceEaterWithMice/NeoBuild/pull/7) on branch docs/session-archive-and-project-memory. The initial archive commit is 5be176ad16dff0efbf42279d510b94d8d6626b68.
