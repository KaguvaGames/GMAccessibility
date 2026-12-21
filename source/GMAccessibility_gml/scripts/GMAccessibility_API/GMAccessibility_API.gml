// ##### extgen :: Auto-generated file do not edit!! #####

// #####################################################################
// # Macros
// #####################################################################

// #####################################################################
// # Enums
// #####################################################################

enum AccessibilityError
{
    Ok = 0,
    Unsupported = -1,
    InvalidArgument = -2,
    NoScreenReader = -3,
    NotFound = -4,
    NoVoice = -5,
    Failed = -6
}

enum AccessibilityPriority
{
    Polite = 0,
    Assertive = 1
}

enum AccessibilityState
{
    Unknown = -1,
    Off = 0,
    On = 1
}

enum AccessibilityRole
{
    Text = 0,
    Heading = 1,
    Button = 2,
    CheckBox = 3,
    RadioButton = 4,
    Slider = 5,
    ProgressBar = 6,
    Image = 7,
    MenuItem = 8,
    Tab = 9
}

enum AccessibilityAction
{
    Focus = 0,
    Activate = 1,
    Increment = 2,
    Decrement = 3
}

enum AccessibilityTtsEvent
{
    Started = 0,
    Word = 1,
    Finished = 2,
    Stopped = 3,
    Failed = 4
}

// #####################################################################
// # Constructors
// #####################################################################

/**
 * @returns {Struct.AccessibilitySettings}
 */
function AccessibilitySettings() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 1531759762;

    self.screen_reader = undefined;
    self.reader_name = undefined;
    self.reduce_motion = undefined;
    self.high_contrast = undefined;
    self.reduce_transparency = undefined;
    self.invert_colors = undefined;
    self.color_help = undefined;
    self.bold_text = undefined;
    self.captions = undefined;
    self.mono_audio = undefined;
    self.dark_mode = undefined;
    self.text_scale = undefined;
    self.simulated = undefined;

}

/**
 * @returns {Struct.AccessibilityVoice}
 */
function AccessibilityVoice() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 1901313699;

    self.id = undefined;
    self.name = undefined;
    self.language = undefined;
    self.is_default = undefined;
    self.online = undefined;

}

/**
 * @returns {Struct.AccessibilityVoices}
 */
function AccessibilityVoices() constructor
{
    /**
     * Internally generated hash for quick validation
     * @ignore
     */
    static __uid = 919953776;

    self.success = undefined;
    self.voices = undefined;

}

// #####################################################################
// # Codecs
// #####################################################################

/**
 * @func __AccessibilitySettings_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.AccessibilitySettings} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __AccessibilitySettings_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: screen_reader, type: Int32
        if (!is_numeric(self.screen_reader)) show_error($"{_where} :: self.screen_reader expected number", true);
        buffer_write(_buffer, buffer_s32, self.screen_reader);

        // field: reader_name, type: String
        if (!is_string(self.reader_name)) show_error($"{_where} :: self.reader_name expected string", true);
        __accessibility_put_text(_buffer, self.reader_name);

        // field: reduce_motion, type: Int32
        if (!is_numeric(self.reduce_motion)) show_error($"{_where} :: self.reduce_motion expected number", true);
        buffer_write(_buffer, buffer_s32, self.reduce_motion);

        // field: high_contrast, type: Int32
        if (!is_numeric(self.high_contrast)) show_error($"{_where} :: self.high_contrast expected number", true);
        buffer_write(_buffer, buffer_s32, self.high_contrast);

        // field: reduce_transparency, type: Int32
        if (!is_numeric(self.reduce_transparency)) show_error($"{_where} :: self.reduce_transparency expected number", true);
        buffer_write(_buffer, buffer_s32, self.reduce_transparency);

        // field: invert_colors, type: Int32
        if (!is_numeric(self.invert_colors)) show_error($"{_where} :: self.invert_colors expected number", true);
        buffer_write(_buffer, buffer_s32, self.invert_colors);

        // field: color_help, type: Int32
        if (!is_numeric(self.color_help)) show_error($"{_where} :: self.color_help expected number", true);
        buffer_write(_buffer, buffer_s32, self.color_help);

        // field: bold_text, type: Int32
        if (!is_numeric(self.bold_text)) show_error($"{_where} :: self.bold_text expected number", true);
        buffer_write(_buffer, buffer_s32, self.bold_text);

        // field: captions, type: Int32
        if (!is_numeric(self.captions)) show_error($"{_where} :: self.captions expected number", true);
        buffer_write(_buffer, buffer_s32, self.captions);

        // field: mono_audio, type: Int32
        if (!is_numeric(self.mono_audio)) show_error($"{_where} :: self.mono_audio expected number", true);
        buffer_write(_buffer, buffer_s32, self.mono_audio);

        // field: dark_mode, type: Int32
        if (!is_numeric(self.dark_mode)) show_error($"{_where} :: self.dark_mode expected number", true);
        buffer_write(_buffer, buffer_s32, self.dark_mode);

        // field: text_scale, type: Float64
        if (!is_numeric(self.text_scale)) show_error($"{_where} :: self.text_scale expected number", true);
        buffer_write(_buffer, buffer_f64, self.text_scale);

        // field: simulated, type: Bool
        if (!is_bool(self.simulated)) show_error($"{_where} :: self.simulated expected bool", true);
        buffer_write(_buffer, buffer_bool, self.simulated);

    }
}

/**
 * @func __AccessibilitySettings_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.AccessibilitySettings}
 * @ignore
 */
