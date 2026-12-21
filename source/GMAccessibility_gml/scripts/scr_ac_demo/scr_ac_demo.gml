// The demo's pages. A page is a list of items; every item is drawn by the game and also told to the screen reader as an element.
// This is the whole pattern: accessibility_element_* when an item is made or changes, accessibility_element_focus when the highlight moves,
// and one callback that does what the keyboard and the mouse do too.
#macro DEMO_W 1280
#macro DEMO_H 720
#macro DEMO_AUTOTEST false
#macro DEMO_READER false

function demo_text(_x, _y, _text, _color = c_white, _scale = 0.75)
{
    draw_set_color(_color);
    draw_text_transformed(_x, _y, _text, _scale, _scale, 0);
    draw_set_color(c_white);
}

/// One thing on a page. _more: { hint, checked, selected, enabled, value, now, low, high, step, press : function(item), change : function(item) }
function DemoItem(_role, _label, _x, _y, _w, _h, _more = {}) constructor
{
    role = _role;
    label = _label;
    x = _x;
    y = _y;
    w = _w;
    h = _h;
    hint = _more[$ "hint"] ?? "";
    value = _more[$ "value"] ?? "";
    checked = _more[$ "checked"] ?? false;
    selected = _more[$ "selected"] ?? false;
    enabled = _more[$ "enabled"] ?? true;
    press = _more[$ "press"];
    change = _more[$ "change"];
    ranged = _more[$ "high"] != undefined;
    now = _more[$ "now"] ?? 0;
    low = _more[$ "low"] ?? 0;
    high = _more[$ "high"] ?? 1;
    pace = _more[$ "step"] ?? 1;

    /// Tells the screen reader what the item looks like now. Calls that change nothing cost nothing
    static tell = function()
    {
        accessibility_element_set_label(element, label);
        accessibility_element_set_value(element, value);
        accessibility_element_set_enabled(element, enabled);
        if (ranged) accessibility_element_set_range(element, now, low, high);
        if (role == AccessibilityRole.CheckBox || role == AccessibilityRole.RadioButton) accessibility_element_set_checked(element, checked);
        if (role == AccessibilityRole.Tab) accessibility_element_set_selected(element, selected);
    };

    /// Can the highlight stop here? Plain text is only for the screen reader
    static stops = function() { return role != AccessibilityRole.Text && role != AccessibilityRole.Heading && role != AccessibilityRole.ProgressBar; };

    static act = function(_action)
    {
        if (!enabled) return;
        if (role == AccessibilityRole.Slider)
        {
            if (_action == AccessibilityAction.Increment) now = min(high, now + pace);
            if (_action == AccessibilityAction.Decrement) now = max(low, now - pace);
            if (change != undefined) change(self);
        }
        else if (_action == AccessibilityAction.Activate)
        {
            if (role == AccessibilityRole.CheckBox) checked = !checked;
            if (press != undefined) press(self);
        }
        tell();
    };

    static draw = function(_lit)
    {
        var _soft = enabled ? c_white : #7f8c99;
        if (role == AccessibilityRole.Heading) { demo_text(x, y, label, c_white, 1.3); return; }
        if (role == AccessibilityRole.Text) { demo_text(x, y, value == "" ? label : $"{label}: {value}", #c9d6e2); return; }
        draw_set_color(role == AccessibilityRole.Tab ? (selected ? #2f6f8f : #26313d) : #2b3a49);
        draw_roundrect_ext(x, y, x + w - 1, y + h - 1, 10, 10, false);
        if (ranged)
        {
            draw_set_color(role == AccessibilityRole.Slider ? #2f6fb5 : #4d8f6d);
            draw_roundrect_ext(x, y, x + max(12, w * (now - low) / (high - low)) - 1, y + h - 1, 10, 10, false);
        }
        var _in = 16;
        if (role == AccessibilityRole.CheckBox || role == AccessibilityRole.RadioButton)
        {
            draw_set_color(checked ? #ffd166 : #56687a);
            if (role == AccessibilityRole.CheckBox) draw_rectangle(x + 16, y + h / 2 - 10, x + 36, y + h / 2 + 10, !checked);
            else draw_circle(x + 26, y + h / 2, 10, !checked);
            _in = 50;
        }
        demo_text(x + _in, y + h / 2 - 14, value == "" ? label : $"{label}: {value}", _soft);
        if (_lit)
        {
            draw_set_color(#ffd166);
            for (var _i = 2; _i < 6; _i++) draw_roundrect_ext(x - _i, y - _i, x + w - 1 + _i, y + h - 1 + _i, 12, 12, true);
        }
        draw_set_color(c_white);
    };

    element = accessibility_element_add(role, label);
    accessibility_element_set_rect(element, x, y, w, h);
    accessibility_element_set_hint(element, hint);
    tell();
}

/// A page: the tabs, then its own items
function DemoPage(_index) constructor
{
    static names = ["Menu", "Speech", "Settings", "Tests"];
    index = _index;
    items = [];
    lit = -1;
    spoken = { text: "", from: 0, count: 0, note: "" };

    static add = function(_role, _label, _x, _y, _w, _h, _more = {})
    {
        var _item = new DemoItem(_role, _label, _x, _y, _w, _h, _more);
        array_push(items, _item);
        return _item;
    };

    /// Moves the highlight. The screen reader follows, or it was the screen reader that moved
    static light = function(_at)
    {
        if (_at == lit) return;
        lit = _at;
        accessibility_element_focus(_at < 0 ? 0 : items[_at].element);
    };

    /// What the screen reader's user does arrives here
    static hear = function(_action, _element)
    {
        for (var _i = 0; _i < array_length(items); _i++)
        {
            if (items[_i].element != _element) continue;
            if (_action == AccessibilityAction.Focus) lit = _i;
            else items[_i].act(_action);
            return;
        }
    };

    static go = function(_by)
    {
        var _n = array_length(items), _at = lit < 0 ? (_by > 0 ? 3 : _n) : lit;
        for (var _i = 0; _i < _n; _i++)
        {
            _at = (_at + _by + _n) mod _n;
            if (items[_at].stops()) break;
        }
        light(_at);
    };

    static step = function()
    {
        if (keyboard_check_pressed(vk_down)) go(1);
        if (keyboard_check_pressed(vk_up)) go(-1);
        if (lit >= 0)
        {
            var _item = items[lit];
            if (keyboard_check_pressed(vk_enter) || keyboard_check_pressed(vk_space)) _item.act(AccessibilityAction.Activate);
            else if (keyboard_check_pressed(vk_right)) _item.act(AccessibilityAction.Increment);
            else if (keyboard_check_pressed(vk_left)) _item.act(AccessibilityAction.Decrement);
        }
        if (!device_mouse_check_button_pressed(0, mb_left)) return;
        var _mx = device_mouse_x_to_gui(0), _my = device_mouse_y_to_gui(0);
        for (var _i = 0; _i < array_length(items); _i++)
        {
            var _m = items[_i];
            if (!_m.stops() || !point_in_rectangle(_mx, _my, _m.x, _m.y, _m.x + _m.w - 1, _m.y + _m.h - 1)) continue;
            light(_i);
            if (_m.role == AccessibilityRole.Slider) _m.act(_mx > _m.x + _m.w * (_m.now - _m.low) / (_m.high - _m.low) ? AccessibilityAction.Increment : AccessibilityAction.Decrement);
            else _m.act(AccessibilityAction.Activate);
            return;
        }
    };

    static draw = function()
    {
        for (var _i = 0; _i < array_length(items); _i++) items[_i].draw(_i == lit);
    };

    accessibility_element_clear();
    accessibility_element_set_space(DEMO_W, DEMO_H, true);
    for (var _i = 0; _i < array_length(names); _i++)
    {
        add(AccessibilityRole.Tab, names[_i], 16 + _i * 200, 14, 190, 48, { selected: _i == index, press: method({ to: _i }, function() { obj_ac_app.open_page(to); }) });
    }
}

/// A game's main menu
function DemoMenu() : DemoPage(0) constructor
{
    add(AccessibilityRole.Heading, "Space Garden", 120, 100, 500, 50);
    status = add(AccessibilityRole.Text, "Welcome back", 120, 156, 700, 30);
    add(AccessibilityRole.Button, "Play", 120, 210, 420, 60, { hint: "Starts a new game", press: method(self, function() { say("The game starts"); }) });
    add(AccessibilityRole.Button, "Play online", 120, 285, 420, 60, { enabled: false, hint: "Needs the internet" });
    add(AccessibilityRole.CheckBox, "Music", 120, 360, 420, 60, { checked: true });
    add(AccessibilityRole.Slider, "Volume", 120, 435, 420, 60, { now: 70, low: 0, high: 100, step: 10, value: "70 percent", change: function(_item) { _item.value = $"{_item.now} percent"; } });
    add(AccessibilityRole.ProgressBar, "Story", 120, 510, 420, 60, { now: 40, low: 0, high: 100, value: "40 percent" });
    levels = [];
    for (var _i = 0; _i < 3; _i++)
    {
        array_push(levels, add(AccessibilityRole.RadioButton, ["Easy", "Normal", "Hard"][_i], 640, 210 + _i * 75, 300, 60, { checked: _i == 1, press: method(self, function(_item)
        {
            for (var _k = 0; _k < 3; _k++)
            {
                levels[_k].checked = levels[_k] == _item;
                levels[_k].tell();
            }
            say($"{_item.label} chosen");
        }) }));
    }
    /// A message on the screen, for the ears too
    static say = function(_text)
    {
        status.label = _text;
        status.tell();
        accessibility_say(_text, false);
    };
    static draw_more = function()
    {
        demo_text(120, 610, "Arrows, Enter or the mouse. With a screen reader: its own keys or gestures work too.", #7f8c99);
    };
}

/// The system's voices
function DemoSpeech() : DemoPage(1) constructor
{
    voices = [];
    sentence = "The garden is quiet. Three small robots water the moon flowers, and one of them sings.";
    add(AccessibilityRole.Heading, "Text to speech", 120, 100, 500, 50);
    add(AccessibilityRole.Button, "Read aloud", 120, 210, 300, 60, { press: method(self, function() { read(true); }) });
    add(AccessibilityRole.Button, "Add to the queue", 440, 210, 300, 60, { press: method(self, function() { read(false); }) });
    add(AccessibilityRole.Button, "Stop", 760, 210, 300, 60, { press: function() { accessibility_tts_stop(); } });
    add(AccessibilityRole.Slider, "Speed", 120, 300, 620, 60, { now: 1, low: 0.5, high: 3, step: 0.25, change: function(_item) { accessibility_tts_set_rate(_item.now); _item.value = string_format(_item.now, 1, 2); }, value: "1.00" });
    add(AccessibilityRole.Slider, "Pitch", 120, 375, 620, 60, { now: 1, low: 0.5, high: 2, step: 0.25, change: function(_item) { accessibility_tts_set_pitch(_item.now); _item.value = string_format(_item.now, 1, 2); }, value: "1.00" });
    chooser = add(AccessibilityRole.Slider, "Voice", 120, 450, 940, 60, { now: 0, low: 0, high: 1, step: 1, value: "the system's own", change: method(self, function(_item)
    {
        var _n = min(round(_item.now), array_length(voices));
        accessibility_tts_set_voice(_n == 0 ? "" : voices[_n - 1].id);
        _item.value = _n == 0 ? "the system's own" : $"{voices[_n - 1].name} ({voices[_n - 1].language})";
    }) });
    accessibility_tts_get_voices(method(self, function(_answer)
    {
        voices = _answer.voices;
        chooser.high = max(1, array_length(voices));
        chooser.tell();
    }));
    static read = function(_now)
    {
        var _id = accessibility_tts_speak(sentence, _now, method(self, function(_event, _utterance, _position, _length)
        {
            if (_event == AccessibilityTtsEvent.Word) { spoken.from = _position; spoken.count = _length; }
            if (_event >= AccessibilityTtsEvent.Finished) spoken.count = 0;
            spoken.note = $"text {_utterance}: {["started", "word", "finished", "stopped", "failed"][_event]}";
        }));
        if (_id < 0) spoken.note = $"error {_id}";
    };
    static draw_more = function()
    {
        // the word that is spoken now, in yellow
        var _x = 120, _before = string_copy(sentence, 1, spoken.from - 1), _word = string_copy(sentence, spoken.from, spoken.count);
        demo_text(_x, 156, sentence, #c9d6e2);
        if (spoken.count > 0) demo_text(_x + string_width(_before) * 0.75, 156, _word, #ffd166);
        demo_text(120, 540, $"{array_length(voices)} voices. {spoken.note}", #7f8c99);
    };
}

/// The player's settings, as the system knows them
function DemoSettings() : DemoPage(2) constructor
{
    static names_ = ["screen_reader", "reduce_motion", "high_contrast", "reduce_transparency", "invert_colors", "color_help", "bold_text", "captions", "mono_audio", "dark_mode"];
    now = undefined;
    rows = [];
    clock = 0;
    add(AccessibilityRole.Heading, "Your settings", 120, 100, 500, 50);
    for (var _i = 0; _i < array_length(names_); _i++) array_push(rows, add(AccessibilityRole.Text, string_replace_all(names_[_i], "_", " "), 120, 170 + _i * 36, 460, 32));
    size = add(AccessibilityRole.Text, "text size", 120, 170 + 360, 460, 32);
    add(AccessibilityRole.CheckBox, "Pretend: reduce motion", 640, 170, 460, 60, { press: function(_item) { accessibility_simulate_setting("reduce_motion", !_item.checked ? 0 : 1); } });
    add(AccessibilityRole.CheckBox, "Pretend: big text", 640, 245, 460, 60, { press: function(_item) { accessibility_simulate_setting("text_scale", _item.checked ? 1.6 : 1); } });
    accessibility_settings_listen(method(self, function(_settings)
    {
        now = _settings;
        for (var _i = 0; _i < array_length(rows); _i++)
        {
            rows[_i].value = ["not told", "off", "on"][struct_get(_settings, names_[_i]) + 1];
            rows[_i].tell();
        }
        if (_settings.reader_name != "") { rows[0].value = _settings.reader_name; rows[0].tell(); }
        size.value = _settings.text_scale < 0 ? "not told" : $"{round(_settings.text_scale * 100)} percent";
        size.tell();
    }));
    static draw_more = function()
    {
        // what a game does with them
        var _calm = now != undefined && now.reduce_motion == AccessibilityState.On, _big = now != undefined && now.text_scale > 0 ? now.text_scale : 1;
        if (!_calm) clock++;
        demo_text(640, 330, _calm ? "The ball stands still for you" : "The ball bounces", #c9d6e2, 0.75 * clamp(_big, 1, 1.8));
        draw_set_color(#ffd166);
        draw_circle(870, 540 - (_calm ? 0 : abs(sin(clock / 20)) * 90), 26, false);
        draw_set_color(c_white);
    };
}

function DemoTests() : DemoPage(3) constructor
{
    static draw_more = function()
    {
        var _t = global.tt_state, _n = array_length(_t.lines), _from = max(0, _n - 20);
        demo_text(120, 84, $"{_t.passed} passed, {_t.failed} failed{_t.done ? "" : ", testing " + _t.part}", _t.failed == 0 ? #81b29a : #e07a5f, 1);
        for (var _i = _from; _i < _n; _i++) demo_text(120, 130 + (_i - _from) * 28, _t.lines[_i], #c9d6e2);
    };
}

// =====================================================================================================================================
// For tests with a real screen reader (GMACCESSIBILITY_READER=1 or -reader): does things at known times and writes down what it did and what
// came back, so it can be compared with what the screen reader said
// =====================================================================================================================================

function demo_note(_text)
{
    show_debug_message($"AC: {_text}");
    if (os_browser != browser_not_a_browser) return;
    var _f = file_text_open_append("gmaccessibility_reader_log.txt");
    file_text_write_string(_f, $"{current_time} {_text}\n");
    file_text_close(_f);
}

function demo_reader_step(_frame, _page)
{
    switch (_frame)
    {
        case 120:
        {
            var _s = accessibility_get_settings();
            demo_note($"reader {_s.screen_reader} '{_s.reader_name}'");
            break;
        }
        case 180: demo_note($"announce polite {accessibility_announce("Green robots arrive", AccessibilityPriority.Polite)}"); break;
        case 420: demo_note($"announce assertive {accessibility_announce("Watch out, a comet", AccessibilityPriority.Assertive)}"); break;
        case 660: _page.light(6); demo_note("focus Play"); break;
        case 900: _page.light(8); demo_note("focus Music"); break;
        case 1140: _page.light(9); demo_note("focus Volume"); break;
        case 1380: _page.items[9].act(AccessibilityAction.Increment); demo_note("Volume 80"); break;
        case 1620: _page.light(12); demo_note("focus Normal"); break;
        case 1860: demo_note($"say {accessibility_say("Good bye", false)}"); break;
    }
    return _frame > 2100;
}
