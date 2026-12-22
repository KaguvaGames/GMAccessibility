// The autotest. Steps run one after the other; answers and events come a little later, so many steps wait until something is true.
// It speaks with volume 0. Nothing here needs a screen reader: what a real one says is tested apart (README, "Real screen readers").

function tt_start()
{
    global.tt_state = { passed: 0, failed: 0, lines: [], done: false, part: "", steps: [], at: 0, frames: 0, settings: [], actions: [], heard: [], voices: undefined, answers: 0,
        utterance: 0, second: 0, a: 0, b: 0, c: 0, all: [], began: 0 };
    tt_general();
    tt_announcing();
    tt_settings();
    tt_elements();
    tt_actions();
    tt_many();
    tt_voices();
    tt_speech();
    tt_restart();
    tt_do(function() { accessibility_shutdown(); });
}

function tt_ok(_ok, _what)
{
    var _t = global.tt_state;
    if (_ok) { _t.passed++; return; }
    _t.failed++;
    array_push(_t.lines, $"FAILED {_t.part}: {_what}");
    show_debug_message($"AC: FAILED {_t.part}: {_what}");
}
function tt_same(_is, _should, _what)
{
    var _ok = is_numeric(_is) && is_numeric(_should) ? abs(_is - _should) < 0.001 : _is == _should;
    tt_ok(_ok, $"{_what}: '{_is}' instead of '{_should}'");
}
function tt_line(_text) { array_push(global.tt_state.lines, "  " + _text); }
function tt_do(_function) { array_push(global.tt_state.steps, { run: _function, what: "" }); }
function tt_part(_name) { tt_do(method({ n: _name }, function() { array_push(global.tt_state.lines, n); global.tt_state.part = n; })); }
/// Waits up to 30 seconds until the function returns true
function tt_wait(_what, _function) { array_push(global.tt_state.steps, { run: _function, what: _what }); }
function tt_pause(_frames) { tt_wait("a pause", method({ n: _frames }, function() { return global.tt_state.frames >= n; })); }

function tt_step()
{
    var _t = global.tt_state;
    if (_t.done) return;
    var _until = current_time + 12;
    while (_t.at < array_length(_t.steps) && current_time < _until)
    {
        var _s = _t.steps[_t.at];
        if (_s.what == "") _s.run();
        else if (!_s.run())
        {
            if (_t.frames == 0) _t.began = current_time;
            _t.frames++;
            if (current_time - _t.began < 30000) return;
            tt_ok(false, $"waited in vain: {_s.what}");
        }
        else tt_ok(true, _s.what);
        _t.frames = 0;
        _t.at++;
    }
    if (_t.at >= array_length(_t.steps)) { _t.done = true; array_push(_t.lines, "done"); }
}

function tt_web() { return os_browser != browser_not_a_browser; }

// =====================================================================================================================================

function tt_general()
{
    tt_part("general");
    tt_do(function()
    {
        var _v = accessibility_get_version();
        tt_line(_v);
        tt_ok(string_pos("GMAccessibility 1.", _v) == 1, "version");
        accessibility_element_clear(); // the demo's own
        tt_same(accessibility_element_count(), 0, "no elements yet");
        tt_same(accessibility_element_get_focus(), 0, "no focus yet");
        tt_ok(!accessibility_tts_is_speaking(), "quiet at the start");
        var _on = accessibility_screen_reader_active(), _name = accessibility_screen_reader_name();
        tt_line($"screen reader: {bool(_on)} '{_name}'");
        tt_ok(is_string(_name), "its name is a text");
        tt_ok(!_on || !tt_web(), "browsers don't tell");
        accessibility_shutdown();
        accessibility_shutdown();
        tt_ok(string_length(accessibility_get_version()) > 10, "works after two shutdowns");
    });
}