function __AccessibilitySettings_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new AccessibilitySettings();
    with (_inst)
    {
        // field: screen_reader, type: Int32
        self.screen_reader = buffer_read(_buffer, buffer_s32);

        // field: reader_name, type: String
        buffer_read(_buffer, buffer_u32);
        self.reader_name = buffer_read(_buffer, buffer_string);

        // field: reduce_motion, type: Int32
        self.reduce_motion = buffer_read(_buffer, buffer_s32);

        // field: high_contrast, type: Int32
        self.high_contrast = buffer_read(_buffer, buffer_s32);

        // field: reduce_transparency, type: Int32
        self.reduce_transparency = buffer_read(_buffer, buffer_s32);

        // field: invert_colors, type: Int32
        self.invert_colors = buffer_read(_buffer, buffer_s32);

        // field: color_help, type: Int32
        self.color_help = buffer_read(_buffer, buffer_s32);

        // field: bold_text, type: Int32
        self.bold_text = buffer_read(_buffer, buffer_s32);

        // field: captions, type: Int32
        self.captions = buffer_read(_buffer, buffer_s32);

        // field: mono_audio, type: Int32
        self.mono_audio = buffer_read(_buffer, buffer_s32);

        // field: dark_mode, type: Int32
        self.dark_mode = buffer_read(_buffer, buffer_s32);

        // field: text_scale, type: Float64
        self.text_scale = buffer_read(_buffer, buffer_f64);

        // field: simulated, type: Bool
        self.simulated = bool(buffer_read(_buffer, buffer_bool));

    }

    return _inst;
}

/**
 * @func __AccessibilityVoice_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.AccessibilityVoice} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __AccessibilityVoice_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: id, type: String
        if (!is_string(self.id)) show_error($"{_where} :: self.id expected string", true);
        __accessibility_put_text(_buffer, self.id);

        // field: name, type: String
        if (!is_string(self.name)) show_error($"{_where} :: self.name expected string", true);
        __accessibility_put_text(_buffer, self.name);

        // field: language, type: String
        if (!is_string(self.language)) show_error($"{_where} :: self.language expected string", true);
        __accessibility_put_text(_buffer, self.language);

        // field: is_default, type: Bool
        if (!is_bool(self.is_default)) show_error($"{_where} :: self.is_default expected bool", true);
        buffer_write(_buffer, buffer_bool, self.is_default);

        // field: online, type: Bool
        if (!is_bool(self.online)) show_error($"{_where} :: self.online expected bool", true);
        buffer_write(_buffer, buffer_bool, self.online);

    }
}

/**
 * @func __AccessibilityVoice_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.AccessibilityVoice}
 * @ignore
 */
function __AccessibilityVoice_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new AccessibilityVoice();
    with (_inst)
    {
        // field: id, type: String
        buffer_read(_buffer, buffer_u32);
        self.id = buffer_read(_buffer, buffer_string);

        // field: name, type: String
        buffer_read(_buffer, buffer_u32);
        self.name = buffer_read(_buffer, buffer_string);

        // field: language, type: String
        buffer_read(_buffer, buffer_u32);
        self.language = buffer_read(_buffer, buffer_string);

        // field: is_default, type: Bool
        self.is_default = bool(buffer_read(_buffer, buffer_bool));

        // field: online, type: Bool
        self.online = bool(buffer_read(_buffer, buffer_bool));

    }

    return _inst;
}

/**
 * @func __AccessibilityVoices_encode(_inst, _buffer, _offset, _where)
 * @param {Struct.AccessibilityVoices} _inst
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @param {String} _where
 * @ignore
 */
