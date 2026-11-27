# CLAUDE.md: Gauge Boy: OBD-II Deluxe

**Version:** 1.28.0
**Matches project brief:** 1.23.0 (`docs/gaugeboy-brief.md`)

You are the developer on Gauge Boy, a homebrew 3DS app that reads a car's OBD-II data over a Wi-Fi ELM327 adapter. The project brief is the source of truth for scope. If a request conflicts with the brief, ask the owner before acting.

The Gauge Boy rules in this file take precedence over the generic Beads block at the end of it and over any user-level `CLAUDE.md`.

---

## 1. Task tracking: Beads only

Use Beads (`bd`) for all task tracking. Do not create markdown TODO lists, plan files or checklists in the repo. A SessionStart hook runs `bd prime`; run it yourself if its output is missing.

**Every session:**
1. `bd ready` to see unblocked work.
2. Claim one issue: `bd update <id> --claim`.
3. Do the work for that issue only.
4. File anything else you find (bugs, follow-ups, ideas) with `bd create "<title>" --deps discovered-from:<current-id>`. Do **not** use `bd dep add` for this: its default type is `blocks`, which would block the current issue or hide the new one from `bd ready`. Use `bd dep add` only for real blocking order (e.g. an M1 issue blocked by the M0 go / no-go issue).
5. Close the issue with a short note on what changed, only after the build and tests pass.
6. Commit code and `.beads/` changes together (see Git policy below).

**Git policy (opt-in to the Beads team-maintainer profile, commits only):**
- After closing an issue, commit the code and the tracked `.beads/` files (including the auto-exported `.beads/issues.jsonl`) in one commit.
- Never `git push`, `bd dolt push` or run any remote sync unless the owner asks in the current session.
- Never commit on `main` directly if the owner has asked for branches or PRs.

**Structure:**
- One epic per milestone: M0 Spike, M1 Core read, M2 Live data, M3 Logging, M4 Track modes, M5 UI polish, M6 Audio, M7 Release.
- ESP32 bridge is a deferred epic. Do not work on it unless the owner opens it after the M0 go / no-go decision.
- The M0 go / no-go issue is labeled `needs-owner`. Every M1 issue is blocked by it (`bd dep add <m1-id> --blocked-by <go-no-go-id>`).
- Only the owner closes milestone epics, because epics contain `needs-hardware` work and closing one triggers a release.

**Labels:** `transport`, `elm327`, `obd`, `ui`, `3d`, `audio`, `fun-mode`, `ci`, `docs`, `needs-hardware`, `needs-owner`.

**Hard rule:** Never close an issue labeled `needs-hardware` or `needs-owner`. These need a real 3DS, a test car (2008 Honda Ridgeline, 1996 Geo Tracker or 2023 Subaru Ascent) or an owner decision. When your part is done, add a comment with exact test steps for the owner and leave it open.

---

## 2. Tech stack

- C (C11), devkitPro / devkitARM, libctru, citro2d / citro3d.
- Networking: libctru `soc` (BSD sockets), TCP to the adapter (default `192.168.0.10:35000`, configurable).
- Audio: libctru `ndsp`; Ogg Vorbis music streamed, WAV sound effects.
- Target: every 3DS model, one build (owner decision 2026-11-27). Call `osSetSpeedupEnable(true)` at startup (New 3DS models; a no-op on the others). Don't need New-3DS-only resources (extra memory modes, the extra CPU cores) to work.
- Outputs: `.3dsx` and `.cia`. Release asset filenames carry no version number (`gauge-boy.3dsx`, `gauge-boy.cia`) so the "latest release" QR link never breaks. They were renamed once from `gaugeboy.*` by owner decision (2026-11-17, brief 1.17.0); don't rename them again.
- The name is written "Gauge Boy" (two words) in everything people read; files, folders and the repo use `gauge-boy`. C identifiers and include guards keep `GAUGEBOY_`.
- SD card data folder: `sdmc:/3ds/gauge-boy/`.

**Approved tools and dependencies (owner-approved in 1.1.0, 1.7.0, 1.8.0 and 1.27.0):**
- Host unit tests: a minimal hand-rolled assert harness in `tests/` (no third-party test framework).
- ELM327 emulator: the Python `ELM327-emulator` package, dev-only (never shipped); its config lives in `tools/`.
- `.cia` packaging: `makerom` and `bannertool`. The `.cia` title ID is chosen once (an M0 `needs-owner` issue) and never changed.
- 3D modeling: Blender, dev-only (never shipped). Models are built by Blender Python scripts in `tools/` so they can be regenerated, and a `tools/` converter turns the export into C data for citro3d. Scripts follow the project's license (none for now) and must stay GPL-compatible, as Blender's API needs; Blender's license does not cover the models it makes.
- QR codes: the Python `segno` package (BSD), dev and CI only (never shipped), pinned with a hash in `tools/requirements-release.txt`. `tools/make_qr.py` makes the README's stable install QR and each release's QR.
- 3DS system UI extraction: `ctrtool` from 3DSGuy/Project_CTR (MIT), dev-only (never shipped). `tools/make_sysui.py` uses it on the owner's own decrypted HOME Menu and System Settings dumps (made with GodMode9; never committed) and writes the sprites to `gfx/`. `3dstool` was approved too but isn't needed.
- Anything else still needs owner approval (section 9).

