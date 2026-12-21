# GMAccessibility handoff

For the API see [GUIDE.md](GUIDE.md), for results [README.md](README.md).

## Layout

- `source/GMAccessibility_gml/`: the demo (Menu, Speech, Settings, Tests). Its `.yy` files come from `tools/gen_demo_yy.py`.
- `extensions/GMAccessibility/source/spec.gmidl`: the API. `src/core/ac_core.*`: the rules (numbers, checks, the queue of
  texts, one last event for each, simulation). `src/platform/ac_platform_*`: one file for each system; macOS and iOS share
  `ac_apple*`. `src/native/`: glue between the generated code and the core.
- `extensions/GMAccessibility/AndroidSource/Java/GMAccessibility.java` and `GMAccessibility.js`: Android and HTML5, with the
  core's rules written again. A change of the rules goes into all three.

## How it works

- **Windows:** the game's window procedure is wrapped; `WM_GETOBJECT` gives a UI Automation provider with the elements.
  Announcements are `UiaRaiseNotificationEvent`. Speech is SAPI on a thread of its own.
- **macOS / iOS:** accessibility elements on the game's view; announcements are notifications; `AVSpeechSynthesizer`.
- **Android:** an `AccessibilityNodeProvider` on the game's view; `TextToSpeech`.
- **Linux:** the AT-SPI D-Bus protocol by hand, because the runner uses no toolkit. libdbus, libxcb and libspeechd are opened
  at run time, so the game starts without them.
- **HTML5:** invisible page elements over the canvas, two live regions, Web Speech.
- The platform is never called while the core's lock is held: systems call back at once, on any thread.

## Regenerating

1. Edit `spec.gmidl` (and `src/`).
2. `tools/mac/extgen.sh` runs extgen (on a Mac, on a copy). Copy back what changed.
3. `python tools/sync_yy.py`, then add new functions to the core, `GMAccessibility.java` and `GMAccessibility.js`.

The struct ids of the wire format are the order of the structs in `spec.gmidl`: add new ones at the end.

## Testing

The self-test: environment variable `GMACCESSIBILITY_AUTOTEST=1`, `-autotest` or `?autotest=1`. It speaks at volume 0. The
log `gmaccessibility_autotest_log.txt` ends with `RESULT=PASS` or `FAIL`. With `GMACCESSIBILITY_READER=1`, `-reader` or
`?reader=1` the demo plays a fixed scene (announcements, focus moves, a slider) for the tests with screen readers:

| | Self-test | With a screen reader |
|---|---|---|
| Windows | `tools/windows` | `tools/windows/uia_listen.cpp`; NVDA's portable copy with its log |
| macOS | `tools/mac/ac_run_mac.sh` | |
| iOS simulator | `tools/mac/ac_ios_build.sh`, `ac_ios_sim.sh` | |
| Linux | `tools/linux` | `tools/linux/ac_reader.sh` (Orca, its log, and `ac_tree.py`) |
| Android emulator | `tools/windows/ac_apk.ps1 -Autotest`, `tools/mac/ac_android_emu.sh` | `ac_apk.ps1 -Reader`, `tools/android/reader` |
| HTML5 | `tools/web/run_web.sh` | `tools/web/plan_tree.json`: Edge's accessibility tree |

## Traps found

- **macOS / iOS speech:** a text spoken right after another was stopped can be lost without a word, and a synthesizer made
  right after another's end never speaks. So one synthesizer stays, and a text that doesn't begin in 3 s is spoken again.
- **NVDA** drops the announcements of a window that isn't in front.
- **Browsers** tell nobody whether a screen reader runs.
- **macOS focus:** VoiceOver ignores the focus notification unless the program itself also names the focused element. The
  question goes program, window, then the view that gets the keys (the runner's own view), so that view's class is taught
  to answer with our element.
- **VoiceOver on a Mac** from a script: opening its app is not enough to turn it on. It answered only while its stored switch
  (`voiceOverOnOffKey` in `com.apple.universalaccess`) was on as well.
- **Windows speech:** SAPI counts `&lt;` in its XML as one letter when it reports a word's place.
- **Google's Android speech** counts an emoji as one letter in word places; Java counts two.
- **Linux:** the runner's window has no `_NET_WM_PID`. The game's window is found with `glXGetCurrentDrawable`.
- **Shape of the picture:** the runner keeps the game's shape and adds bars. `accessibility_element_set_space` must be told
  so (third argument), or the frames don't match the buttons on wide screens.
- **iOS** has no common notification for dark mode: it is looked at once a second.
- **Android:** a hand-installed reader service must be allowed with `appops` before it can be switched on.
- **HTML5 and emoji:** `buffer_write` with a string writes an emoji as two halves of 3 bytes, which `TextDecoder` turns into six
  broken letters. `textFrom` in `GMAccessibility.js` joins them. Texts passed straight to JavaScript are fine.