function tt_announcing()
{
    tt_part("announcements");
    tt_do(function()
    {
        tt_same(accessibility_announce("", AccessibilityPriority.Polite), AccessibilityError.InvalidArgument, "empty text");
        tt_same(accessibility_announce("a", 2), AccessibilityError.InvalidArgument, "no such priority");
        tt_same(accessibility_announce("a", -1), AccessibilityError.InvalidArgument, "no such priority");
        tt_same(accessibility_announce(string_repeat("a", 32769), 0), AccessibilityError.InvalidArgument, "too long");
        tt_same(accessibility_say("", true), AccessibilityError.InvalidArgument, "say nothing");
        var _on = tt_web() || accessibility_screen_reader_active(), _should = _on ? AccessibilityError.Ok : AccessibilityError.NoScreenReader;
        tt_same(accessibility_announce("Self-test", AccessibilityPriority.Polite), _should, "polite");
        tt_same(accessibility_announce("Grüße <b>&amp;</b> \"日本\" 😀\nnew line", AccessibilityPriority.Assertive), _should, "every kind of letter");
        tt_same(accessibility_announce(string_repeat("a", 32768), 0), _should, "the longest text");
        var _stop = accessibility_announce_stop();
        if (tt_web() || os_type == os_linux) tt_same(_stop, AccessibilityError.Unsupported, "stop");
        else tt_same(_stop, _should, "stop");
    });
}

function tt_settings()
{
    tt_part("settings");
    tt_do(function()
    {
        var _s = accessibility_get_settings(), _names = ["screen_reader", "reduce_motion", "high_contrast", "reduce_transparency", "invert_colors", "color_help", "bold_text", "captions", "mono_audio", "dark_mode"], _line = "";
        for (var _i = 0; _i < array_length(_names); _i++)
        {
            var _v = struct_get(_s, _names[_i]);
            tt_ok(_v == -1 || _v == 0 || _v == 1, $"{_names[_i]} is unknown, off or on");
            _line += $"{_names[_i]} {_v}, ";
        }
        tt_line($"{_line}text_scale {_s.text_scale}");
        tt_ok(_s.text_scale == -1 || (_s.text_scale > 0.3 && _s.text_scale < 10), "text scale");
        tt_ok(!_s.simulated, "nothing made up");
        tt_same(accessibility_simulate_setting("nonsense", 1), AccessibilityError.InvalidArgument, "no such setting");
        tt_same(accessibility_simulate_setting("", 1), AccessibilityError.InvalidArgument, "no name");
        tt_same(accessibility_simulate_setting("reduce_motion", 2), AccessibilityError.InvalidArgument, "neither on nor off");
        tt_same(accessibility_simulate_setting("text_scale", 0), AccessibilityError.InvalidArgument, "no text at all");
        tt_same(accessibility_simulate_setting("text_scale", 5.1), AccessibilityError.InvalidArgument, "text too big");
        tt_same(accessibility_simulate_setting("text_scale", NaN), AccessibilityError.InvalidArgument, "not a number");
        tt_ok(!accessibility_get_settings().simulated, "refused values change nothing");
        global.tt_state.settings = [];
        tt_same(accessibility_settings_listen(function(_now) { array_push(global.tt_state.settings, _now); }), AccessibilityError.Ok, "listen");
    });
    tt_wait("the first call", function() { return array_length(global.tt_state.settings) == 1; });
    tt_do(function()
    {
        tt_ok(is_instanceof(global.tt_state.settings[0], AccessibilitySettings), "a struct of settings");
        accessibility_simulate_setting("reduce_motion", 1);
        accessibility_simulate_setting("captions", 1);
        accessibility_simulate_setting("text_scale", 1.75);
        accessibility_simulate_setting("text_scale", 1.75); // no change, no call
    });
    tt_wait("a call for each change", function() { return array_length(global.tt_state.settings) >= 4; });
    tt_pause(100);
    tt_do(function()
    {
        var _all = global.tt_state.settings, _s = array_last(_all);
        tt_same(array_length(_all), 4, "and no more");
        tt_same(_s.reduce_motion, 1, "reduce motion");
        tt_same(_s.captions, 1, "captions");
        tt_same(_s.text_scale, 1.75, "text scale");
        tt_ok(_s.simulated, "it says that it is made up");
        tt_same(accessibility_get_settings().text_scale, 1.75, "the same when asked");
        accessibility_simulate_clear();
    });
    tt_wait("a call when it is over", function() { return array_length(global.tt_state.settings) == 5; });
    tt_do(function()
    {
        tt_ok(!array_last(global.tt_state.settings).simulated, "real again");
        accessibility_settings_unlisten();
        accessibility_settings_unlisten();
        accessibility_simulate_setting("dark_mode", 1);
        accessibility_simulate_setting("dark_mode", 0);
    });
    tt_pause(20);
    tt_do(function()
    {
        tt_same(array_length(global.tt_state.settings), 5, "quiet after unlisten");
        accessibility_simulate_clear();
    });
}

