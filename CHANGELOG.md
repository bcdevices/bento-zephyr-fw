# Changelog

All notable changes to this firmware are listed here.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).
Dates are the dates of the tagged commits.

## [Unreleased]

### Fixed

- The USB port no longer drops after about 2 seconds without data. The USB
  driver mistook a quiet connection for a dead one and reconnected, which closed
  the shell in the middle of `bento buzzer play`. (BZF-3)

## [1.0.5] - 2026-12-31

### Changed

- The Bento app image is now named `BZF_CMP-480_<git tag>.hex`, for example
  `BZF_CMP-480_v1.0.5.hex`. It was `bento_app.hex`. The other image names are
  unchanged, and earlier releases keep their original file names. (CMP-480)
- `app` and `blinky` report version 1.0.5. Firmware behavior is unchanged from
  1.0.4.

### Added

- This changelog.

## [1.0.4] - 2026-12-01

### Fixed

- `blinky` on the NUCLEO-F439ZI and NUCLEO-L011K4: a debug probe can now connect
  while the processor sleeps. Before, tools such as STM32_Programmer_CLI could
  fail with "Unable to get core ID". This uses slightly more sleep current.

## [1.0.3] - 2026-11-19

> **Note:** v1.0.3 was first tagged without a version bump, so early copies
> report 1.0.2. The tag was moved to a corrected commit the same day, and the
> images now on the release were rebuilt from it.

### Added

- The Bento app can play tunes on the buzzer with `bento buzzer play`. It takes a
  tune in RTTTL ringtone format, or one of two built-in songs: Twinkle Twinkle
  (`twinkle`) and Ode to Joy (`ode`). (BZF-3)
- Tests for the tune parser that run on a computer, without a board
  (`make test`). (BZF-3)
- README section on the Bento app's shell commands.

## [1.0.2] - 2026-11-11

### Added

- `blinky` runs on more demo boards, including the NUCLEO-F439ZI and
  NUCLEO-L011K4. Releases now include images for both.
- `BLINKY_SHELL` build option to choose how `blinky` accepts its `version`
  command: over USB or over a serial port (UART).

### Fixed

- A GitHub build failure caused by the Zephyr toolchain not being selected
  explicitly.

## [1.0.1] - 2026-11-02

### Changed

- The board previously called Bento2 is now simply `bento`.

### Removed

- Support for the original Bento board, and the separate `bento2` board name.

## [1.0.0] - 2026-08-11

First tagged release.

### Added

- Support for the Bento and Bento2 boards (RP2350B).
- Bento demo app with shell commands for the buzzer, the RGB LED and the
  environmental sensor.
- `blinky`, a simple app that cycles the RGB LED, and `blinky_solid`, a variant
  for testing.
- Command shells over USB in the app and `blinky`.
- Version numbers for the app and `blinky`, readable from their shells.
- GitHub build that attaches the firmware images to each release.

### Fixed

- USB connections that could lock up or stop passing data, through patches to
  Zephyr's USB drivers.
- RGB LED control and color order.

[1.0.5]: https://github.com/bcdevices/bento-zephyr-fw/compare/v1.0.4...v1.0.5
[1.0.4]: https://github.com/bcdevices/bento-zephyr-fw/compare/v1.0.3...v1.0.4
[1.0.3]: https://github.com/bcdevices/bento-zephyr-fw/compare/v1.0.2...v1.0.3
[1.0.2]: https://github.com/bcdevices/bento-zephyr-fw/compare/v1.0.1...v1.0.2
[1.0.1]: https://github.com/bcdevices/bento-zephyr-fw/compare/v1.0.0...v1.0.1
[1.0.0]: https://github.com/bcdevices/bento-zephyr-fw/releases/tag/v1.0.0
