# CLI connection refactor — analysis

> Status: **analysis, not started; postponed on 2026-12-16** until the Android port settles
> the `ConnectionController` API (2026-12-08; tracked as TN19 in `.local/TODO.md`,
> and in "Future milestones" of `docs/project/PLANNING.md`). Follows TN18, which moved
> the GUI's connection orchestration to core (`zowi::ConnectionController`, see
> `docs/project/CONNECTION_CONTROLLER.md`). Recommended to start **after the Android
> port has settled the ConnectionController API**, so the API changes only once.

## Table of contents

- [Why](#why)
- [What the CLI duplicates today](#what-the-cli-duplicates-today)
- [Why not move the whole CLI to ConnectionController](#why-not-move-the-whole-cli-to-connectioncontroller)
- [Proposal, in order of value](#proposal-in-order-of-value)
- [Risks and testing](#risks-and-testing)
- [Open questions](#open-questions)

## Why

The GUI and the Android app now share one implementation of the robot connection.
The CLI still has its own copy of the identity and firmware rules, so its behaviour
can drift from the apps (timings, identity check, battery handling during a flash).

## What the CLI duplicates today

Of the core connection pieces, the CLI only reuses `MessageParser`, `RobotState` and
`FirmwareInstaller`. The rest is its own:

| In the CLI | Core equivalent |
|------------|-----------------|
| Identity polling: `pollRobotState`, `waitForRobotIdentity`, `waitForRobotReady`, `waitForAppId` (`src/cli/cli_util.cpp`), with global state `g_*` under a mutex (`src/cli/cli_state.cpp`) | `RobotLink` |
| USB identity check: `usbIdentityOk` (`src/cli/cli_commands.cpp`) | The verification in `RobotLink` (`onConnected(verifyName)`) |
| Flash sequence: `installFirmwareToPairedZowi` (battery wait and confirmation, stable reconnection within 10 s) | `FirmwareRestore` |
| Backend choice: `prepareFlashBackend` | `TransportManager` and the selection in `ConnectionController` |

## Why not move the whole CLI to ConnectionController

- `ConnectionController` is a state machine for a long-lived app: availability poll
  every 2.5 s, situation, hotplug, automatic reconnection, Standby. Most CLI commands
  are one-shot and blocking: connect, do one thing, exit.
- The CLI has its own platform needs: on Linux, flashing over Bluetooth binds
  `/dev/rfcomm0` (`rfcomm bind`, needs `cap_net_admin`); each command has its own
  texts and exit codes, which scripts and the black-box tests rely on.

## Proposal, in order of value

1. **Flashing through `FirmwareRestore`** (`restore`, `alarm`, `adivinawi`). The most
   valuable step: the CLI and the apps run the same sequence with the same timings.
   The `rfcomm` binding stays as a CLI platform service (its `Env` actions).
2. **Identity through `RobotLink`** in `connect`, `status`, `rename` and `shell`,
   replacing the CLI's own polling and most of the `g_*` globals. Needs a `Scheduler`
   for the CLI: the GUI's `QtScheduler`, or a small one driven by `processEvents()`.
3. **Optional: `shell` on `ConnectionController`.** The shell is the only long-lived
   command, so the full controller fits it (reconnection, situation, low battery).

## Risks and testing

- The fine behaviour of the CLI changes: timings, messages, exit codes. Keep the
  current texts and codes as the contract.
- The black-box tests only cover the robot-less cases. Each step needs a manual pass
  of `src/cli/tests/bt` and `src/cli/tests/usb` with a real robot (connect, status,
  rename, restore / alarm / adivinawi over Bluetooth and USB, shell).
- Windows: the CLI's Windows paths (WinRT Bluetooth, COM ports) must keep working;
  check with `run-cli-blackbox-win.sh` and a manual run.

## Open questions

- Scheduler for the CLI: reuse `QtScheduler` (move it out of `src/gui`) or write a
  small CLI one?
- Should the CLI keep its own exit codes for every failure the core reports, or map
  them from `ConnectionError` / `RestoreResult`?
- Step 3 (shell on the full controller): worth it, or is `RobotLink` enough there?