function tt_elements()
{
    tt_part("elements");
    tt_do(function()
    {
        var _t = global.tt_state, _bad = AccessibilityError.InvalidArgument, _none = AccessibilityError.NotFound;
        accessibility_element_clear();
        _t.all = [];
        for (var _role = 0; _role < 10; _role++)
        {
            var _e = accessibility_element_add(_role, $"Element {_role}");
            tt_ok(_e > 0 && !array_contains(_t.all, _e), $"role {_role}");
            array_push(_t.all, _e);
        }
        tt_same(accessibility_element_count(), 10, "count");
        tt_same(accessibility_element_add(10, "a"), _bad, "no such role");
        tt_same(accessibility_element_add(-1, "a"), _bad, "no such role");
        tt_same(accessibility_element_add(2, string_repeat("a", 32769)), _bad, "label too long");
        var _plain = accessibility_element_add(AccessibilityRole.Button, "");
        tt_ok(_plain > 0, "a label can be empty");
        tt_same(accessibility_element_remove(_plain), 0, "remove");
        tt_same(accessibility_element_remove(_plain), _none, "only once");
        tt_ok(!accessibility_element_exists(_plain) && accessibility_element_exists(_t.all[0]), "exists");

        tt_same(accessibility_element_set_space(1280, 720, false), 0, "stretched space");
        tt_same(accessibility_element_set_space(1280, 720, true), 0, "space");
        tt_same(accessibility_element_set_space(1280, 0, true), _bad, "half a space");
        tt_same(accessibility_element_set_space(-1, 720, true), _bad, "space below 0");
        tt_same(accessibility_element_set_space(infinity, 720, true), _bad, "endless space");
        var _b = _t.all[AccessibilityRole.Button], _s = _t.all[AccessibilityRole.Slider], _p = _t.all[AccessibilityRole.ProgressBar], _k = _t.all[AccessibilityRole.CheckBox];
        tt_same(accessibility_element_set_rect(_b, 10, 20, 300, 40), 0, "rect");
        tt_same(accessibility_element_set_rect(_b, -50, -50, 0, 0), 0, "outside and empty");
        tt_same(accessibility_element_set_rect(_b, 0, 0, -1, 5), _bad, "width below 0");
        tt_same(accessibility_element_set_rect(_b, NaN, 0, 1, 1), _bad, "not a number");
        tt_same(accessibility_element_set_rect(99999, 0, 0, 1, 1), _none, "rect of nothing");

        tt_same(accessibility_element_set_label(_b, "Play \"now\" <i>&</i> 日本 😀"), 0, "label");
        tt_same(accessibility_element_set_hint(_b, "Starts"), 0, "hint");
        tt_same(accessibility_element_set_hint(_b, ""), 0, "no hint");
        tt_same(accessibility_element_set_value(_b, "new"), 0, "value");
        tt_same(accessibility_element_set_value(_b, string_repeat("é", 16385)), _bad, "value too long, in bytes");
        tt_same(accessibility_element_set_label(0, "a"), _none, "label of nothing");
        tt_same(accessibility_element_set_hint(-3, "a"), _none, "hint of nothing");
        tt_same(accessibility_element_set_value(99999, "a"), _none, "value of nothing");

        tt_same(accessibility_element_set_range(_s, 5, 0, 10), 0, "range");
        tt_same(accessibility_element_set_range(_p, -5, -10, 0), 0, "range below 0");
        tt_same(accessibility_element_set_range(_s, 11, 0, 10), _bad, "now is outside");
        tt_same(accessibility_element_set_range(_s, 5, 5, 5), _bad, "no room between the ends");
        tt_same(accessibility_element_set_range(_s, 5, 10, 0), _bad, "ends the wrong way round");
        tt_same(accessibility_element_set_range(_s, 5, 0, infinity), _bad, "no end");
        tt_same(accessibility_element_set_range(_b, 5, 0, 10), _bad, "a button has no range");
        tt_same(accessibility_element_set_range(99999, 5, 0, 10), _none, "range of nothing");

        tt_same(accessibility_element_set_checked(_k, true), 0, "check");
        tt_same(accessibility_element_set_checked(_t.all[AccessibilityRole.RadioButton], true), 0, "radio");
        tt_same(accessibility_element_set_checked(_b, true), _bad, "a button cannot be checked");
        tt_same(accessibility_element_set_selected(_t.all[AccessibilityRole.Tab], true), 0, "tab");
        tt_same(accessibility_element_set_selected(_t.all[AccessibilityRole.MenuItem], true), 0, "menu item");
        tt_same(accessibility_element_set_selected(_k, true), _bad, "a check box cannot be selected");
        tt_same(accessibility_element_set_enabled(_b, false), 0, "disable");
        tt_same(accessibility_element_set_enabled(_b, true), 0, "enable");
        tt_same(accessibility_element_set_enabled(99999, true), _none, "enable nothing");
        tt_same(accessibility_element_set_checked(99999, true), _none, "check nothing");
        tt_same(accessibility_element_set_selected(99999, true), _none, "select nothing");

        tt_same(accessibility_element_focus(_s), 0, "focus");
        tt_same(accessibility_element_get_focus(), _s, "who has it");
        tt_same(accessibility_element_focus(99999), _none, "focus on nothing");
        tt_same(accessibility_element_get_focus(), _s, "it stays");
        accessibility_element_remove(_s);
        tt_same(accessibility_element_get_focus(), 0, "gone with the element");
        accessibility_element_focus(_b);
        tt_same(accessibility_element_focus(0), 0, "no focus");
        tt_same(accessibility_element_get_focus(), 0, "none");
        tt_same(accessibility_element_count(), 9, "nine are left");
    });
    tt_pause(10); // the platform hears of it all
}