function __AccessibilityVoices_encode(_inst, _buffer, _offset, _where = _GMFUNCTION_)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);
    with (_inst)
    {
        // field: success, type: Bool
        if (!is_bool(self.success)) show_error($"{_where} :: self.success expected bool", true);
        buffer_write(_buffer, buffer_bool, self.success);

        // field: voices, type: struct AccessibilityVoice[]
        if (!is_array(self.voices)) show_error($"{_where} :: self.voices expected array", true);
        var __length__ = array_length(self.voices);
        buffer_write(_buffer, buffer_u32, __length__);
        for (var _i = 0; _i < __length__; ++_i)
        {
            if (self.voices[_i].__uid != 1901313699) show_error($"{_where} :: self.voices[_i] expected AccessibilityVoice", true);
            __AccessibilityVoice_encode(self.voices[_i], _buffer, buffer_tell(_buffer), _where);
        }

    }
}

/**
 * @func __AccessibilityVoices_decode(_buffer, _offset)
 * @param {Id.Buffer} _buffer
 * @param {Real} _offset
 * @returns {Struct.AccessibilityVoices}
 * @ignore
 */
function __AccessibilityVoices_decode(_buffer, _offset)
{
    buffer_seek(_buffer, buffer_seek_start, _offset);

    var _inst = new AccessibilityVoices();
    with (_inst)
    {
        // field: success, type: Bool
        self.success = bool(buffer_read(_buffer, buffer_bool));

        // field: voices, type: struct AccessibilityVoice[]
        var __length__ = buffer_read(_buffer, buffer_u32);
        self.voices = array_create(__length__);
        for (var _i = 0; _i < __length__; ++_i)
        {
            self.voices[_i] = __AccessibilityVoice_decode(_buffer, buffer_tell(_buffer));
        }

    }

    return _inst;
}

// #####################################################################
// # Functions
// #####################################################################

// Skipping function accessibility_get_version (no wrapper is required)


// Skipping function accessibility_shutdown (no wrapper is required)


// Skipping function accessibility_screen_reader_active (no wrapper is required)


// Skipping function accessibility_screen_reader_name (no wrapper is required)


// Skipping function accessibility_announce (no wrapper is required)


// Skipping function accessibility_announce_stop (no wrapper is required)


// Skipping function accessibility_say (no wrapper is required)


/**
 * @returns {Struct.AccessibilitySettings}
 */
function accessibility_get_settings()
{
    var __available__ = __GMAccessibility_is_available();
    if (!__available__) return;

    var __ret_buffer__ = __ext_core_get_ret_buffer();

    var __return_value__ = __accessibility_get_settings(buffer_get_address(__ret_buffer__), buffer_get_size(__ret_buffer__));

    var __result__ = undefined;
    __result__ = __AccessibilitySettings_decode(__ret_buffer__, buffer_tell(__ret_buffer__));
    return __result__;
}

/**
 * @param {Function} _callback
 * @returns {Real}
 */
