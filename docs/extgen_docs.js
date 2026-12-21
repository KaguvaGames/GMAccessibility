/**
 * @function_partial accessibility_get_version
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial accessibility_shutdown
 * @function_end
 */

/**
 * @function_partial accessibility_screen_reader_active
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial accessibility_screen_reader_name
 * @returns {String}
 * @function_end
 */

/**
 * @function_partial accessibility_announce
 * @param {String} text
 * @param {Real} priority
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_announce_stop
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_say
 * @param {String} text
 * @param {Bool} interrupt
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_get_settings
 * @returns {Struct.AccessibilitySettings}
 * @function_end
 */

/**
 * @function_partial accessibility_settings_listen
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_settings_unlisten
 * @function_end
 */

/**
 * @function_partial accessibility_simulate_setting
 * @param {String} name
 * @param {Real} value
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_simulate_clear
 * @function_end
 */

/**
 * @function_partial accessibility_tts_get_voices
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_tts_speak
 * @param {String} text
 * @param {Bool} interrupt
 * @param {Function} [callback]
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_tts_stop
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_tts_pause
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_tts_resume
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_tts_is_speaking
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial accessibility_tts_set_voice
 * @param {String} id
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_tts_set_rate
 * @param {Real} rate
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_tts_set_pitch
 * @param {Real} pitch
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_tts_set_volume
 * @param {Real} volume
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_add
 * @param {Real} role
 * @param {String} label
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_remove
 * @param {Real} element
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_clear
 * @function_end
 */

/**
 * @function_partial accessibility_element_exists
 * @param {Real} element
 * @returns {Bool}
 * @function_end
 */

/**
 * @function_partial accessibility_element_count
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_set_space
 * @param {Real} width
 * @param {Real} height
 * @param {Bool} keep_aspect
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_set_rect
 * @param {Real} element
 * @param {Real} x
 * @param {Real} y
 * @param {Real} width
 * @param {Real} height
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_set_label
 * @param {Real} element
 * @param {String} label
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_set_hint
 * @param {Real} element
 * @param {String} hint
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_set_value
 * @param {Real} element
 * @param {String} value
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_set_range
 * @param {Real} element
 * @param {Real} now
 * @param {Real} minimum
 * @param {Real} maximum
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_set_enabled
 * @param {Real} element
 * @param {Bool} enabled
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_set_checked
 * @param {Real} element
 * @param {Bool} checked
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_set_selected
 * @param {Real} element
 * @param {Bool} selected
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_focus
 * @param {Real} element
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_get_focus
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_listen
 * @param {Function} callback
 * @returns {Real}
 * @function_end
 */

/**
 * @function_partial accessibility_element_unlisten
 * @function_end
 */

/**
 * @function_partial accessibility_element_simulate
 * @param {Real} element
 * @param {Real} action
 * @returns {Real}
 * @function_end
 */

/**
 * @struct_partial AccessibilitySettings
 * @member {Real} screen_reader
 * @member {String} reader_name
 * @member {Real} reduce_motion
 * @member {Real} high_contrast
 * @member {Real} reduce_transparency
 * @member {Real} invert_colors
 * @member {Real} color_help
 * @member {Real} bold_text
 * @member {Real} captions
 * @member {Real} mono_audio
 * @member {Real} dark_mode
 * @member {Real} text_scale
 * @member {Bool} simulated
 * @struct_end
 */

/**
 * @struct_partial AccessibilityVoice
 * @member {String} id
 * @member {String} name
 * @member {String} language
 * @member {Bool} is_default
 * @member {Bool} online
 * @struct_end
 */

/**
 * @struct_partial AccessibilityVoices
 * @member {Bool} success
 * @member {Array[Struct.AccessibilityVoice]} voices
 * @struct_end
 */

/**
 * @enum_partial AccessibilityError
 * @member Ok
 * @member Unsupported
 * @member InvalidArgument
 * @member NoScreenReader
 * @member NotFound
 * @member NoVoice
 * @member Failed
 * @enum_end
 */

/**
 * @enum_partial AccessibilityPriority
 * @member Polite
 * @member Assertive
 * @enum_end
 */

/**
 * @enum_partial AccessibilityState
 * @member Unknown
 * @member Off
 * @member On
 * @enum_end
 */

/**
 * @enum_partial AccessibilityRole
 * @member Text
 * @member Heading
 * @member Button
 * @member CheckBox
 * @member RadioButton
 * @member Slider
 * @member ProgressBar
 * @member Image
 * @member MenuItem
 * @member Tab
 * @enum_end
 */

/**
 * @enum_partial AccessibilityAction
 * @member Focus
 * @member Activate
 * @member Increment
 * @member Decrement
 * @enum_end
 */

/**
 * @enum_partial AccessibilityTtsEvent
 * @member Started
 * @member Word
 * @member Finished
 * @member Stopped
 * @member Failed
 * @enum_end
 */