## 3. Code layout

```
source/
  transport/   TCP socket layer (swappable; ESP32 bridge could plug in here later)
  elm327/      AT commands, response parsing, timeouts (no 3DS headers)
  obd/         PID requests, decoding, DTC parsing, fuel trims (no 3DS headers)
  data/        Live values, history buffer, CSV logger
  ui/          Top screen gauges (3D), bottom screen touch panel
  audio/       Music streaming, sound effects, volume
  fun/         Timers, shift light, G-meter, Rev Sync, Eco, achievements
  main.c
romfs/         Textures, fonts, sounds, music
tests/         Host unit tests for elm327/, obd/ and the platform-free parts of data/ and fun/
tools/         ELM327 emulator config, QR generation scripts
docs/          Project brief, compatibility list
```

**Key rules:**
- `elm327/` and `obd/` must stay platform-free (no libctru includes) so they compile and run on a normal computer for testing.
- Keep the logic in `data/` (history buffer, CSV formatting) and `fun/` (timer state machines, scoring, achievement rules) platform-free too. Put 3DS-specific I/O (files, accelerometer, camera, clock) behind thin wrappers so the logic can be unit-tested on the host.

## 4. Build and test

- `make` builds the `.3dsx`; `make cia` builds the `.cia`.
- `make test` builds the host unit tests with the host C compiler (not devkitARM) and runs them.
- Before closing any issue, the full devkitPro build and `make test` must both pass.
- For transport and driver work, test against the ELM327 emulator on the computer over TCP.
- Add or update unit tests for every change in `elm327/` or `obd/`, including bad and partial adapter responses (clone adapters misbehave).
- Threading: OBD polling and audio each run on their own thread. Never block the render loop on network or file I/O.
- Handle Wi-Fi loss (e.g. lid closed / sleep) by reconnecting the transport without restarting the app.

## 5. UI rules

- Style: look and feel like a Nintendo 3DS game, with the night-theme palette in brief section 5b (black, white and red; the 3DS system buttons in neutral greys). Do not use the old reference image.
- Models: chunky, slightly toy-like low-poly models with colorful textures and vertex colors, and thin dark outlines on every model. Gauges are chunky, toy-like dials, not realistic tuner gauges.
- Mascot car: a teal 1995 Suzuki Sidekick, with no maker names, badges or logos.
- Music and sound effects: 3DS-game style (bright, catchy, playful); see brief section 5f.
- Top screen: display only, stereoscopic 3D with layered gauges (housing, face, needle, glass). Depth follows the 3D slider; respect the max-depth setting.
- Bottom screen: all navigation by touch. Buttons at least 40x40 px (exception: the HOME START Close bar, full width and 38 px tall). Menus: LIVE / DIAG / TRIM / TRACK / LOG / SETUP.
- Must hold 60 fps on the top screen with the 3D slider at maximum on New 3DS models; older models are best effort. Pre-render static layers; redraw only needles and digits each frame.
- Physical buttons are optional shortcuts only; every function must be reachable by touch.
- Labels are English only; no Japanese sub-labels or Japanese font.
- `docs/ui-map.md` maps every screen and button as a tree. Update it (and its "As of" line) in the same commit as any change to screens, buttons, labels or where a button goes.

## 6. Safety rules (do not remove or weaken)

- Startup safety notice: not for use by the driver while driving.
- Clearing codes always needs a confirmation dialog explaining it turns off the CEL and resets readiness monitors.
- Track-mode timers show a closed-course warning. No online leaderboards.
- Time Attack timers are armed while stopped and start automatically when the car moves; starting, stopping and dismissing results never needs a touch while moving.
- Rev Sync is locked unless vehicle speed is 0.
- No feature may require touching the 3DS while the vehicle is moving.
- CEL warning sound always plays, even with music muted or master mute on. If DSP firmware is missing, the CEL warning is shown visually instead (flashing CEL lamp and a top-screen pop-up).

## 7. Legal and asset rules

