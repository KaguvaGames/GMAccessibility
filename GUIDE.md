# GMAccessibility guide

Every function, with what differs by platform. The exact list of fields is in
[spec.gmidl](source/GMAccessibility_gml/extensions/GMAccessibility/source/spec.gmidl). Nothing here throws or waits, and
callbacks run on the game's own thread at the start of a frame.

## 1. The quick way

```gml
accessibility_say("Level 3. Two robots left.", false);
```

It gives the text to the player's screen reader when one runs, and speaks it with the system's voice when none does. The
second argument says whether it cuts off what is being said. A game that calls it for each menu choice and each
important event is already much easier to play without sight.

Browsers never tell whether a screen reader runs, so on HTML5 `accessibility_say` always speaks with the system's voice. A
player with a screen reader would hear both voices: offer a "screen reader" setting in a web game and call
`accessibility_announce` instead when it is on.

## 2. Announcements

```gml
accessibility_announce("Saved", AccessibilityPriority.Polite);
accessibility_announce("You are hit!", AccessibilityPriority.Assertive);
```

| Function | |
|---|---|
| `accessibility_screen_reader_active()` | true when one is known to run |
| `accessibility_screen_reader_name()` | `"NVDA"`, `"Narrator"`, `"VoiceOver"`, `"TalkBack"`, `"Orca"`... or `""` |
| `accessibility_announce(text, priority)` | the reader speaks it with the player's own voice and speed. `NoScreenReader` when none runs |
| `accessibility_announce_stop()` | asks it to be quiet. `Unsupported` on Linux and HTML5 |

- The text goes to the screen reader only, never to the system's voice.
- **Windows:** the game's window must be in front; screen readers drop the announcements of other windows.
- **Android 16** marks the announcement call as old, but it still works. Prefer elements (section 5) for menus there.
- Say little. A screen reader user hears every word, so an announcement each second is worse than none.

## 3. The player's settings

```gml
accessibility_settings_listen(function(_s) {
    global.screen_shake = _s.reduce_motion != AccessibilityState.On;
    global.captions = _s.captions == AccessibilityState.On;
    if (_s.text_scale > 0) global.text_scale = clamp(_s.text_scale, 1, 2);
});
```

`accessibility_get_settings()` returns the same struct once. Each field but the last three is an `AccessibilityState`:
On (1), Off (0) or Unknown (-1). Unknown counts as false in an `if`. Use the settings as a start value and let the player
change them in the game too.

| Field | Windows | macOS | iOS | Android | Linux | HTML5 |
|---|---|---|---|---|---|---|
| `screen_reader` | yes | yes | yes | yes | yes | never known |
| `reduce_motion` | yes | yes | yes | yes | yes | yes |
| `high_contrast` | yes | yes | yes | Android 14+ | yes | yes |
| `reduce_transparency` | yes | yes | yes | - | - | some browsers |
| `invert_colors` | yes | yes | yes | yes | - | some browsers |
| `color_help` | yes | yes | yes | yes | GNOME | - |
| `bold_text` | - | - | yes | Android 12+ | - | - |
| `captions` | yes | yes | yes | yes | - | - |
| `mono_audio` | yes | - | yes | yes | - | - |
| `dark_mode` | yes | yes | yes | yes | yes | yes |
| `text_scale` (1 = normal) | yes | - | yes | yes | yes | the browser's own text size |

`reader_name` is text, `simulated` says that a value is made up (section 6).
`accessibility_settings_unlisten()` ends the listening.

## 4. Text to speech

```gml
accessibility_tts_set_rate(1.2);
line = accessibility_tts_speak(text, true, function(_event, _utterance, _position, _length) {
    if (_event == AccessibilityTtsEvent.Word) { word_at = _position; word_length = _length; }
    if (_event >= AccessibilityTtsEvent.Finished) word_at = 0; // Finished, Stopped or Failed
});
```

It uses the voices of the system and works without a screen reader.

| Function | |
|---|---|
| `accessibility_tts_speak(text, interrupt, callback)` | returns the text's number, or an error below 0. `callback` may be `undefined` |
| `accessibility_tts_stop()` | stops the current text and forgets the waiting ones |
| `accessibility_tts_pause()`, `_resume()` | `Unsupported` on Android and Linux |
| `accessibility_tts_is_speaking()` | true while a text is spoken or waits |
| `accessibility_tts_get_voices(callback)` | `callback(voices)` once: `voices.success`, `voices.voices[]` with `id`, `name`, `language`, `is_default`, `online` |
| `accessibility_tts_set_voice(id)` | `""` = the system's own choice |
| `accessibility_tts_set_rate(rate)` | 0.25 to 4, 1 = normal |
| `accessibility_tts_set_pitch(pitch)` | 0.5 to 2 |
| `accessibility_tts_set_volume(volume)` | 0 to 1 |

