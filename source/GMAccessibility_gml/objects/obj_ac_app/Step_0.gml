/// @desc Pages and the autotest
frames++;
if (page != undefined && page.index == 3) tt_step();
if (!autotest)
{
    page.step();
    if (reader_waits) { if (accessibility_screen_reader_active()) reader_waits = false; else frames = 0; } // GMACCESSIBILITY_READER=wait
    if (reader && demo_reader_step(frames, page)) { demo_note("end"); if (os_browser == browser_not_a_browser) game_end(); reader = false; }
    exit;
}

if (turn < 0 && frames < 30) exit; // let the window appear
if (turn >= 0)
{
    // each page is shown for a moment, then its picture is taken
    if (page.index == 3 && !global.tt_state.done) { frames = 0; exit; }
    if (frames == 20 && page.index == 0) { page.go(1); page.items[array_length(page.items) - 1].act(AccessibilityAction.Activate); }
    if (frames == 20 && page.index == 1) { page.go(1); page.spoken.from = 21; page.spoken.count = 6; }
    if (frames < 60) exit;
    if (frames == 60) { shot = ["menu", "speech", "settings", "tests"][page.index]; exit; }
    if (frames < 64) exit;
}
turn++;
frames = 0;
if (turn < array_length(order)) { open_page(order[turn]); exit; }

var _t = global.tt_state, _lines = _t.lines;
array_push(_lines, $"{_t.passed} passed, {_t.failed} failed");
array_push(_lines, "RESULT=" + (_t.failed == 0 && _t.passed > 100 ? "PASS" : "FAIL"));
for (var _i = 0; _i < array_length(_lines); _i++) show_debug_message("AC: " + _lines[_i]);
if (os_browser == browser_not_a_browser)
{
    var _f = file_text_open_write("gmaccessibility_autotest_log.txt");
    for (var _i = 0; _i < array_length(_lines); _i++) file_text_write_string(_f, _lines[_i] + "\n");
    file_text_close(_f);
}
autotest = false;
if (os_browser == browser_not_a_browser) game_end(_t.failed == 0 ? 0 : 1);
