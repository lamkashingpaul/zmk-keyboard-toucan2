# Changelog

Notable changes to this fork. Entries are dated rather than versioned, since the repo ships firmware
builds rather than releases.

## 2026-12-15: Eyelash preferences and short layer names

### Added

- NKRO and BLE passkey entry on the central (left) half.
- 8 ms press/release debounce and +8 dBm BLE transmit power on both halves, matching the Eyelash Corne.

### Changed

- Layer names GAL/SYM/NUM. The status screen fits at most five characters of a layer name.

## 2026-12-15: Galium layout

### Changed

- `config/toucan.keymap` now carries the owner's daily layout from the Eyelash Corne: GALIUM base with
  home-row mods, SYMBOL, NUMBER, NAV and FN layers, the NAV+NUMBER tri-layer, and the Esc/Del/Backspace/
  Enter/caps-word/Caps Lock combos, all remapped to Toucan positions. Nothing is bound on the outer pinky
  columns, which the 36-key build lacks.
- Layers are ordered around the stock trackpad processors: touch turns on layer 4, and layers 1–2 scroll.

### Not carried over

- QWERTY, GAMING and G NUM: a QWERTY base would have to sit on a scroll layer.
- The soft-off combo: the existing 60-minute idle deep sleep already powers the keyboard down when
  left alone, and wakes on any key.
- The Eyelash centre-key mouse controls: the trackpad replaces them.

## 2026-12-14: Port to ZMK 0.4 pre-release (Zephyr 4.1)

### Changed

- ZMK, `zmk-rgbled-widget` and the build workflow are pinned to `main` commits, because `v0.4` is not tagged yet.
- Board is now `xiao_ble//zmk` (the Zephyr 4.1 HWMv2 name for `seeeduino_xiao_ble`).
- The custom status screen is ported from LVGL 8 to LVGL 9. Two unused canvas-sized buffers are removed,
  freeing ~48 KB of RAM.
- CI firmware is named `toucan2-firmware`, with per-half file names, so it no longer collides with other
  keyboards' `firmware.zip`.
- Studio locking is disabled on the left half.

### Fixed

- Declared the NFC pins (P0.09/P0.10) as GPIO in devicetree. Two matrix columns use them, and nothing in the
  firmware ever set them; they only worked because the chip's UICR already had the pins switched.