function tt_actions()
{
    tt_part("actions");
    tt_do(function()
    {
        var _t = global.tt_state;
        accessibility_element_clear();
        tt_same(accessibility_element_count(), 0, "clear");
        _t.a = accessibility_element_add(AccessibilityRole.Button, "A");
        _t.b = accessibility_element_add(AccessibilityRole.Slider, "B");
        _t.c = accessibility_element_add(AccessibilityRole.Text, "C");
        _t.actions = [];
        tt_same(accessibility_element_simulate(_t.a, AccessibilityAction.Activate), 0, "without a listener");
        tt_same(accessibility_element_listen(function(_action, _element) { array_push(global.tt_state.actions, "wrong"); }), 0, "listen");
        accessibility_element_listen(function(_action, _element) { array_push(global.tt_state.actions, [_action, _element]); });
        tt_same(accessibility_element_simulate(_t.a, AccessibilityAction.Focus), 0, "focus");
        tt_same(accessibility_element_get_focus(), _t.a, "it has the focus");
        tt_same(accessibility_element_simulate(_t.a, AccessibilityAction.Focus), 0, "again: no second call");
        tt_same(accessibility_element_simulate(_t.a, AccessibilityAction.Activate), 0, "press");
        tt_same(accessibility_element_simulate(_t.b, AccessibilityAction.Increment), 0, "up");
        tt_same(accessibility_element_simulate(_t.b, AccessibilityAction.Decrement), 0, "down");
        tt_same(accessibility_element_simulate(_t.a, AccessibilityAction.Increment), AccessibilityError.Failed, "a button doesn't go up");
        tt_same(accessibility_element_simulate(_t.b, AccessibilityAction.Activate), AccessibilityError.Failed, "a slider isn't pressed");
        tt_same(accessibility_element_simulate(_t.c, AccessibilityAction.Activate), AccessibilityError.Failed, "a text isn't pressed");
        tt_same(accessibility_element_simulate(_t.a, 4), AccessibilityError.InvalidArgument, "no such action");
        tt_same(accessibility_element_simulate(99999, 0), AccessibilityError.NotFound, "nobody there");
        accessibility_element_set_enabled(_t.a, false);
        tt_same(accessibility_element_simulate(_t.a, AccessibilityAction.Activate), AccessibilityError.Failed, "disabled");
        accessibility_element_focus(_t.b); // the game's own: no call
    });
    tt_wait("four calls", function() { return array_length(global.tt_state.actions) >= 4; });
    tt_pause(10);
    tt_do(function()
    {
        var _t = global.tt_state, _should = [[0, _t.a], [1, _t.a], [2, _t.b], [3, _t.b]];
        tt_same(array_length(_t.actions), 4, "no more than those");
        for (var _i = 0; _i < min(4, array_length(_t.actions)); _i++)
        {
            tt_ok(is_array(_t.actions[_i]) && _t.actions[_i][0] == _should[_i][0] && _t.actions[_i][1] == _should[_i][1], $"call {_i}: {_t.actions[_i]}");
        }
        accessibility_element_unlisten();
        accessibility_element_simulate(_t.b, AccessibilityAction.Increment);
    });
    tt_pause(10);
    tt_do(function() { tt_same(array_length(global.tt_state.actions), 4, "quiet after unlisten"); });
}