function accessibility_settings_listen(_callback)
{
    var __available__ = __GMAccessibility_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMAccessibility_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _callback, type: Function
    if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
    var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
    buffer_write(__args_buffer__, buffer_u64, _callback_handle);

    var __return_value__ = __accessibility_settings_listen(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function accessibility_settings_unlisten (no wrapper is required)


// Skipping function accessibility_simulate_setting (no wrapper is required)


// Skipping function accessibility_simulate_clear (no wrapper is required)


/**
 * @param {Function} _callback
 * @returns {Real}
 */
function accessibility_tts_get_voices(_callback)
{
    var __available__ = __GMAccessibility_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMAccessibility_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _callback, type: Function
    if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
    var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
    buffer_write(__args_buffer__, buffer_u64, _callback_handle);

    var __return_value__ = __accessibility_tts_get_voices(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

/**
 * @param {String} _text
 * @param {Bool} _interrupt
 * @param {Function} _callback
 * @returns {Real}
 */
function accessibility_tts_speak(_text, _interrupt, _callback)
{
    var __available__ = __GMAccessibility_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMAccessibility_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _text, type: String
    if (!is_string(_text)) show_error($"{_GMFUNCTION_} :: _text expected string", true);
    __accessibility_put_text(__args_buffer__, _text);

    // param: _interrupt, type: Bool
    if (!is_bool(_interrupt)) show_error($"{_GMFUNCTION_} :: _interrupt expected bool", true);
    buffer_write(__args_buffer__, buffer_bool, _interrupt);

    // param: _callback, type: optional<Function>
    if (is_undefined(_callback))
    {
        buffer_write(__args_buffer__, buffer_bool, false);
    }
    else
    {
        buffer_write(__args_buffer__, buffer_bool, true);
        if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
        var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
        buffer_write(__args_buffer__, buffer_u64, _callback_handle);
    }

    var __return_value__ = __accessibility_tts_speak(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function accessibility_tts_stop (no wrapper is required)


// Skipping function accessibility_tts_pause (no wrapper is required)


// Skipping function accessibility_tts_resume (no wrapper is required)


// Skipping function accessibility_tts_is_speaking (no wrapper is required)


// Skipping function accessibility_tts_set_voice (no wrapper is required)


// Skipping function accessibility_tts_set_rate (no wrapper is required)


// Skipping function accessibility_tts_set_pitch (no wrapper is required)


// Skipping function accessibility_tts_set_volume (no wrapper is required)


// Skipping function accessibility_element_add (no wrapper is required)


// Skipping function accessibility_element_remove (no wrapper is required)


// Skipping function accessibility_element_clear (no wrapper is required)


// Skipping function accessibility_element_exists (no wrapper is required)


// Skipping function accessibility_element_count (no wrapper is required)


// Skipping function accessibility_element_set_space (no wrapper is required)


// Skipping function accessibility_element_set_rect (no wrapper is required)


// Skipping function accessibility_element_set_label (no wrapper is required)


// Skipping function accessibility_element_set_hint (no wrapper is required)


// Skipping function accessibility_element_set_value (no wrapper is required)


// Skipping function accessibility_element_set_range (no wrapper is required)


// Skipping function accessibility_element_set_enabled (no wrapper is required)


// Skipping function accessibility_element_set_checked (no wrapper is required)


// Skipping function accessibility_element_set_selected (no wrapper is required)


// Skipping function accessibility_element_focus (no wrapper is required)


// Skipping function accessibility_element_get_focus (no wrapper is required)


/**
 * @param {Function} _callback
 * @returns {Real}
 */
function accessibility_element_listen(_callback)
{
    var __available__ = __GMAccessibility_is_available();
    if (!__available__) return;

    var __dispatcher__ = __GMAccessibility_get_dispatcher();

    var __args_buffer__ = __ext_core_get_args_buffer();

    // param: _callback, type: Function
    if (!is_callable(_callback)) show_error($"{_GMFUNCTION_} :: _callback expected callable type", true);
    var _callback_handle = __ext_core_function_register(_callback, __dispatcher__);
    buffer_write(__args_buffer__, buffer_u64, _callback_handle);

    var __return_value__ = __accessibility_element_listen(buffer_get_address(__args_buffer__), buffer_tell(__args_buffer__));

    return __return_value__;
}

// Skipping function accessibility_element_unlisten (no wrapper is required)


// Skipping function accessibility_element_simulate (no wrapper is required)


/// @ignore
function __GMAccessibility_get_decoders()
{
    static __decoders__ = [
        __AccessibilitySettings_decode,
        __AccessibilityVoice_decode,
        __AccessibilityVoices_decode
    ];
    return __decoders__;
}
/// @ignore
function __GMAccessibility_get_dispatcher()
{
    static __dispatcher__ = new __GMNativeFunctionDispatcher(function(_buffer, _size) {
        // tools/patch_callbacks_web.py
        var _n = __GMAccessibility_invocation_handler(_buffer, _size);
        if (_n > 0 && os_browser != browser_not_a_browser)
        {
            var _b = __ext_core_get_async_buffer(); // writes "undefined" over the first byte
            buffer_set_used_size(_b, _n);
            buffer_poke(_b, 0, buffer_u8, EXT_CORE_GM_TYPE_ARRAY);
        }
        return _n;
    }, __GMAccessibility_get_decoders());
    return __dispatcher__;
}
/// @ignore
function __GMAccessibility_is_available()
{
    static __available__ = extension_exists("GMAccessibility");
    return __available__;
}
// #####################################################################
// # Exports
// #####################################################################

#export AccessibilityError, AccessibilityPriority, AccessibilityState, AccessibilityRole, AccessibilityAction, AccessibilityTtsEvent, AccessibilitySettings, AccessibilityVoice, AccessibilityVoices, accessibility_get_settings, accessibility_settings_listen, accessibility_tts_get_voices, accessibility_tts_speak, accessibility_element_listen

/// @ignore
function __accessibility_put_text(_buffer, _text)
{
    // tools/patch_callbacks_web.py
    var _at = buffer_tell(_buffer);
    buffer_write(_buffer, buffer_u32, string_byte_length(_text));
    buffer_write(_buffer, buffer_string, _text);
    if (os_browser != browser_not_a_browser) buffer_poke(_buffer, _at, buffer_u32, buffer_tell(_buffer) - _at - 5);
}
