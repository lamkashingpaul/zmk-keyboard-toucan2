# CLAUDE.md

A fork of [beekeeb/zmk-keyboard-toucan2](https://github.com/beekeeb/zmk-keyboard-toucan2). It is both the
Toucan shield module and the owner's ZMK user config. `master` is the owner's line. The `upstream` remote is the
vendor; fetch it over HTTPS (`https://github.com/beekeeb/zmk-keyboard-toucan2.git`), because its SSH URL is
rejected.

## Hardware

- **36-key build** (3x5+3 per half) of a board whose matrix, physical layout and `config/toucan.json`
  describe 42 keys. Positions 0, 11, 12, 23, 24 and 35 have no switch. Keep them `&trans` in every layer,
  and place every binding and combo inside the 36-key core.
- Two matrix columns are wired to P0.09/P0.10, the nRF52840 NFC pads. The `&uicr { nfct-pins-as-gpios; }`
  block in `toucan.dtsi` is what makes them GPIO; it belongs to the matrix, not to NFC.

## Keymap: `config/toucan.keymap`

- This file is what ships. `boards/shields/toucan/toucan.keymap` is the vendor's default and is unused.
- Home-row mods (`hml`/`hmr`) resolve as a hold only when the opposite hand or a thumb is pressed
  (`hold-trigger-key-positions` with `hold-trigger-on-release`), so same-hand rolls stay letters. Keep
  the `KEYS_*` position macros in step with the layout whenever positions change.
- When moving bindings between positions, check every binding with a script against the position map;
  eyeballing it has already let a typo through.
- `display-name` is 5 characters at most. The status screen's 18 px font fits about 5 characters in its
  ~120 px.

## Trackpad

- The pad is on the right half; its driver runs there, and its input processors run on the left (central)
  half, so gesture and layer changes need the left firmware and driver changes need the right.
- **The trackpad's layer hooks are set in the keymap.** `toucan.dtsi` hardcodes them as indices (touch →
  layer 4, scroll on layers 1–2), and the keymap overrides `&is_touching_processor` and the
  `&trackpad_listener` scroller with the `MOUSE`, `NAV` and `SYM` defines. Change layer order through the
  defines and the overrides follow. Keep MOU as the highest layer so touch-clicks win over every other layer,
  and keep QWERTY below SYM/NUM/NAV so those still override it.
- MOU is active whenever a finger is on the pad, so its thumb bindings replace the typing thumbs during any
  touch. Anything bound in MOU outside the thumbs would do the same to typing keys; keep the rest `&trans`.
- Customisation lives in this config, and the vendor's `toucan.dtsi` and shield overlays stay stock.
  Gesture shortcuts are overridden in the keymap (`&zip_zoom_mapper`, `&swipe_button_mapper`) with the
  Windows set. Driver properties go in `config/toucan_right.overlay`, which ZMK applies after the shield
  overlay, because the `&tps43_trackpad` node exists only on the right half and so can't be referenced
  from the shared keymap.
- The driver is the owner's copy, `lamkashingpaul/zmk_driver_azoteq`, branch `toucan`: the vendor's `main`
  plus cherry-picked tap-drag commits. To take vendor driver updates, rebase `toucan` onto beekeeb's
  `main`, push it, and move the pin.

## Kconfig

- `config/toucan_{left,right}.conf` are symlinks to `boards/shields/toucan/toucan_*.conf`, so edit the shield
  files. Host-facing options (NKRO, passkey) only matter on the left (central) half.
- Power saving is the idle deep sleep (`ZMK_SLEEP`, 60 min, any key wakes, skipped on USB power). The owner
  chose it over soft-off. Soft-off here would also need a `zmk,soft-off-wakeup-sources` node, or each half
  could only be woken by its reset button.
- `boards/shields/toucan/usb_battery_refresh.c` keeps each half's battery level live on USB, because ZMK stops
  reading it when idle. It submits ZMK's own `battery_work`, which is not a public API, so a ZMK move that
  renames it fails at link time. Each half reads only its own battery, so changes here need both halves flashed.
- The charging bolts follow the XIAO charger's status pin (P0.17, low while charging), polled in `charger_pin.c`
  only on USB. The pin is disconnected on battery, where its pull-up could leak through the unpowered charger.
- The right half reports charging through its own GATT service (`charging_relay_right.c`), which the left finds
  and subscribes to once the split link is encrypted (`charging_relay_left.c`). Keep the service's name sorting
  after ZMK's `split_svc`: handles follow name order, and shifting ZMK's would mismatch stored subscriptions.
- Leave `ZMK_KSCAN_EVENT_QUEUE_SIZE` and the split position queue sizes at their defaults. ZMK timestamps key
  events when they leave the queue rather than when they are scanned. A deeper queue lets events wait
  longer, the late timestamp pushes past `tapping-term-ms`, and home-row mods fire as holds while typing
  fast.

## Display: `boards/shields/nice_view_gem/`

- A Toucan-specific status screen: one 144x168 canvas, ported to LVGL 9 (an L8 canvas buffer, I1 images,
  and layer-based `canvas_draw_*` helpers in `widgets/util.c`). Upstream M165437/nice-view-gem targets the
  160x68 nice!view and cannot replace it.
- VCOM inversion (`serial-vcom-inversion`, 33 ms) protects the panel from burn-in. Its thread priority is
  set to 11 in `Kconfig.defconfig`: the driver default (3) would preempt the Bluetooth threads (5–8) that
  deliver keystrokes.
- Call LVGL only on the display work queue (`zmk_display_work_q()`). Event listeners run on the system work
  queue, which is cooperative and has too little stack for a render. Drawing from there froze the board on
  its way into deep sleep, and a firmware crash halts until power-cycled. The sleep screen is queued to the
  display thread and waited for, because the board powers off as soon as the listener returns.
- The screen goes blank in deep sleep. VCOM inversion stops while the chip is off, and a picture held
  overnight could ghost. The panel's DISP pin isn't wired, so it can't be switched off.
- When the vendor ports to ZMK 0.4 themselves, expect merge conflicts here, and keep this port unless theirs
  covers the same screens.

## ZMK version

- ZMK deliberately tracks `main`, not releases. The owner updates to get a specific feature from `main`, not
  to keep current or to follow a tag.
- Every project in `config/west.yml` is pinned by commit, so a build changes only when a pin moves; never
  pin a branch name. ZMK, `zmk-rgbled-widget` and the reusable workflow ref in
  `.github/workflows/build.yml` move together. When they move, check that the `toucan` driver branch still
  builds, and read the ZMK changes in between for effects on hold-taps, combos, the display, pointing and
  sleep.

## Building

- CI: every push builds `build.yaml`. The run's `toucan2-firmware` artifact holds `toucan2_left.uf2`,
  `toucan2_right.uf2` and `toucan2_settings_reset.uf2`.
- Local: use ZMK's Docker image `zmkfirmware/zmk-build-arm:4.1` with a west workspace initialised from
  `config/west.yml` (`west init -l config && west update && west zephyr-export`, the last one inside each
  container run). Then:
  `west build -p -s zmk/app -b xiao_ble//zmk [-S studio-rpc-usb-uart] -- -DSHIELD="<shields from build.yaml>" -DZMK_CONFIG=<repo>/config -DZMK_EXTRA_MODULES=<repo>`.
  To check that a Kconfig change does exactly what was intended, diff `build/zephyr/.config` before and
  after.
