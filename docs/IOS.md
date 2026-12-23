# stem on iOS

The result of the iOS spike (2026-12-23, Blood 0.0.20, Xcode 27.0 beta, iOS 27.0 simulator).
Short version: the desktop app's own `State`, `update` and `draw` run on iOS through
`ui.ios.Surface`, drawn by the same Metal renderer as on the Mac. It launches in the
simulator, takes taps and text, plays the engine through a RemoteIO unit, and connects to a
server. It has not run on a real phone. The `ui` package's touch handling is the main thing
standing between this and an instrument: one finger, taps and vertical scrolling only.

![portrait, playing](ios/portrait.png)
![landscape, connected to a server](ios/landscape-connected.png)

## Run it

```sh
scripts/ios                              # build, install, launch in the simulator, screenshot
STEM_IOS_ORIENT=landscape scripts/ios    # the same, with the app held to landscape
scripts/ios build                        # build/ios/sim/stem.app only
scripts/ios device                       # build/ios/device/stem.app, unsigned, for a phone
xcrun simctl shutdown 'iPhone 17 Pro'    # the script leaves the simulator running
```

The screenshot goes to `build/ios/screenshot.png` (`STEM_IOS_SHOT`). `STEM_IOS_SIM` picks
another simulator (`xcrun simctl list devices available`). There is no Xcode project and
nothing to open in Xcode.

`simctl` cannot tap, so the host has a test hook. `STEM_IOS_ARGS` is passed to the app, and
`-StemTaps` plays steps 1.5 s apart: `x,y` taps at that point (in points, measured from the
top left of the Blood surface, which is the safe area), `=text` types into the focused field.

```sh
STEM_IOS_ARGS='-StemTaps 87,104' scripts/ios                 # portrait: press Play
# landscape: focus the server field, type, press Connect twice (see gap 4)
STEM_IOS_ORIENT=landscape STEM_IOS_WAIT=10 \
  STEM_IOS_ARGS='-StemTaps 562,32;=127.0.0.1:17836;694,32;694,32' scripts/ios
xcrun simctl spawn 'iPhone 17 Pro' log show --last 20s --predicate 'process == "stem"' --style compact | grep 'stem t'
```

Each tap logs the surface size and the audio counters
(`stem tap 87,104 in 402x778; audio played=71680 underruns=0`).

## How it is put together

| Piece | Where | What it does |
|---|---|---|
| `stem.ios` | `ios/app.blood` | Exports `blood_ios_open`, `blood_ios_event`, `blood_ios_snapshot`, `blood_ios_close`. Holds a `ui.ios.Surface`, the desktop `stem.State`, the engine `Player`. |
| UIKit host | `ios/host/main.m` | App and scene delegates, one window holding `BloodViewController`. The tap hook. |
| Audio | `ios/host/audio_ios.m` | `stem_audio_*` over RemoteIO and `AVAudioSession`; the iOS twin of `audiodev/coreaudio.c`. |
| `ui` host | `.blood/pkgs/*/ios/BloodViewController.m`, `mac/metal_mac.m` | Shipped by the `ui` package as sources. Turns UIKit events into `blood_ios_event` calls and draws frames. |

`scripts/ios` runs `blood build stem.ios --emit staticlib --target ios-sim-arm64
--emit-header BloodApp.h` (`ios-arm64` for a phone), compiles the three Objective-C files
against the library with `xcrun clang`, and writes `Info.plist` next to the binary. That
folder is the app.

Things that had to be worked out, so the next person does not:

- **State between calls** lives in a `std.hot` box: `std.hot.try_box_new(app)` returns the
  `u64` the host hands back as its handle, and `std.hot.with_box_mut<App, u32>(h) { mut app => .. }`
  borrows it for one event. Blood has no globals.
- **An `@export` wires its own services**: `provide { std.sys.Host, ui.WindowHost,
  stem.audiodev.Device } { .. }` inside the export.
- **The `on` callback given to `ui.ios.route_with` can do almost nothing.** Calling
  `stem.update` in it (which needs `std.sys.Net`) is refused with `block_expand: a block that
  uses failures, regions, or ambient services is passed to a function whose body cannot be
  expanded here`. Pushing the message onto a local `Vec` instead is refused with `block_expand:
  a block that changes the caller's locals is blocked from expanding by the callee's callback
  escape ceiling`. So the value handed to `ui` as the app (`Front`) carries an `inbox`; the
  callback pushes there and `step` runs `stem.update` afterwards, between
  `ui.dispatch_prepare` and `ui.dispatch_commit`.