- Voice, rate, pitch and volume count for the texts spoken after the call.
- Each text gets **exactly one** last event: Finished, Stopped or Failed.
- `position` and `length` count characters from 1, so `string_copy(text, position, length)` is the word. Some voices give no
  Word events (many online voices of browsers, some of Linux).
- On the web, GameMaker's own `string_copy` counts an emoji twice when it stands before the place you ask for. Put the word together
  with `string_char_at` there if your texts have emoji.
- Up to 256 texts can wait; a text can be 32768 bytes long.
- **HTML5:** browsers stay silent until the player has pressed something once. Speak from a press on.
- **Linux:** needs speech-dispatcher, which Ubuntu and Fedora have. Without it: `NoVoice`.

## 5. Elements: menus that a screen reader can read

A screen reader sees a GameMaker game as one picture. Elements tell it what is drawn there. They are not visible and don't
change the game: you draw as always, and describe the same things.

```gml
// Create
accessibility_element_set_space(display_get_gui_width(), display_get_gui_height(), true);
play = accessibility_element_add(AccessibilityRole.Button, "Play");
accessibility_element_set_hint(play, "Starts a new game");
accessibility_element_set_rect(play, 100, 200, 300, 60);

volume = accessibility_element_add(AccessibilityRole.Slider, "Volume");
accessibility_element_set_range(volume, 70, 0, 100);
accessibility_element_set_value(volume, "70 percent");

accessibility_element_listen(function(_action, _element) {
    switch (_action)
    {
        case AccessibilityAction.Focus: highlight(_element); break;      // move your own highlight
        case AccessibilityAction.Activate: press(_element); break;       // as if the player had pressed it
        case AccessibilityAction.Increment: change_slider(_element, 10); break;
        case AccessibilityAction.Decrement: change_slider(_element, -10); break;
    }
});

// whenever the player moves your own highlight with keys or a controller
accessibility_element_focus(play);
```

| Function | |
|---|---|
| `accessibility_element_add(role, label)` | returns its number. The order of adding is the reading order |
| `accessibility_element_remove(element)`, `_clear()`, `_exists(element)`, `_count()` | |
| `accessibility_element_set_space(width, height, keep_aspect)` | the coordinates that rectangles use: give your GUI layer's size. `keep_aspect`: true = centred with bars, as GameMaker draws with "keep aspect ratio" (its default); false = stretched over the window. `0, 0` = window pixels |
| `accessibility_element_set_rect(element, x, y, width, height)` | needed to touch it on a phone |
| `accessibility_element_set_label`, `_hint`, `_value` | the name, a longer explanation, what it says now |
| `accessibility_element_set_range(element, now, min, max)` | Slider and ProgressBar |
| `accessibility_element_set_enabled`, `_checked`, `_selected` | disabled: read as unavailable, cannot be pressed |
| `accessibility_element_focus(element)`, `_get_focus()` | moves the screen reader there, which reads it. 0 = none |
| `accessibility_element_listen(callback)`, `_unlisten()` | what the player does with the screen reader |

- Change an element when it changes in the game: that is cheap (4096 elements at most). When a page closes, call
  `accessibility_element_clear()` and add the next page's.
- The callback only comes for the **screen reader's** actions. Your own keys, mouse and touch work as before. With a phone's
  screen reader on, touches go to the reader first, so there the callback is how the game is played.
- After changing a slider, call `_set_range` and `_set_value`: the reader then says the new value.
- On HTML5 the elements are real, invisible page elements over the canvas. Enter and Space pressed in the page go to the game as
  always; a screen reader's own press arrives as Activate.

## 6. Tests

| Function | |
|---|---|
| `accessibility_simulate_setting(name, value)` | makes one field of the settings report a made-up value, with the callback |
| `accessibility_simulate_clear()` | back to the real ones |
| `accessibility_element_simulate(element, action)` | does what a screen reader would do |

Then try the real thing; it takes minutes and shows more than any test:

- Windows: Narrator, `Ctrl+Win+Enter`. NVDA is free: https://www.nvaccess.org
- macOS: VoiceOver, `Cmd+F5`. iPhone: Settings, Accessibility, VoiceOver.
- Android: Settings, Accessibility, TalkBack. Linux: Orca, `Alt+Super+S`.

## 7. General

`accessibility_get_version()` returns `"GMAccessibility 1.0.0 (Windows)"`. `accessibility_shutdown()` stops all speech, removes
the elements and the callbacks; it runs by itself at the end of the game. Errors are in `AccessibilityError`: Ok (0),
Unsupported (-1), InvalidArgument (-2), NoScreenReader (-3), NotFound (-4), NoVoice (-5), Failed (-6).