function tt_many()
{
    tt_part("many elements");
    tt_do(function()
    {
        accessibility_element_clear();
        var _begin = get_timer(), _bad = 0;
        global.tt_state.all = [];
        for (var _i = 0; _i < 4096; _i++)
        {
            var _e = accessibility_element_add(AccessibilityRole.Button, $"Button {_i}");
            if (_e <= 0) _bad++;
            array_push(global.tt_state.all, _e);
        }
        tt_same(_bad, 0, "4096 fit");
        tt_same(accessibility_element_add(AccessibilityRole.Button, "one more"), AccessibilityError.Failed, "and no more");
        var _made = get_timer();
        for (var _i = 0; _i < 200; _i++) accessibility_element_set_rect(global.tt_state.all[_i], _i, _i, 50, 20);
        tt_line($"4096 elements in {(_made - _begin) / 1000} ms, then 200 moves in {(get_timer() - _made) / 1000} ms");
    });
    tt_pause(5);
    tt_do(function()
    {
        accessibility_element_clear();
        tt_same(accessibility_element_count(), 0, "all gone");
        accessibility_element_clear();
    });
}

function tt_voices()
{
    tt_part("voices");
    tt_do(function()
    {
        tt_same(accessibility_tts_get_voices(function(_answer) { global.tt_state.voices = _answer; global.tt_state.answers++; }), 0, "ask");
    });
    tt_wait("the answer", function() { return global.tt_state.answers > 0; });
    tt_pause(60);
    tt_do(function()
    {
        var _t = global.tt_state, _v = _t.voices.voices, _n = array_length(_v), _standard = 0, _good = true, _line = "";
        tt_same(_t.answers, 1, "one answer");
        tt_same(_t.voices.success, _n > 0, "success means that there are voices");
        for (var _i = 0; _i < _n; _i++)
        {
            if (_v[_i].is_default) _standard++;
            if (!is_string(_v[_i].id) || _v[_i].id == "" || !is_string(_v[_i].name) || !is_string(_v[_i].language)) _good = false;
            if (_i < 3) _line += $"; {_v[_i].name} ({_v[_i].language})";
        }
        tt_ok(_good, "each has an id, a name and a language");
        tt_ok(_standard <= 1, "at most one is the system's choice");
        tt_line($"{_n} voices{_line}");
    });
}

/// The events of one text, in a row: "0113"
function tt_events(_id)
{
    var _h = global.tt_state.heard, _s = "";
    for (var _i = 0; _i < array_length(_h); _i++) if (_h[_i][1] == _id) _s += string(_h[_i][0]);
    return _s;
}
function tt_over(_id) { var _s = tt_events(_id); return _s != "" && real(string_char_at(_s, string_length(_s))) >= AccessibilityTtsEvent.Finished; }
function tt_hear(_event, _utterance, _position, _length) { array_push(global.tt_state.heard, [_event, _utterance, _position, _length]); }
/// string_copy, but right on the web too: there GameMaker's own counts an emoji before the place twice
function tt_cut(_text, _from, _count)
{
    if (os_browser == browser_not_a_browser) return string_copy(_text, _from, _count);
    var _out = "";
    for (var _i = _from; _i < _from + _count; _i++) _out += string_char_at(_text, _i);
    return _out;
}
function tt_can_speak() { return global.tt_state.voices != undefined && global.tt_state.voices.success; }

