/// The demo's controller: shows one page at a time, and runs the autotest
draw_set_font(fnt_ac_demo);
display_set_gui_size(DEMO_W, DEMO_H);
if (os_browser == browser_not_a_browser && os_type != os_android && os_type != os_ios) window_set_size(DEMO_W, DEMO_H);
surface_resize(application_surface, DEMO_W, DEMO_H);
page = undefined;

open_page = function(_index)
{
    accessibility_settings_unlisten();
    accessibility_simulate_clear();
    accessibility_tts_stop();
    if (autotest) accessibility_tts_set_volume(0); // a test makes no noise
    if (_index == 3 && (!variable_global_exists("tt_state") || global.tt_state.done)) tt_start();
    switch (_index)
    {
        case 0: page = new DemoMenu(); break;
        case 1: page = new DemoSpeech(); break;
        case 2: page = new DemoSettings(); break;
        case 3: page = _index == 3 && !global.tt_state.done && global.tt_state.at > 0 ? page : new DemoTests(); break;
    }
    // the tests listen for themselves
    if (_index < 3) accessibility_element_listen(function(_action, _element)
    {
        page.hear(_action, _element);
        if (reader) demo_note($"action {_action} element {_element}");
    });
};

/// GMACCESSIBILITY_<name>=1, the argument -<name>, or ?<name>=1 in a browser
var _asked = function(_name)
{
    if (os_browser == browser_not_a_browser && environment_get_variable("GMACCESSIBILITY_" + string_upper(_name)) != "") return true;
    for (var _i = 0; _i <= parameter_count(); _i++) if (string_pos(_name, parameter_string(_i)) > 0) return true;
    return false;
};
// autotest: tests, pictures of the pages, the log file, and the game ends. reader: for a test with a real screen reader
autotest = DEMO_AUTOTEST || _asked("autotest");
reader = !autotest && (DEMO_READER || _asked("reader"));
reader_waits = reader && os_browser == browser_not_a_browser && environment_get_variable("GMACCESSIBILITY_READER") == "wait";
order = [3, 0, 1, 2];
turn = -1;
shot = "";
frames = 0;
if (autotest) exception_unhandled_handler(function(_e)
{
    show_debug_message($"AC: exception {_e.longMessage}");
    if (os_browser == browser_not_a_browser)
    {
        var _f = file_text_open_write("gmaccessibility_autotest_log.txt");
        if (variable_global_exists("tt_state")) for (var _i = 0; _i < array_length(global.tt_state.lines); _i++) file_text_write_string(_f, global.tt_state.lines[_i] + "\n");
        file_text_write_string(_f, $"{_e.longMessage}\nRESULT=FAIL\n");
        file_text_close(_f);
    }
    return 1;
});
else open_page(0);
if (reader)
{
    file_delete("gmaccessibility_reader_log.txt");
    demo_note("start");
    accessibility_settings_listen(function(_s) {
        demo_note($"settings: reader {_s.screen_reader} '{_s.reader_name}', motion {_s.reduce_motion}, contrast {_s.high_contrast}, dark {_s.dark_mode}, text {_s.text_scale}");
    });
}