- **The simulator does not need signing.** A hand-made `.app` folder installs with
  `xcrun simctl install`.
- **The app uses the scene lifecycle** (`UISceneConfiguration` from the app delegate), not a
  bare `UIWindow`.
- `stem.ios` is in `workspace.blood`. `blood check`, `blood test` and a bare `blood build`
  at the root are unaffected on macOS: the package has no `entry`, and its C files are
  compiled by `scripts/ios` only.

## What works (seen in the simulator)

- The unmodified `stem.draw`: top bar, timeline, step editor, in the Slate colours.
- Taps, through the `ui` host's `touchesBegan`/`touchesEnded`: Play, tempo, add track,
  toggle a step. The touches were made by the test hook, not by a finger or by UIKit.
- The system keyboard comes up when the server field takes focus and goes when it loses it.
- Text reaches the server field (through the hook's `=text`, not a real keyboard).
- Connecting to a `stem-server` on the Mac (`127.0.0.1:PORT` from the simulator): the phone's
  project merged into the server, and a tempo change from `stem-cli` appeared on the phone.
- The engine renders into RemoteIO: `played` advances at 48 kHz with no underruns after
  start-up, with the transport running.
- `scripts/ios device` links an `arm64-apple-ios17.0` app.

## What does not, or was not checked

- **Not run on a phone.** The device build is unsigned and has never been installed.
- **Not listened to.** The counters say audio is flowing; nobody has heard it.
- **Audio is fed from the UI thread**, once per display frame, into a 4096-frame ring
  (about 85 ms). It will drop out when a frame is late and stops when the app is in the
  background, because the `ui` host pauses its display link. The desktop app has a thread
  for this (`stem.audio_loop`); an export cannot `fork` a task that outlives the call. The
  likely fix is a C thread in `audio_ios.m` that calls a second export in a loop, with the
  `Player` in a `std.sync.Shared<Mutex<..>>` held by both. Not tried.
- **The layout is the Mac's.** In portrait the top bar collapses to slivers; in landscape it
  fits but the step editor runs off the bottom and nothing scrolls. See "Changes needed in
  `app/`".
- **Nothing is saved.** `blood_ios_snapshot` returns 0 and every launch is the starter project.
- **iPad** was tried once, held to landscape, and came out sideways in a strip. Not pursued.
- No real-finger test of anything; no rotation while running; no VoiceOver.

## Gaps in `ui` (for upstream)

Found in the `ui` package at Blood 0.0.20, files under `.blood/pkgs/<hash>/`.

1. **Touch is one finger, tap or vertical scroll** (`ios/BloodViewController.m`,
   `touchesBegan` to `touchesCancelled`). The first touch is tracked and the rest ignored.
   Once it moves 7 pt the host sends `EV_BLUR` and from then on only `EV_SCROLL` with a
   vertical delta; `EV_MOVE` is never sent while a finger is down and `EV_UP` is not sent
   after a move. So there is no dragging (notes, clips, faders, a played keyboard), no
   horizontal scrolling, no momentum, no long press, no pinch, no chords. This is the gap
   that matters most for a DAW.
2. **Timers do not exist on the surface.** `ui.app`'s `sh.every` has no counterpart; the
   display link runs only while `Surface.requests` has bit 0 set. `stem.ios` sets it always
   and takes a 33 ms tick from the event time. Whether `ui.Cmds.after` fires without that
   was not tested.
3. **Text is not routed.** `ui.ios.route_with` takes only the `HostEvent`; the bytes that
   come with `EV_COMMIT` and `EV_PREEDIT` are the caller's to handle, and they are the whole
   content of a hidden `UITextField`, not an insertion, so they cannot be fed to
   `ui.Input.Commit`. The field also starts empty whatever the Blood field holds. `stem.ios`
   has one field and sets its value outright.
4. **A tap that dismisses the keyboard is lost.** Down moves focus off the field, the
   keyboard is dismissed, the surface is laid out again, `layoutSubviews` clears `_finger`,
   and `touchesEnded` then returns before sending `EV_UP`. Pressing Connect with the keyboard
   up takes two taps.
5. **The app must work out when the keyboard is wanted.** `Surface.requests(editor_bytes, ..)`
   wants a byte budget and nothing says where to get it. `stem.ios` uses
   `w.field_route(w.focused()) is .Some(_)`.
6. **Most of `ui.WindowHost` is missing on iOS.** The host defines `blood_ui_measure_text`,
   `blood_ui_font_metrics`, `blood_ui_present_frame`, `blood_ui_a11y_update`,
   `blood_ui_a11y_announce` and a no-op `blood_ui_toggle_fullscreen`. There is no
   `blood_ui_font` (register a face), `blood_ui_font_features`, image upload (it logs
   `Blood iOS: image uploads unavailable`), or clipboard. Using one is a link error.
7. **No build integration.** The package's `ffi` has `macos`, `linux` and `windows` links
   but none for iOS, so a static library build neither compiles nor mentions
   `BloodViewController.m` and `metal_mac.m`; the flags and frameworks in `scripts/ios` were
   copied from a test (`mac_smoke_tests.blood`).
8. **No example or documentation of the four exports.** Their shape is only in
   `BloodViewController.m` and that test. `blood guide ui` names `ui.ios.Surface` and stops.
9. **Safe area.** The surface is pinned to the safe area and only a solid root colour is
   extended behind it. Landscape on an iPhone 17 Pro gives 750 of 874 pt. `ui.android.Surface`
   has `set_insets`; `ui.ios.Surface` has nothing like it.
10. **Hardware keys**: only Escape, Tab and Return are forwarded, so `v.key(.Space, ..)`
    (Play) does nothing with a keyboard attached.
11. **Placeholder position**: the server field's placeholder and text sit at the top of the
    44 pt field. Not compared closely with the Mac.

## Changes needed in `app/`

None were made; another branch owns those files.

- `app/theme.blood`: `MONO: u8 = 1` is not a free slot. In the renderer, faces 0 to 6 are
  system faces (4 is monospaced, 6 is tabular monospaced) and an app's own start at 16
  (`FACE_USER` in `mac/metal_mac.m`), so `r.font(MONO, "Menlo")` in `app/main.blood` is
  refused on the Mac as well and numbers are not monospaced anywhere. Setting `MONO` to 4 or
  6 and dropping the `r.font` call would fix both platforms and needs nothing from the iOS
  host. Not verified on the Mac.
- `app/view.blood` `top_bar`: `left: 84.0` is room for the Mac's window buttons. It should
  come from the caller.
- `app/view.blood` `draw`: needs to know the size it is drawing for. `HEAD_W` is fixed at
  180, the timeline and editor are not in a `v.scroll`, and `docs/DECISIONS.md` asks for a
  reduced editor on the phone. A `Layout` argument, or a field on `State`, would let
  `stem.ios` pass it in.
- `app/main.blood`: the dozen lines that make a solo `State` with the starter project and a
  `Player` are repeated in `ios/app.blood` `new_app`. A `pub fn` for them would remove the copy.
- `app/state.blood` `Msg.Connect` always uses `stem.wire.PORT`. `ios/app.blood` accepts
  `IP:PORT` itself (`connect_to_port`); that belongs in `update`.

## Putting it on a real phone

Not done: it needs Tony's Apple account, and agents do not sign things. `xcrun devicectl
list devices` already shows a paired iPhone and the keychain has an Apple Development
identity, so the missing piece is a provisioning profile for the app's bundle identifier.
The steps below are the expected ones and are untested.

1. Plug the phone in, unlock it, and turn on Developer Mode (Settings, Privacy & Security).
2. Get a profile. The easy way: in Xcode make an empty iOS app whose bundle identifier is
   the one you want (say `dev.stem.ios`), pick your team, and run it on the phone once.
   Xcode writes the profile to `~/Library/Developer/Xcode/UserData/Provisioning Profiles/`.
   With a free account the profile lasts 7 days.
3. Build, sign and install:

   ```sh
   STEM_IOS_BUNDLE=dev.stem.ios scripts/ios device
   APP=build/ios/device/stem.app
   cp PROFILE.mobileprovision $APP/embedded.mobileprovision
   security cms -D -i PROFILE.mobileprovision > build/ios/profile.plist
   /usr/libexec/PlistBuddy -x -c 'Print :Entitlements' build/ios/profile.plist > build/ios/entitlements.plist
   codesign -f -s 'Apple Development: NAME (ID)' --entitlements build/ios/entitlements.plist $APP
   xcrun devicectl device install app --device DEVICE_ID $APP
   xcrun devicectl device process launch --device DEVICE_ID dev.stem.ios
   ```

4. To reach a server the phone needs Tailscale running, and iOS will ask once for local
   network access. Type the server's tailnet address into the field.

If the install is refused, the hand-written `ios/host/Info.plist` is the first suspect: it
has only the keys the simulator needed.
