# Project Status and Android Comparison

> Review dated 2026-12-01. This is a snapshot based on the code and
> documentation, not a new end-to-end hardware verification. The live roadmap
> is [PLANNING.md](../docs/project/PLANNING.md); connection test status is maintained in
> [TRANSPORT_HOWTO.md](../docs/project/TRANSPORT_HOWTO.md#6-test-checklist-casuistics).

## Table of contents

- [Overview](#overview)
- [Milestones M1–M12](#milestones-m1m12)
- [Comparison with ZowiAppReborn](#comparison-with-zowiappreborn)
  - [Desktop additions](#desktop-additions)
  - [Differences to consider](#differences-to-consider)
- [Outstanding Work and Risks](#outstanding-work-and-risks)
- [Documentation and Planning Discrepancies](#documentation-and-planning-discrepancies)
- [Verification Boundaries](#verification-boundaries)

## Overview

ZowiDesktop covers most of the principal activities in ZowiAppReborn and adds
desktop-specific capabilities. Implementation, automated coverage and
verification with a real robot are different things: a milestone marked done
does not imply that every combination of platform, connection and screen has
been tested.

## Milestones M1–M12

| Milestones | State observed in the review |
|---|---|
| M1–M3 | Desktop application, languages, Linux and Windows builds, packaging and release tooling exist. Release workflows are manually triggered, not triggered by a tag. |
| M4–M6 | Bluetooth and USB, firmware flashing, connection management and gamepad are implemented. The wizard offers a connection choice when both are available; several connection scenarios still need checking. |
| M7–M9 | Calibration, mouth and gesture controls, the mouth editor and educational projects are implemented. The catalog contains 11 projects. |
| M10–M11 | Memory, Draw the mouths, Timeline, local ranking and optional online ranking are implemented. Timeline saves and restores its sequence; a playback issue remains to be verified. |
| M12 | Achievements, renaming improvements and the wizard connection choice are implemented. M12 remains in progress. |

## Comparison with ZowiAppReborn

Both applications have a connection wizard, gamepad, calibration, mouth and
gesture controls, mouth editor, projects, achievements, Memory, Draw the
mouths and Timeline. This is a comparison of the principal flows, not a claim
of complete feature parity.

### Desktop additions

- USB/serial connection alongside Bluetooth, including a choice when both are
  available during registration.
- Linux and Windows desktop applications and a CLI.
- A global ranking shared by the three games, multiple numbered players and
  an optional online ranking. Android used separate per-game rankings.
- Draw the mouths can be played without a connected robot and can show a
  configurable on-screen target.
- Per-installation configuration layers and switches for achievements and
  content locking. Achievements themselves also exist in Android.

See [RANKING_HOWTO.md](../docs/project/RANKING_HOWTO.md),
[ACHIEVEMENTS_HOWTO.md](../docs/project/ACHIEVEMENTS_HOWTO.md) and
[CONFIG_HOWTO.md](../docs/project/CONFIG_HOWTO.md).

### Differences to consider

- **Zowi Runner:** Android has a control screen with buttons, a timer and
  steering by accelerometer. No equivalent screen was found in Desktop. It is
  a mobile-oriented interaction; whether and how to adapt it is undecided.
- **Memory:** Desktop uses a different movement for one of the four buttons,
  has fixed speed and does not include the robot's name in the help text.
  These are documented differences, not necessarily defects; see
  [SCREEN_GAME_MEMORY.md](../docs/project/screens/SCREEN_GAME_MEMORY.md).
- **Project history:** a global action in Settings to clear all project
  progress is not wired. The completion mark of an individual project can be
  cleared from that project.

## Outstanding Work and Risks

The roadmap and the transport checklist remain the sources of truth for
priorities and test status. The following findings give context to that work:

1. **Timeline:** a sequence ending in a movement may not finish or record its
   score. This is recorded as TB12 in [TODO.md](TODO.md); it needs
   reproduction with a robot.
2. **USB registration with both connections available:** the rename screen's
   USB mode is derived from availability rather than the chosen connection
   ([main.qml](../src/views/main.qml)). It may therefore use the wrong
   timeout/fallback if the robot does not acknowledge the rename.
3. **Connection and forget flows:** cancellation, reconnection, multiple serial
   ports, identity conflicts and failed unpairing need the checks listed in
   [TRANSPORT_HOWTO.md](../docs/project/TRANSPORT_HOWTO.md#6-test-checklist-casuistics).
   In particular, D2 describes a pending expected result, not a confirmed
   implementation.
4. **Update check:** Settings checks stable versions manually and provides
   update instructions. Linux checks read EduTicTac's amd64 Jammy/Noble indices
   over HTTPS without verifying APT signatures; AppImages on other bases check
   GitHub instead.
5. **Current mouth:** the stock firmware cannot report the live LED matrix.
   The planned Desktop firmware and editor integration are described in
   [FW_DESKTOP.md](../docs/firmware/FW_DESKTOP.md), but are not implemented. Opening
   the editor must also avoid sending an empty grid before reading the mouth.
6. **Other planned work:** robot button reading in core, additional content,
   games and sounds, project and game CLI commands, and a settings editor for
   the configuration layers. See [PLANNING.md](../docs/project/PLANNING.md) and [TODO.md](TODO.md).
7. **Privacy:** the policy is drafted but awaits review
   ([PRIVACY.md](../docs/project/PRIVACY.md)).

## Documentation and Planning Discrepancies

These are observations from this review, not changes to the roadmap:

- M5 describes transport selection in Settings; the current choice is in the
  wizard. M6's automatic-switching wording should distinguish backend selection
  from the registered transport, which remains bound until the robot is forgotten.
- M10 says Timeline persistence is deferred, but the sequence is saved and
  loaded by [TimelineController.cpp](../src/gui/controllers/TimelineController.cpp).
- Resolved after this review: M12's APT item is checked in [PLANNING.md](../docs/project/PLANNING.md),
  [SCREEN_PROJECTS.md](../docs/project/screens/SCREEN_PROJECTS.md) no longer calls the project firmware
  install pending, and [SCREEN_SETTINGS.md](../docs/project/screens/SCREEN_SETTINGS.md) no longer calls
  achievement deletion a stub.
- [TODO.md](TODO.md) item TN9 asks for privacy information in the README, which now
  includes information and a link to the policy. Whether that satisfies the
  item still needs a decision.

## Verification Boundaries

Core and CLI tests exist; the GUI has controller and update-check unit tests, but no automated suite for the screens. Hardware tests
are opt-in and not run by CI; the review did not repeat them or validate the
current deployment of the online ranking. See [TESTING.md](../docs/project/TESTING.md). Existing
checklist marks were not changed by this review.
