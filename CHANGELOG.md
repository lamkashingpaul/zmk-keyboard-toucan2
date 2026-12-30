# Changelog

Notable changes to this fork. Entries are dated rather than versioned, since the repo ships firmware
builds rather than releases.

## 2026-12-30: Faster first touch on the trackpad

### Changed

- The trackpad no longer drops to its slowest scan rate after about 35 seconds without a touch, so the first
  touch after a pause responds in about 80 ms instead of up to 640 ms. By the chip's datasheet this costs about
  0.3 mA while the right half is awake, or roughly 2% of a 150 mAh battery per working day. The 60 minute deep
  sleep still turns the trackpad off. Only the right half needs this firmware.

## 2026-12-30: Bluetooth keys on FN

### Changed

- The Bluetooth slot keys and the key that erases all pairings moved from NUM's left hand to FN's right hand:
  slots 0-4 on the home row, erase on the bottom pinky key. NUM is on while Tab is held, so a slow Tab followed
  by a letter could switch to an empty slot and drop the connection, or erase every pairing. FN needs Tab and
  Space held together. Only the left half needs this firmware.

## 2026-12-27: Charging bolts

### Added

- The status screen shows a bolt under each half's battery level while that half is charging. It follows the
  charger itself rather than the USB cable, so it goes away when the battery is full, and it does not appear
  while the charger is idle. The right half reports its charging state to the left over Bluetooth, so both
  halves need this firmware.

## 2026-12-27: Live battery level on USB

### Changed

- Each half keeps updating its battery level once a minute while it is plugged in, and once when it is
  plugged in or unplugged. Before, the reading stopped after 30 seconds without a touch on that half, so the
  screen could show an old level for hours while charging. On battery nothing changes.

## 2026-12-15: Deep sleep freeze

### Fixed

- After an hour untouched, the left half froze instead of going to sleep: the screen stayed on the normal
  status, keys did nothing, the host lost the connection, and only the power switch brought it back. The
  screen update made just before sleep ran outside the display's own thread, which crashed the firmware.
  It now runs on the display thread, and the board sleeps and wakes on a key press.

### Changed

- The screen goes blank in deep sleep instead of showing the "SLEEP" picture. Deep sleep stops the
  screen's polarity flipping, and a picture held for hours without it could leave a ghost image. The
  sleep timeout stays at 60 minutes.

## 2026-12-15: Sideways scroll while holding NAV or SYM

### Fixed

- Two-finger sideways scrolling went the old (non-natural) direction while Space (NAV) or Enter (SYM) was
  held: that mode's sideways flip, meant for one-finger scrolling, also caught the two-finger scroll. The
  flip now applies only to one-finger movement, so both kinds of scrolling are natural in every mode.

## 2026-12-15: Update policy

### Changed

- ZMK stays on its `main` branch on purpose, and moves only to pick up a wanted feature; there is no plan
  to follow the official `v0.4` release.
- `zmk-input-zoom` (the pinch-to-zoom module) is pinned to its current commit instead of following the
  vendor's `main` branch, so every dependency is fixed and a vendor push can't change a build unreviewed.
  The firmware is unchanged.

## 2026-12-15: Trackpad double-tap-and-drag

### Added

- Tap, then touch again within 300 ms and move: the left button stays held for the drag, as on a Windows
  touchpad, so text can be selected without the long press. A single tap's click presses at once, and
  its release waits out the 300 ms. A second tap without moving is a double-click. Press-and-hold drag
  still works.

### Changed

- The trackpad driver now comes from the owner's copy, `lamkashingpaul/zmk_driver_azoteq`, pinned to a
  commit on its `toucan` branch: the vendor's driver plus the tap-drag commits by Giuseppe Tondini
  (alpha-investments/zmk_driver_azoteq).

## 2026-12-15: Trackpad for Windows, natural scrolling

### Changed

- Trackpad gestures send Windows shortcuts instead of macOS ones. Pinch zooms the page (Ctrl + `-`/`=`)
  rather than opening Windows Magnifier. 3-finger swipes: up opens Task View (Win + Tab), down shows the
  desktop (Win + D), and left/right snap the window to that half of the screen (Win + ←/→).
- Two-finger scrolling is natural on both axes: the content follows the fingers, so moving the fingers up
  scrolls down the page. Scrolling with one finger while NAV or SYM is held already worked this way, and
  3-finger swipes keep their directions.

## 2026-12-15: Screen VCOM inversion

### Added

- The Sharp memory-LCD status screen now has its VCOM polarity flipped every 33 ms (serial VCOM
  inversion). Without it the panel holds one polarity indefinitely, which builds up charge and can slowly
  cause image burn-in. This costs a small, regular SPI write on the left half only, and nothing in deep
  sleep. The flip runs at thread priority 11, below the Bluetooth threads that carry keystrokes.

## 2026-12-15: QWERTY layer

### Added

- A QWERTY base layer (`QWE` on screen) with the same home-row mods. The outer right thumb key switches
  from GAL to QWERTY, and the same key, or the outer left thumb, switches back.

### Changed

- The trackpad's touch layer and scroll layers are now set from the keymap rather than by fixed indices
  in `toucan.dtsi`. That frees the layer order: GAL, QWE, SYM, NUM, NAV, FN, then MOU on top. The pad
  behaves exactly as before: touch-clicks on the thumbs, and scrolling while NAV or SYM is held.

## 2026-12-15: Typing preferences and short layer names

### Added

- NKRO on the central (left) half: every simultaneously held key reaches the computer, instead of the
  6-key limit of the default boot-keyboard report.
- BLE passkey entry on the central half. Pairing a new computer requires typing the code it shows on the
  keyboard, so a nearby device can't pair silently.
- 8 ms press/release debounce on both halves (ZMK's default is 5 ms). A key must read steady for 8 ms
  before a press or release counts, which filters switch chatter that would otherwise cause doubled or
  dropped letters.
- +8 dBm BLE transmit power on both halves (the default is 0 dBm). This gives a stronger link to the
  computer and between the halves, at a small battery cost.

### Changed

- Layer names GAL/SYM/NUM. The status screen fits at most five characters of a layer name.

## 2026-12-15: Gallium layout

### Changed

- `config/toucan.keymap` now has the owner's layout:
  - A Gallium base layer with home-row mods (GUI/Ctrl/Shift/Alt under the four fingers of each hand).
    A mod only resolves as a hold when the other hand or a thumb is pressed, so same-hand rolls stay
    letters.
  - SYMBOL, NUMBER (digits, Bluetooth profiles, media), NAV and FN layers. Holding NAV and NUMBER together
    opens FN.
  - Two-key and four-key combos for Esc, Del, Backspace, Enter, caps-word and Caps Lock.
  - Nothing is bound on the outer pinky columns, which the 36-key build lacks.
- Layers are ordered around the stock trackpad processors: touch turns on layer 4, and layers 1–2 scroll.

### Left out

- A QWERTY base and gaming layers: a second base layer must sit below the momentary layers, and the
  only free slots there (1–2) are the trackpad's scroll layers, so the pad would scroll all the time.
- Soft-off: the existing 60-minute idle deep sleep already powers the keyboard down when
  left alone, and wakes on any key.
- Mouse-movement keys: the trackpad covers pointing.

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