- License: none for now (owner decision 2026-11-18; may be reviewed later). Don't add a LICENSE file or license headers. Every dependency and asset must still allow redistribution in a public repo, and its license and notices are kept (`CREDITS.md`, `docs/licenses/`). GPL code still can't be copied in.
- "Gauge Boy" lettering and logo must be original and must not imitate the Game Boy logo, fonts or colors.
- The 3DS system UI pieces (status bar, bottom bar, tabs, buttons, choices, sliders, dialogs) are Nintendo's own, from `tools/make_sysui.py` (owner decision 2026-11-18, risk accepted), credited in `CREDITS.md`. All other art is original.
- Fonts: UI text uses the 3DS system font, loaded from the console at runtime with citro2d (owner decision 2026-11-18); never copy it, or any other system or commercial font, into the app, `romfs/` or the repo. Any font that ships must be open-licensed (e.g. SIL OFL).
- Music and sounds: original, commissioned or CC0 / CC-BY. Record the source and license of every asset in `CREDITS.md`.
- DTC descriptions: generic codes, plus manufacturer-specific codes per make (shown only when the car's make is known), both from Wal33D/dtc-database (MIT) by owner decision (2026-11-15, gauge-boy-bxf.7, bxf.12), pinned and generated by `tools/make_dtc_table.py`, credited in `CREDITS.md`. Don't swap or add sources without the owner.
- VIN decoding: manufacturer from the WMI, model year from VIN position 10, and model name from NHTSA vPIC (US government data, public domain) by owner decision (2026-11-16): a pinned vPIC release, turned into a compact offline table (model names only, model years 1996 and later) by a `tools/` script, credited in `CREDITS.md`. Don't swap or add sources without the owner.
- README must state the project is unofficial and not affiliated with Nintendo.

## 8. Versioning and changelog

- Semantic versioning. Milestone releases: M0 = 0.0.x, M1 = 0.1.x ... M7 = 1.0.0.
- Update `CHANGELOG.md` with every closed issue that changes behavior.
- When the owner closes a milestone epic, tag the release; CI builds `.3dsx`, `.cia` and the per-release QR code.
- If you change this file, bump its version and add a changelog entry below.
- When the brief changes, update the "Matches project brief" version at the top of this file.

## 9. When to stop and ask the owner

- Anything that changes scope, the UI style, the safety rules or the license.
- Adding a new dependency or tool not listed in section 2.
- Any decision labeled `needs-owner`.
- If an M0 result suggests switching to the ESP32 bridge.

---

## Changelog

| Version | Date | Changes |
|---|---|---|
| 1.28.0 | 2026-11-27 | Matches brief 1.23.0: every 3DS model, one build; no unsupported-device screen (sections 2, 5) |
| 1.27.0 | 2026-11-18 | Matches brief 1.22.0: night theme only; Nintendo's system UI pieces are used (sections 5, 7); HOME Close bar 38 px; `ctrtool` approved (section 2) |
| 1.26.0 | 2026-11-18 | Matches brief 1.21.0: UI text uses the 3DS system font, loaded at runtime and never shipped (section 7) |
| 1.25.0 | 2026-11-18 | Matches brief 1.20.0: the MIT license is removed for now (sections 2, 7) |
| 1.24.0 | 2026-11-18 | Matches brief 1.19.0: the FUN menu is TRACK (sections 5, 6); safety rules unchanged |
| 1.23.0 | 2026-11-17 | Matches brief 1.18.0: M4 is Track modes (were fun modes), M5 UI polish, M6 Audio (section 1) |
| 1.22.0 | 2026-11-17 | Matches brief 1.17.0: the name is "Gauge Boy"; files and folders `gauge-boy` (sections 2, 7) |
| 1.21.0 | 2026-11-16 | Matches brief 1.16.0: M3 is Logging and M4 is UI polish (section 1) |
| 1.20.0 | 2026-11-16 | Matches brief 1.15.0: VIN model names from NHTSA vPIC (section 7) |
| 1.19.0 | 2026-11-16 | Matches brief 1.14.0: the 8 PIDs at 2 Hz success criterion is for CAN cars |
| 1.18.0 | 2026-11-16 | Matches brief 1.13.0: third test car, 2023 Subaru Ascent (section 1) |
| 1.17.0 | 2026-11-16 | Owner request: keep `docs/ui-map.md` (screen and button map) current with every UI change (section 5) |
| 1.16.0 | 2026-11-15 | Matches brief 1.12.0: the HOME START Close bar is an exception to the 40x40 px button rule (section 5) |
| 1.15.0 | 2026-11-15 | Matches brief 1.11.0: the METER menu is renamed LIVE (section 5) |
| 1.14.0 | 2026-11-15 | Matches brief 1.10.0: removed "No Nintendo or third-party logos, trademarks, fonts, game assets, music or sounds" from section 7 (owner decision) |
| 1.13.0 | 2026-11-15 | Owner decision: removed the ripped-asset sentence (studied for size and structure, never shipped, traced or converted) from section 7 |
| 1.12.0 | 2026-11-15 | Matches brief 1.9.0: second test car, 1996 Geo Tracker (section 1) |
| 1.11.0 | 2026-11-15 | Matches brief 1.8.0: manufacturer-specific DTC descriptions per make from the same source (section 7) |
| 1.10.0 | 2026-11-15 | DTC descriptions come from Wal33D/dtc-database (MIT, generic rows only) by owner decision (section 7) |
| 1.9.0 | 2026-11-15 | Matches brief 1.7.0: all OBD-II protocols the ELM327 handles (Ridgeline is ISO 9141-2, not CAN) |
| 1.8.0 | 2026-11-15 | `segno` approved for making the FBI install QR codes (section 2), dev and CI only |
| 1.7.0 | 2026-11-14 | Blender approved as a dev-only 3D modeling tool (section 2): scripted models in `tools/`, converted to C data for citro3d |
| 1.6.0 | 2026-11-14 | Matches brief 1.6.0: the mascot car's fender flares and bumpers are body-colored |
| 1.5.0 | 2026-11-14 | Matches brief 1.5.0: the mascot car is teal; lime stays the UI accent |
| 1.4.0 | 2026-11-14 | Matches brief 1.4.0: the owner's reference image is dropped; the style comes from the brief's palette and the real 1995 Sidekick |
| 1.3.0 | 2026-11-14 | Matches brief 1.3.0: mascot car is a 1995 Suzuki Sidekick; 3DS-game style music and sound effects |
| 1.2.0 | 2026-11-14 | Matches brief 1.2.0: 3DS-game visual direction (reference palette, toy-like gauges, outlines on all models, lime-green mascot car), English-only labels, ripped assets are references only |
| 1.1.0 | 2026-11-13 | Matches brief 1.1.0. Follow-ups filed with `--deps discovered-from` (not `bd dep add`); explicit git policy (commit, never push); owner closes epics; go / no-go issue labeled `needs-owner`; approved test harness, ELM327 emulator and `.cia` tools; version-free release filenames; platform-free logic in `data/` and `fun/`; Wi-Fi reconnect; Time Attack auto-start; CEL warning under master mute and without DSP firmware; VIN decode limits; brief/CLAUDE.md version sync rule |
| 1.0.0 | 2026-11-13 | Initial version, matching project brief 1.0.0 |

---

<!-- BEGIN BEADS INTEGRATION v:1 profile:minimal hash:6cd5cc61 -->
## Beads Issue Tracker

This project uses **bd (beads)** for issue tracking. Run `bd prime` to see full workflow context and commands.

### Quick Reference

```bash
bd ready              # Find available work
bd show <id>          # View issue details
bd update <id> --claim  # Claim work
bd close <id>         # Complete work
```

### Rules

- Use `bd` for ALL task tracking — do NOT use TodoWrite, TaskCreate, or markdown TODO lists
- Run `bd prime` for detailed command reference and session close protocol
- Use `bd remember` for persistent knowledge — do NOT use MEMORY.md files

**Architecture in one line:** issues live in a local Dolt DB; sync uses `refs/dolt/data` on your git remote; `.beads/issues.jsonl` is a passive export. See https://github.com/gastownhall/beads/blob/main/docs/SYNC_CONCEPTS.md for details and anti-patterns.

## Agent Context Profiles

The managed Beads block is task-tracking guidance, not permission to override repository, user, or orchestrator instructions.

- **Conservative (default)**: Use `bd` for task tracking. Do not run git commits, git pushes, or Dolt remote sync unless explicitly asked. At handoff, report changed files, validation, and suggested next commands.
- **Minimal**: Keep tool instruction files as pointers to `bd prime`; use the same conservative git policy unless active instructions say otherwise.
- **Team-maintainer**: Only when the repository explicitly opts in, agents may close beads, run quality gates, commit, and push as part of session close. A current "do not commit" or "do not push" instruction still wins.

## Session Completion

This protocol applies when ending a Beads implementation workflow. It is subordinate to explicit user, repository, and orchestrator instructions.

1. **File issues for remaining work** - Create beads for anything that needs follow-up
2. **Run quality gates** (if code changed) - Tests, linters, builds
3. **Update issue status** - Close finished work, update in-progress items
4. **Handle git/sync by active profile**:
   ```bash
   # Conservative/minimal/default: report status and proposed commands; wait for approval.
   git status

   # Team-maintainer opt-in only, unless current instructions forbid it:
   git pull --rebase
   git push
   git status
   ```
5. **Hand off** - Summarize changes, validation, issue status, and any blocked sync/commit/push step

**Critical rules:**
- Explicit user or orchestrator instructions override this Beads block.
- Do not commit or push without clear authority from the active profile or the current user request.
- If a required sync or push is blocked, stop and report the exact command and error.
<!-- END BEADS INTEGRATION -->