function tt_speech()
{
    tt_part("speech");
    tt_do(function()
    {
        var _bad = AccessibilityError.InvalidArgument;
        tt_same(accessibility_tts_speak("", false, tt_hear), _bad, "nothing to say");
        tt_same(accessibility_tts_speak(string_repeat("a", 32769), false, undefined), _bad, "too long");
        tt_same(accessibility_tts_set_rate(0.1), _bad, "too slow");
        tt_same(accessibility_tts_set_rate(4.1), _bad, "too fast");
        tt_same(accessibility_tts_set_rate(NaN), _bad, "not a speed");
        tt_same(accessibility_tts_set_pitch(0.4), _bad, "too low");
        tt_same(accessibility_tts_set_pitch(2.1), _bad, "too high");
        tt_same(accessibility_tts_set_volume(-0.1), _bad, "less than silent");
        tt_same(accessibility_tts_set_volume(1.1), _bad, "too loud");
        tt_same(accessibility_tts_set_voice(string_repeat("a", 1025)), _bad, "no voice has such an id");
        tt_same(accessibility_tts_set_volume(0), 0, "silent");
        tt_same(accessibility_tts_set_rate(2), 0, "fast");
        tt_same(accessibility_tts_stop(), 0, "stop when it is quiet");
        global.tt_state.heard = [];
        global.tt_state.a = accessibility_tts_speak("One two Grüße 日本 😀 five.", false, tt_hear);
        global.tt_state.b = accessibility_tts_speak("A <second> text & more.", false, tt_hear);
        tt_ok(global.tt_state.a > 0 && global.tt_state.b == global.tt_state.a + 1, "two texts");
        tt_ok(accessibility_tts_is_speaking(), "speaking");
        tt_same(array_length(global.tt_state.heard), 0, "no event before the call returns");
    });
    tt_wait("both are over", function() { return tt_over(global.tt_state.a) && tt_over(global.tt_state.b); });
    tt_pause(5);
    tt_do(function()
    {
        var _t = global.tt_state, _a = tt_events(_t.a), _b = tt_events(_t.b), _words = "";
        tt_line($"events {_a} and {_b}");
        tt_ok(!accessibility_tts_is_speaking(), "quiet again");
        tt_same(string_count("2", _a) + string_count("3", _a) + string_count("4", _a), 1, "one last event");
        if (!tt_can_speak()) { tt_ok(_a == "4" && _b == "4", "without voices both fail"); return; }
        tt_ok(string_char_at(_a, 1) == "0" && string_count("0", _a) == 1 && string_char_at(_a, string_length(_a)) == "2", "started, spoken, finished");
        tt_ok(string_char_at(_b, 1) == "0" && string_char_at(_b, string_length(_b)) == "2", "the second too");
        var _first_over = -1, _second_starts = -1, _last = 0, _order = true;
        for (var _i = 0; _i < array_length(_t.heard); _i++)
        {
            var _h = _t.heard[_i];
            if (_h[1] == _t.a && _h[0] == 2) _first_over = _i;
            if (_h[1] == _t.b && _h[0] == 0) _second_starts = _i;
            if (_h[1] != _t.a || _h[0] != 1) continue;
            _words += "[" + tt_cut("One two Grüße 日本 😀 five.", _h[2], _h[3]) + "]";
            if (_h[2] < _last) _order = false;
            _last = _h[2];
        }
        tt_ok(_first_over < _second_starts, "one after the other");
        tt_ok(_order, "words in their order");
        tt_line($"words {_words}");
        if (_words != "") tt_ok(string_pos("[One]", _words) == 1 && string_pos("[two]", _words) > 0 && string_pos("[five", _words) > 0, "the words are cut out right");
        if (string_pos("1", _b) > 0)
        {
            var _all = "";
            for (var _i = 0; _i < array_length(_t.heard); _i++) if (_t.heard[_i][1] == _t.b && _t.heard[_i][0] == 1) _all += string_copy("A <second> text & more.", _t.heard[_i][2], _t.heard[_i][3]) + "|";
            tt_ok(string_pos("second", _all) > 0 && string_pos("text|", _all) > 0, $"signs of XML don't move the words: {_all}");
        }
    });

    tt_part("pitch and voices");
    tt_do(function()
    {
        var _t = global.tt_state;
        _t.heard = [];
        accessibility_tts_set_pitch(1.5);
        _t.a = accessibility_tts_speak("High <and> & clear", false, tt_hear);
        accessibility_tts_set_pitch(1);
        accessibility_tts_set_voice("no such voice");
        _t.b = accessibility_tts_speak("Still here", false, tt_hear);
        if (tt_can_speak()) // the last voice that needs no internet: the test sends no text out of the device
        {
            var _list = _t.voices.voices;
            for (var _i = array_length(_list) - 1; _i >= 0; _i--) if (!_list[_i].online) { accessibility_tts_set_voice(_list[_i].id); break; }
        }
        _t.c = accessibility_tts_speak("Another voice", false, tt_hear);
        accessibility_tts_set_voice("");
    });
    tt_wait("the three are over", function() { return tt_over(global.tt_state.a) && tt_over(global.tt_state.b) && tt_over(global.tt_state.c); });
    tt_do(function()
    {
        var _t = global.tt_state, _all = "";
        if (!tt_can_speak()) return;
        for (var _i = 0; _i < array_length(_t.heard); _i++) if (_t.heard[_i][1] == _t.a && _t.heard[_i][0] == 1) _all += string_copy("High <and> & clear", _t.heard[_i][2], _t.heard[_i][3]) + "|";
        if (_all != "") tt_ok(string_pos("High|", _all) == 1 && string_ends_with(_all, "clear|"), $"words of a high voice: {_all}");
        tt_ok(string_ends_with(tt_events(_t.a), "2"), "high");
        tt_ok(string_ends_with(tt_events(_t.b), "2"), "an unknown voice: the system's own speaks");
        var _c = tt_events(_t.c);
        tt_ok(string_ends_with(_c, "2") || (array_last(_t.voices.voices).online && string_ends_with(_c, "4")), $"the last voice of the list: {_c}");
    });

    tt_part("stopping");
    tt_do(function()
    {
        var _t = global.tt_state;
        _t.heard = [];
        accessibility_tts_set_rate(1);
        _t.a = accessibility_tts_speak(string_repeat("A long sentence that takes its time. ", 40), false, tt_hear);
        _t.b = accessibility_tts_speak("Never spoken", false, tt_hear);
    });
    tt_wait("it starts", function() { return tt_events(global.tt_state.a) != ""; });
    tt_do(function()
    {
        var _t = global.tt_state;
        if (tt_can_speak()) tt_ok(accessibility_tts_is_speaking(), "speaking");
        accessibility_tts_stop();
        tt_ok(!accessibility_tts_is_speaking(), "stopped at once");
        accessibility_tts_set_rate(2);
        _t.c = accessibility_tts_speak("After the stop", true, tt_hear);
    });
    tt_wait("the next text", function() { return tt_over(global.tt_state.c); });
    tt_pause(30);
    tt_do(function()
    {
        var _t = global.tt_state;
        if (!tt_can_speak()) return;
        var _a = tt_events(_t.a);
        tt_ok(string_ends_with(_a, "3") && string_count("3", _a) == 1 && string_count("2", _a) == 0, $"the first was stopped: {_a}");
        tt_same(tt_events(_t.b), "3", "the second never started");
        tt_ok(string_ends_with(tt_events(_t.c), "2"), $"the third was spoken: {tt_events(_t.c)}");
        _t.heard = [];
        accessibility_tts_set_rate(1);
        _t.a = accessibility_tts_speak(string_repeat("Once more a long sentence. ", 40), false, tt_hear);
    });
    tt_wait("it speaks", function() { return !tt_can_speak() || string_pos("0", tt_events(global.tt_state.a)) > 0; });
    tt_do(function()
    {
        accessibility_tts_set_rate(2);
        global.tt_state.b = accessibility_tts_speak("Interrupting", true, tt_hear);
    });
    tt_wait("the interrupting text", function() { return tt_over(global.tt_state.b); });
    tt_do(function()
    {
        if (tt_can_speak()) tt_ok(string_ends_with(tt_events(global.tt_state.a), "3") && string_ends_with(tt_events(global.tt_state.b), "2"), "interrupted");
    });

    tt_part("pause");
    tt_do(function()
    {
        var _t = global.tt_state, _none = os_type == os_linux || os_type == os_android;
        if (tt_web() || !tt_can_speak()) { _t.a = 0; return; } // headless browsers have no voices to pause
        _t.heard = [];
        accessibility_tts_set_rate(1);
        _t.a = accessibility_tts_speak("This one waits for a while in the middle.", false, tt_hear);
        tt_same(accessibility_tts_pause(), _none ? AccessibilityError.Unsupported : AccessibilityError.Ok, "pause");
    });
    tt_pause(240);
    tt_do(function()
    {
        var _t = global.tt_state, _none = os_type == os_linux || os_type == os_android;
        if (_t.a == 0) return;
        if (!_none) tt_ok(!tt_over(_t.a), "not over while it is paused");
        tt_same(accessibility_tts_resume(), _none ? AccessibilityError.Unsupported : AccessibilityError.Ok, "resume");
    });
    tt_wait("it goes on to the end", function() { return global.tt_state.a == 0 || tt_over(global.tt_state.a); });
    tt_do(function() { if (global.tt_state.a != 0) tt_ok(string_ends_with(tt_events(global.tt_state.a), "2"), "finished after the pause"); });

    tt_part("a full queue");
    tt_do(function()
    {
        var _t = global.tt_state, _good = 0, _full = 0;
        _t.heard = [];
        for (var _i = 0; _i < 300; _i++)
        {
            var _id = accessibility_tts_speak($"Text {_i}", false, tt_hear);
            if (_id > 0) _good++;
            if (_id == AccessibilityError.Failed) _full++;
        }
        tt_ok(_good >= 256 && _good + _full == 300, $"{_good} wait, {_full} are refused");
        _t.a = _good;
        accessibility_tts_stop();
    });
    tt_wait("a last event for each", function()
    {
        var _n = 0, _h = global.tt_state.heard;
        for (var _i = 0; _i < array_length(_h); _i++) if (_h[_i][0] >= 2) _n++;
        return _n == global.tt_state.a;
    });
}

