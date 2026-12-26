# GMAccessibility

Screen readers, the player's accessibility settings and the system's own voices for GameMaker, on Windows, macOS, Linux,
iOS, Android and HTML5. Version 1.0.0. Every function is explained in [GUIDE.md](GUIDE.md).

![The demo's menu](docs/demo.png)

- **Announcements:** give a text to the screen reader that is running (Narrator, NVDA, VoiceOver, TalkBack, Orca), which
  speaks it with the player's own voice and speed.
- **Elements:** tell the screen reader about the buttons, sliders and check boxes your game draws. The player can then move over
  them, hear them and press them.
- **Settings:** whether a screen reader runs, less motion, high contrast, text size, captions, dark mode and more, with a
  callback when they change.
- **Text to speech:** the system's voices, with speed, pitch, volume, the word being spoken, and an event at the end.
  Works without a screen reader and without the internet.

```gml
accessibility_say("Level 3. Two robots left.", false); // to the screen reader, or spoken when there is none

play = accessibility_element_add(AccessibilityRole.Button, "Play");
accessibility_element_set_rect(play, 100, 200, 300, 60);
accessibility_element_listen(function(_action, _element) {
    if (_action == AccessibilityAction.Activate && _element == play) room_goto(rm_game);
});

accessibility_tts_speak("Once upon a time...", true, function(_event, _utterance, _position, _length) {
    if (_event == AccessibilityTtsEvent.Finished) next_page();
});
```

Nothing to install, no accounts, no internet, no third-party library inside.

## When to use it

**A good choice for:**

- Games that blind players should be able to use: screen readers can read and press the menus you draw.
- Following the player's system settings, such as less motion, high contrast, text size and captions.
- Reading any text aloud with the voices of the player's device, with no internet and no big download.

**Better with something else:**

- Characters with natural voices that sound the same on every device: GMPiper brings its own voices, but they make the game larger.
- A few fixed spoken lines: recorded sounds played with audio_play_sound sound better and need no extension.
- Larger letters, subtitles and other keys: you build those yourself in GameMaker, as this only tells you what the player prefers.

## Results

The demo's self-test, December 2026. It speaks at volume 0 and checks every function, the events and the word places. The number
of checks differs because not every system can do everything.

| | Self-test | With a real screen reader |
|---|---|---|
| Windows 11 | 210 passed, 0 failed | Not heard yet. A UI Automation client got every element, action, focus move and announcement; NVDA was recognised by name |
| macOS 27 (Apple silicon) | 210 passed, 0 failed | VoiceOver spoke the announcements, "Play button", "70 percent Volume slider", "80 percent", "Normal selected radio button" |
| iOS simulator | 210 passed, 0 failed | VoiceOver took the announcements and its focus followed the menu; pressing and the slider work |
| Android 15 emulator | 209 passed, 0 failed | TalkBack: "Play. Button. Starts a new game", "checked. Music. Check box", "70 percent. Volume. Slider", both announcements |
| Linux (Ubuntu 24.04, X11 window) | 204 passed, 0 failed | Orca: "Play push button. Starts a new game.", "Volume slider 80 percent", both announcements |
| HTML5 (Edge 1280x720, no window) | 206 passed, 0 failed | none; the browser's accessibility tree, which screen readers read, is right |
| iPhone 13 (real) | 210 passed, 0 failed | Not tried: VoiceOver was left off |
| Pixel 9 (real, Android 17) | 209 passed, 0 failed | Not tried: TalkBack was left off |

4096 elements are added in 30 ms (Linux) to 700 ms (Android emulator; 350 ms on the Pixel 9); moving 200 of them takes 0.2 to 33 ms.

**Never tried:** Narrator, NVDA reading the demo aloud, JAWS, VoiceOver and TalkBack on a real phone, TalkBack's own gestures, a screen
reader in a browser, other browsers than Edge, braille displays, and people who use a screen reader every day. Ask some of them
before you promise anything in your game's description.

## What each platform uses

| | Announcements and elements | Speech |
|---|---|---|
| Windows | UI Automation (announcements need Windows 10 version 1709) | SAPI 5 |
| macOS | NSAccessibility | AVSpeechSynthesizer |
| iOS 15+ | UIAccessibility | AVSpeechSynthesizer |
| Android | AccessibilityNodeProvider and announcements | TextToSpeech |
| Linux | AT-SPI over D-Bus (announcements need Orca 45) | speech-dispatcher, when installed |
| HTML5 | ARIA elements and live regions | Web Speech |

All are the system's own interfaces; Linux's libraries are opened at run time only when present.

**NVDA** needs nothing extra. Its controller library (LGPL 2.1) is not included; when a developer puts
`nvdaControllerClient64.dll` beside the game, it is loaded at run time and used as well.

## Limits

- Browsers never tell whether a screen reader runs: `screen_reader` is Unknown there.
- Browsers stay silent until the player has pressed something once.
- Pausing speech doesn't exist on Android and Linux. Stopping an announcement doesn't exist on Linux and HTML5.
- On Windows the announcements of a window that isn't in front are not read.
- A screen reader can't guess what a game draws: only what you add as an element or announce is read.
- Not every setting exists everywhere: see the table in the guide.

## Is there something like it already?

Looked up on 2026-12-20. YoYo Games publishes no extension for screen readers, accessibility settings or speech (its
GitHub repositories and the GMEXT extensions were checked). By others: GMSTolkTalk (Windows, through the Tolk library), a
Windows text to speech extension on itch.io, and an old Android one for GameMaker 1.4. None covers other platforms or lets
a screen reader read and press a game's menu.

## Files

[GUIDE.md](GUIDE.md): every function. [HANDOFF.md](HANDOFF.md): how it is built and tested.
`source/GMAccessibility_gml`: the extension and its demo project.

## Support

GMAccessibility is free, also in games that you sell (see the licence). If it helps your game, you can support Kaguva Games
on Ko-fi: https://ko-fi.com/kaguva. Tips pay for new extensions and test devices. They are never required.

## Licence

Free, also in games you sell. Show this line in your game's credits:

    Uses GMAccessibility by Kaguva Games

See [LICENSE](LICENSE) and [LICENSE-THIRD-PARTY.txt](LICENSE-THIRD-PARTY.txt).
