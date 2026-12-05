# pinoise agent rules

Keep code and comments short, concise and human readable. No title for a single paragraph.

## Code

- Change files with the Edit and Write tools only, never with shell or Python scripts. Shell is for builds and tools.
- Single source of truth: every number, rule and description is defined once. Other places reference it by name or link, in code, comments and docs. If two files need one value, derive it or check it at build or run time.
- Justify every numeric constant with a comment: the derivation or constraint, never an arbitrary value.
- Everything tuned by ear lives in `tuning.h`, and only that. System constants and math stay with their code.

## Docs

Update the docs whenever things change.

- `docs/datasheets/`: we already have the Pico 2 and RP2350 datasheets. Read those; don't fetch them from the web.
- `docs/plan.md`: record what is implemented and any new planned work.
- `README.md`: follow the rules below.

## README

The README is an introduction for someone finding the project. Keep it high level: description, supported hardware, build, use.

The "Status" section is a list of currently supported features and HW. Update it whenever either changes. Plans, milestones and design detail belong in `docs/`.