function tt_restart()
{
    tt_part("shutdown and again");
    tt_do(function()
    {
        var _t = global.tt_state;
        _t.heard = [];
        accessibility_tts_speak(string_repeat("Cut off by the shutdown. ", 20), false, tt_hear);
        accessibility_tts_speak("Me too", false, tt_hear);
        var _e = accessibility_element_add(AccessibilityRole.Button, "Gone");
        accessibility_element_focus(_e);
        accessibility_simulate_setting("dark_mode", 1);
        accessibility_shutdown();
        tt_same(accessibility_element_count(), 0, "no elements");
        tt_same(accessibility_element_get_focus(), 0, "no focus");
        tt_ok(!accessibility_tts_is_speaking(), "quiet");
        tt_ok(!accessibility_get_settings().simulated, "nothing made up");
        _t.heard = [];
        accessibility_tts_set_volume(0);
        accessibility_tts_set_rate(2);
        _t.a = accessibility_tts_speak("Back again", false, tt_hear);
        _t.b = accessibility_element_add(AccessibilityRole.Button, "Back");
        tt_ok(_t.a > 0 && _t.b > 0, "all works again");
    });
    tt_wait("speech after a shutdown", function() { return tt_over(global.tt_state.a); });
    tt_do(function()
    {
        var _t = global.tt_state;
        if (tt_can_speak()) tt_ok(string_ends_with(tt_events(_t.a), "2"), $"spoken: {tt_events(_t.a)}");
        for (var _i = 0; _i < array_length(_t.heard); _i++) tt_same(_t.heard[_i][1], _t.a, "no event of an old text");
        accessibility_element_clear();
    });
}
