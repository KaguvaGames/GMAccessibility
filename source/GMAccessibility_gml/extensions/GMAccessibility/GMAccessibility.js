// GMAccessibility for HTML5 (hand written; extgen makes no web code).
//
// Screen readers in a browser read the page, not the canvas. So the elements are real, invisible page elements laid over the canvas, and
// announcements go into live regions. Speech is the Web Speech API. The rules (arguments, queue, events) are those of source/src/core/ac_core.cpp.
//
// The generated GML calls the same __EXT_NATIVE__* functions as on other platforms, with the same buffers: struct results are written at the
// start of the return buffer, and callbacks are packets that __EXT_NATIVE__GMAccessibility_invocation_handler hands over every frame.
(function () {
    "use strict";

    var OK = 0, UNSUPPORTED = -1, INVALID_ARGUMENT = -2, NOT_FOUND = -4, FAILED = -6;
    var UNKNOWN = -1, OFF = 0, ON = 1;
    var TEXT = 0, HEADING = 1, BUTTON = 2, CHECK_BOX = 3, RADIO_BUTTON = 4, SLIDER = 5, PROGRESS_BAR = 6, IMAGE = 7, MENU_ITEM = 8, TAB = 9;
    var FOCUS = 0, ACTIVATE = 1, INCREMENT = 2, DECREMENT = 3;
    var STARTED = 0, WORD = 1, FINISHED = 2, STOPPED = 3, SPEECH_FAILED = 4;
    var MAX_TEXT = 32768, MAX_QUEUE = 256, MAX_ELEMENTS = 4096;
    // codec ids: the order of the structs in spec.gmidl
    var CODEC_SETTINGS = 0, CODEC_VOICES = 2;
    var GM_ARRAY = 254, GM_TYPED_STRUCT = 249, GM_S32 = 6;

    // ---------------------------------------------------------------------------------------------------------------------------------------
    // Bytes (little endian, like every GameMaker buffer)
    // ---------------------------------------------------------------------------------------------------------------------------------------
    var encoder = new TextEncoder();
    function Writer() { this.bytes = []; }
    Writer.prototype.u8 = function (v) { this.bytes.push(v & 255); return this; };
    Writer.prototype.u16 = function (v) { this.bytes.push(v & 255, (v >> 8) & 255); return this; };
    Writer.prototype.s32 = function (v) { this.bytes.push(v & 255, (v >>> 8) & 255, (v >>> 16) & 255, (v >>> 24) & 255); return this; };
    Writer.prototype.bool = function (v) { return this.u8(v ? 1 : 0); };
    Writer.prototype.f64 = function (v) {
        var d = new DataView(new ArrayBuffer(8));
        d.setFloat64(0, v, true);
        for (var i = 0; i < 8; i++) this.bytes.push(d.getUint8(i));
        return this;
    };
    Writer.prototype.raw = function (a) { for (var i = 0; i < a.length; i++) this.bytes.push(a[i]); return this; };
    Writer.prototype.str = function (s) {
        var b = encoder.encode(String(s));
        return this.s32(b.length).raw(b).u8(0);
    };
    Writer.prototype.into = function (ab) {
        if (!(ab instanceof ArrayBuffer) || ab.byteLength < this.bytes.length) return false;
        new Uint8Array(ab).set(this.bytes, 0);
        return true;
    };

    function writeSettings(w, s) {
        w.s32(s.screen_reader).str(s.reader_name).s32(s.reduce_motion).s32(s.high_contrast).s32(s.reduce_transparency).s32(s.invert_colors)
            .s32(s.color_help).s32(s.bold_text).s32(s.captions).s32(s.mono_audio).s32(s.dark_mode).f64(s.text_scale).bool(s.simulated);
    }
    function writeVoices(w, v) {
        w.bool(v.success).s32(v.voices.length);
        for (var i = 0; i < v.voices.length; i++) {
            var one = v.voices[i];
            w.str(one.id).str(one.name).str(one.language).bool(one.is_default).bool(one.online);
        }
    }

    var packets = [];
    function readHandle(ab, at) {
        if (!(ab instanceof ArrayBuffer) || ab.byteLength < at + 8) return null;
        return new Uint8Array(ab.slice(at, at + 8));
    }
    function callStruct(handle, codec, write, value) {
        if (!handle) return;
        var w = new Writer().raw(handle).u8(1).u8(GM_ARRAY).u16(1).u8(GM_TYPED_STRUCT).s32(codec);
        write(w, value);
        packets.push(w.bytes);
    }
    function callNumbers(handle, numbers) {
        if (!handle) return;
        var w = new Writer().raw(handle).u8(1).u8(GM_ARRAY).u16(numbers.length);
        for (var i = 0; i < numbers.length; i++) w.u8(GM_S32).s32(numbers[i]);
        packets.push(w.bytes);
    }
    function release(handle) { if (handle) packets.push(new Writer().raw(handle).u8(2).bytes); }

    function byteLength(t) { return encoder.encode(t).length; }
    function goodText(t) { return typeof t === "string" && t.length > 0 && t.length <= MAX_TEXT && byteLength(t) <= MAX_TEXT; }
    function finite() {
        for (var i = 0; i < arguments.length; i++) if (typeof arguments[i] !== "number" || !isFinite(arguments[i])) return false;
        return true;
    }
    function letters(t) { return Array.from(t).length; }

    // GameMaker's web export writes an emoji into a buffer as its two halves, 3 bytes each. That is no valid UTF-8: they are joined here
    function textFrom(bytes) {
        var out = [];
        for (var i = 0; i < bytes.length; i++) {
            if (bytes[i] === 0xED && (bytes[i + 1] & 0xF0) === 0xA0 && bytes[i + 3] === 0xED && (bytes[i + 4] & 0xF0) === 0xB0) {
                var c = 0x10000 + ((bytes[i + 1] & 15) << 16 | (bytes[i + 2] & 63) << 10 | (bytes[i + 4] & 15) << 6 | bytes[i + 5] & 63);
                out.push(0xF0 | c >> 18, 0x80 | c >> 12 & 63, 0x80 | c >> 6 & 63, 0x80 | c & 63);
                i += 5;
            } else out.push(bytes[i]);
        }
        return new TextDecoder().decode(new Uint8Array(out));
    }

    // ---------------------------------------------------------------------------------------------------------------------------------------
    // The page: a layer over the canvas with the elements, and two live regions
    // ---------------------------------------------------------------------------------------------------------------------------------------
    var HIDDEN = "position:absolute;width:1px;height:1px;margin:-1px;padding:0;border:0;overflow:hidden;clip:rect(0 0 0 0);clip-path:inset(50%);white-space:nowrap;";
    var page = null; // { layer, polite, assertive, canvas, observer }

    function canvasNow() {
        return document.getElementById("canvas") || document.querySelector("canvas");
    }

    // Inside whatever fills the screen, otherwise a full screen game would hide it
    function home() {
        var f = document.fullscreenElement || document.webkitFullscreenElement;
        return f && f.tagName !== "CANVAS" ? f : document.body;
    }

    function openPage() {
        if (page) return page;
        if (!document.body) return null;
        var region = function (politeness) {
            var d = document.createElement("div");
            d.setAttribute("aria-live", politeness);
            d.setAttribute("aria-relevant", "additions");
            d.setAttribute("data-gmaccessibility", politeness);
            d.style.cssText = HIDDEN;
            return d;
        };
        var layer = document.createElement("div");
        // "application": the keys go to the game, as they do in a program, and not to the screen reader's own reading commands
        layer.setAttribute("role", "application");
        layer.setAttribute("data-gmaccessibility", "elements");
        layer.style.cssText = "position:fixed;overflow:hidden;pointer-events:none;opacity:0;margin:0;padding:0;border:0;";
        layer.hidden = true;
        page = { layer: layer, polite: region("polite"), assertive: region("assertive"), canvas: canvasNow(), observer: null };
        move();
        window.addEventListener("resize", layout);
        window.addEventListener("scroll", layout, true);
        document.addEventListener("fullscreenchange", move);
        document.addEventListener("webkitfullscreenchange", move);
        if (page.canvas && typeof ResizeObserver === "function") {
            page.observer = new ResizeObserver(layout);
            page.observer.observe(page.canvas);
        }
        return page;
    }

    function closePage() {
        if (!page) return;
        window.removeEventListener("resize", layout);
        window.removeEventListener("scroll", layout, true);
        document.removeEventListener("fullscreenchange", move);
        document.removeEventListener("webkitfullscreenchange", move);
        if (page.observer) page.observer.disconnect();
        [page.layer, page.polite, page.assertive].forEach(function (d) { if (d.parentNode) d.parentNode.removeChild(d); });
        page = null;
    }

    function move() {
        if (!page) return;
        var h = home();
        [page.layer, page.polite, page.assertive].forEach(function (d) { if (d.parentNode !== h) h.appendChild(d); });
        layout();
    }

    function layout() {
        if (!page || !page.canvas) return;
        var r = page.canvas.getBoundingClientRect(), s = page.layer.style;
        s.left = r.left + "px";
        s.top = r.top + "px";
        s.width = r.width + "px";
        s.height = r.height + "px";
        if (spaceW === 0 || spaceAspect) for (var i = 0; i < elements.length; i++) placeNode(elements[i]); // the canvas may have another size now
    }

    // ---------------------------------------------------------------------------------------------------------------------------------------
    // Screen reader
    // ---------------------------------------------------------------------------------------------------------------------------------------
    function announce(text, priority) {
        if (!goodText(text) || (priority !== 0 && priority !== 1)) return INVALID_ARGUMENT;
        var p = openPage();
        if (!p) return FAILED;
        var region = priority === 1 ? p.assertive : p.polite;
        if (priority === 1) p.polite.textContent = p.assertive.textContent = "";
        // a new line each time: the same text twice is read twice
        var line = document.createElement("div");
        line.textContent = text;
        // a region that was just made is not watched yet
        setTimeout(function () {
            region.appendChild(line);
            setTimeout(function () { if (line.parentNode) line.parentNode.removeChild(line); }, 15000);
        }, p.ready ? 0 : 150);
        p.ready = true;
        return OK;
    }

    // ---------------------------------------------------------------------------------------------------------------------------------------
    // Settings
    // ---------------------------------------------------------------------------------------------------------------------------------------
    var FIELDS = ["screen_reader", "reduce_motion", "high_contrast", "reduce_transparency", "invert_colors", "color_help", "bold_text", "captions", "mono_audio", "dark_mode"];
    var simulated = {}, simulatedScale = -1, onSettings = null, told = "", timer = 0;

    // On or Off, or Unknown when this browser doesn't know the question
    function media(query, off) {
        if (typeof window.matchMedia !== "function") return UNKNOWN;
        var yes = window.matchMedia("(" + query + ")");
        if (yes.matches) return ON;
        return window.matchMedia("(" + off + ")").matches ? OFF : UNKNOWN;
    }

    // How big the browser shows text that should be 16 pixels
    function textScale() {
        if (!document.body) return -1;
        var d = document.createElement("div");
        d.style.cssText = "position:absolute;visibility:hidden;font-size:medium;";
        document.body.appendChild(d);
        var size = parseFloat(window.getComputedStyle(d).fontSize);
        document.body.removeChild(d);
        return isFinite(size) && size > 0 ? size / 16 : -1;
    }

    function settings() {
        var forced = media("forced-colors: active", "forced-colors: none"), more = media("prefers-contrast: more", "not (prefers-contrast: more)");
        var s = {
            screen_reader: UNKNOWN, reader_name: "",
            reduce_motion: media("prefers-reduced-motion: reduce", "prefers-reduced-motion: no-preference"),
            high_contrast: forced === ON || more === ON ? ON : forced === OFF || more === OFF ? OFF : UNKNOWN,
            reduce_transparency: media("prefers-reduced-transparency: reduce", "prefers-reduced-transparency: no-preference"),
            invert_colors: media("inverted-colors: inverted", "inverted-colors: none"),
            color_help: UNKNOWN, bold_text: UNKNOWN, captions: UNKNOWN, mono_audio: UNKNOWN,
            dark_mode: media("prefers-color-scheme: dark", "prefers-color-scheme: light"),
            text_scale: textScale(), simulated: false
        };
        FIELDS.forEach(function (f) { if (simulated.hasOwnProperty(f)) { s[f] = simulated[f]; s.simulated = true; } });
        if (simulatedScale > 0) { s.text_scale = simulatedScale; s.simulated = true; }
        return s;
    }

    function settingsChanged() {
        if (!onSettings) return;
        var s = settings(), now = JSON.stringify(s);
        if (now === told) return;
        told = now;
        callStruct(onSettings, CODEC_SETTINGS, writeSettings, s);
    }
    function settingsUnlisten() {
        release(onSettings);
        onSettings = null;
        if (timer) clearInterval(timer);
        timer = 0;
    }

    // ---------------------------------------------------------------------------------------------------------------------------------------
    // Text to speech
    // ---------------------------------------------------------------------------------------------------------------------------------------
    var synth = window.speechSynthesis || null;
    var queue = [], current = null, nextUtterance = 1, watch = 0;
    var voice = "", rate = 1, pitch = 1, volume = 1;

    function voiceList() {
        try { return synth ? Array.from(synth.getVoices()) : []; } catch (e) { return []; }
    }

    function getVoices(handle) {
        var done = false;
        var answer = function () {
            if (done) return;
            done = true;
            if (synth && synth.removeEventListener) synth.removeEventListener("voiceschanged", changed);
            var all = voiceList().map(function (v) {
                return { id: v.voiceURI, name: v.name, language: (v.lang || "").replace("_", "-"), is_default: !!v.default, online: v.localService === false };
            });
            callStruct(handle, CODEC_VOICES, writeVoices, { success: all.length > 0, voices: all });
            release(handle);
        };
        var changed = function () { if (voiceList().length) answer(); };
        if (!synth || voiceList().length) { setTimeout(answer, 0); return; }
        // browsers load the list late and may never say that there is none
        if (synth.addEventListener) synth.addEventListener("voiceschanged", changed);
        setTimeout(answer, 3000);
    }

    function tell(s, event, position, length) {
        callNumbers(s.callback, [event, s.id, position, length]);
        if (event >= FINISHED) { release(s.callback); s.callback = null; }
    }

    function over(s, event) {
        if (current !== s) return; // it was stopped meanwhile
        current = null;
        tell(s, event, 0, 0);
        pump();
    }

    function pump() {
        if (current || !queue.length) {
            if (!current && watch) { clearInterval(watch); watch = 0; }
            return;
        }
        var s = current = queue.shift();
        if (!synth || typeof SpeechSynthesisUtterance !== "function") { setTimeout(function () { over(s, SPEECH_FAILED); }, 0); return; }
        var u = s.utterance = new SpeechSynthesisUtterance(s.text); // kept: browsers forget the events of one that nobody holds
        if (s.voice) {
            var v = voiceList().filter(function (each) { return each.voiceURI === s.voice; })[0];
            if (v) { u.voice = v; u.lang = v.lang; }
        }
        u.rate = s.rate;
        u.pitch = s.pitch;
        u.volume = s.volume;
        u.onstart = function () { if (current === s && !s.started) { s.started = true; tell(s, STARTED, 0, 0); } };
        u.onboundary = function (e) {
            if (current !== s || (e.name && e.name !== "word")) return;
            var from = Math.min(e.charIndex, s.text.length), length = e.charLength;
            if (!length) { var m = /^\S+/.exec(s.text.slice(from)); length = m ? m[0].length : 0; }
            if (length) tell(s, WORD, letters(s.text.slice(0, from)) + 1, letters(s.text.slice(from, from + length)));
        };
        u.onend = function () { over(s, FINISHED); };
        u.onerror = function (e) { over(s, e.error === "interrupted" || e.error === "canceled" ? STOPPED : SPEECH_FAILED); };
        s.since = Date.now();
        // not in the same moment as a cancel(): Chrome would swallow it
        setTimeout(function () {
            if (current !== s) return;
            try { synth.speak(u); } catch (e) { over(s, SPEECH_FAILED); }
        }, 0);
        if (!watch) watch = setInterval(look, 1000);
    }

    // Some browsers lose the last event, or never start and don't say so
    function look() {
        var s = current;
        if (!s || synth.speaking || synth.pending || synth.paused) { if (s) s.quiet = 0; return; }
        s.quiet = (s.quiet || 0) + 1;
        if (s.started && s.quiet >= 3) over(s, FINISHED);
        else if (!s.started && Date.now() - s.since > 10000) over(s, SPEECH_FAILED);
    }

    function stopTexts() {
        var all = current ? [current].concat(queue) : queue;
        queue = [];
        current = null;
        if (!all.length) return;
        if (synth) { try { if (synth.paused) synth.resume(); synth.cancel(); } catch (e) { } }
        all.forEach(function (s) { tell(s, STOPPED, 0, 0); });
    }

    function speak(text, interrupt, callback) {
        if (!goodText(text)) { release(callback); return INVALID_ARGUMENT; }
        if (interrupt) stopTexts();
        if (queue.length >= MAX_QUEUE) { release(callback); return FAILED; }
        var s = { id: nextUtterance++, text: text, voice: voice, rate: rate, pitch: pitch, volume: volume, callback: callback, started: false };
        queue.push(s);
        pump();
        return s.id;
    }

    // ---------------------------------------------------------------------------------------------------------------------------------------
    // Elements
    // ---------------------------------------------------------------------------------------------------------------------------------------
    var elements = [], byId = {}, nextElement = 1, focused = 0, spaceW = 0, spaceH = 0, spaceAspect = false, onAction = null;
    var ownFocus = false; // the focus moves because the game asked for it

    function canActivate(e) { return e.role === BUTTON || e.role === CHECK_BOX || e.role === RADIO_BUTTON || e.role === MENU_ITEM || e.role === TAB; }
    function numberText(v) { var s = v.toFixed(2).replace(/\.?0+$/, ""); return s === "-0" || s === "" ? "0" : s; }

    function readerAction(id, action) {
        var e = byId[id];
        if (!e) return false;
        if (action === FOCUS) {
            if (focused === id) return true;
            focused = id;
        } else if (!e.enabled || (action === ACTIVATE ? !canActivate(e) : e.role !== SLIDER)) return false;
        callNumbers(onAction, [action, id]);
        return true;
    }

    function makeNode(e) {
        var tag = e.role === HEADING ? "h2" : e.role === BUTTON || e.role === MENU_ITEM ? "button" : e.role === SLIDER ? "input" : "div";
        var n = document.createElement(tag);
        var role = { 3: "checkbox", 4: "radio", 6: "progressbar", 7: "img", 9: "tab" }[e.role];
        if (role) n.setAttribute("role", role);
        if (tag === "button") n.type = "button";
        if (tag === "input") { n.type = "range"; n.step = "any"; }
        n.tabIndex = -1; // the Tab key stays the game's
        n.id = "gm-accessibility-" + e.id;
        n.style.cssText = "position:absolute;margin:0;padding:0;border:0;overflow:hidden;white-space:nowrap;pointer-events:none;";
        n.addEventListener("focus", function () { if (!ownFocus) readerAction(e.id, FOCUS); });
        n.addEventListener("click", function (event) {
            event.preventDefault();
            readerAction(e.id, ACTIVATE);
        });
        // The game hears the keys itself. Without this the browser would press the button a second time
        n.addEventListener("keydown", function (event) { if (/^(Enter| |Arrow.*|Home|End|Page.*)$/.test(event.key)) event.preventDefault(); });
        n.addEventListener("keyup", function (event) { if (event.key === " ") event.preventDefault(); });
        if (tag === "input") {
            n.addEventListener("input", function () {
                var to = parseFloat(n.value);
                n.value = e.now;
                if (to !== e.now) readerAction(e.id, to > e.now ? INCREMENT : DECREMENT);
            });
        }
        return n;
    }

    function placeNode(e) {
        var cw = (page && page.canvas ? page.canvas.width : 0) || 1, ch = (page && page.canvas ? page.canvas.height : 0) || 1, w = spaceW || cw, h = spaceH || ch;
        var s = e.node.style, left = 0, top = 0;
        if (spaceAspect && spaceW) { // bars at the sides, in the space's units
            var k = Math.min(cw / w, ch / h);
            left = (cw / k - w) / 2;
            top = (ch / k - h) / 2;
            w = cw / k;
            h = ch / k;
        }
        if (!e.placed) { s.left = s.top = "0"; s.width = s.height = "1px"; return; }
        s.left = 100 * (left + e.x) / w + "%";
        s.top = 100 * (top + e.y) / h + "%";
        s.width = 100 * e.w / w + "%";
        s.height = 100 * e.h / h + "%";
    }

    function attribute(n, name, value) {
        if (value === null) n.removeAttribute(name);
        else if (n.getAttribute(name) !== String(value)) n.setAttribute(name, value);
    }

    function fillNode(e) {
        var n = e.node, range = e.role === SLIDER || e.role === PROGRESS_BAR;
        // a value of anything but a slider goes with the name: pages have no other place for it
        var name = range || !e.value ? e.label : e.label ? e.label + ", " + e.value : e.value;
        if (e.role === TEXT || e.role === HEADING || e.role === BUTTON || e.role === MENU_ITEM) { if (n.textContent !== name) n.textContent = name; }
        else attribute(n, "aria-label", name);
        attribute(n, "aria-description", e.hint || null);
        attribute(n, "aria-disabled", e.enabled ? null : "true"); // not "disabled": that could not have the focus
        if (e.role === CHECK_BOX || e.role === RADIO_BUTTON) attribute(n, "aria-checked", e.checked ? "true" : "false");
        if (e.role === TAB) attribute(n, "aria-selected", e.selected ? "true" : "false");
        if (e.role === MENU_ITEM) attribute(n, "aria-current", e.selected ? "true" : null);
        if (range) {
            attribute(n, "aria-valuetext", e.value || (e.ranged ? numberText(e.now) : null));
            if (e.role === SLIDER) { n.min = e.minimum; n.max = e.ranged ? e.maximum : 1; n.value = e.now; }
            else {
                attribute(n, "aria-valuemin", e.ranged ? e.minimum : null);
                attribute(n, "aria-valuemax", e.ranged ? e.maximum : null);
                attribute(n, "aria-valuenow", e.ranged ? e.now : null);
            }
        }
    }

    // Focus must not stay on something that is gone: the keys would be lost for the game
    function leave(n) {
        if (!n || document.activeElement !== n) return;
        n.blur();
        if (page && page.canvas && page.canvas.focus) page.canvas.focus({ preventScroll: true });
    }

    function removeElement(e) {
        leave(e.node);
        if (e.node && e.node.parentNode) e.node.parentNode.removeChild(e.node);
        delete byId[e.id];
        if (focused === e.id) focused = 0;
    }
    function clearElements() {
        var all = elements;
        elements = [];
        all.forEach(removeElement);
        if (page) page.layer.hidden = true;
    }

    function setText(id, which, text) {
        if (typeof text !== "string" || text.length > MAX_TEXT || byteLength(text) > MAX_TEXT) return INVALID_ARGUMENT;
        var e = byId[id];
        if (!e) return NOT_FOUND;
        if (e[which] === text) return OK;
        e[which] = text;
        fillNode(e);
        return OK;
    }
    function setFlag(id, which, on, roles) {
        var e = byId[id];
        if (!e) return NOT_FOUND;
        if (roles && roles.indexOf(e.role) < 0) return INVALID_ARGUMENT;
        if (e[which] === !!on) return OK;
        e[which] = !!on;
        fillNode(e);
        return OK;
    }

    // ---------------------------------------------------------------------------------------------------------------------------------------
    // What the generated GML calls (the externalName of every function in GMAccessibility.yy)
    // ---------------------------------------------------------------------------------------------------------------------------------------
    var X = {};
    X.accessibility_get_version = function () { return "GMAccessibility 1.0.0 (HTML5)"; };
    X.accessibility_shutdown = function () {
        release(onAction);
        onAction = null;
        settingsUnlisten();
        if (current) { release(current.callback); current.callback = null; }
        queue.forEach(function (s) { release(s.callback); s.callback = null; });
        stopTexts();
        clearElements();
        closePage();
        spaceW = spaceH = 0;
        voice = "";
        rate = pitch = volume = 1;
        simulated = {};
        simulatedScale = -1;
        return 0;
    };

    X.accessibility_screen_reader_active = function () { return 0; };
    X.accessibility_screen_reader_name = function () { return ""; };
    X.accessibility_announce = announce;
    X.accessibility_announce_stop = function () { return UNSUPPORTED; };
    X.accessibility_say = function (text, interrupt) {
        var id = speak(text, !!interrupt, null);
        return id > 0 ? OK : id;
    };

    X.accessibility_get_settings = function (ab) {
        var w = new Writer();
        writeSettings(w, settings());
        w.into(ab);
        return 0;
    };
    X.accessibility_settings_listen = function (ab) {
        var h = readHandle(ab, 0);
        if (!h) return INVALID_ARGUMENT;
        settingsUnlisten();
        onSettings = h;
        told = "";
        settingsChanged();
        timer = setInterval(settingsChanged, 1000);
        return OK;
    };
    X.accessibility_settings_unlisten = function () { settingsUnlisten(); return 0; };
    X.accessibility_simulate_setting = function (name, value) {
        if (name === "text_scale") {
            if (!(value >= 0.5 && value <= 5)) return INVALID_ARGUMENT;
            simulatedScale = value;
        } else {
            if (FIELDS.indexOf(name) < 0 || (value !== 0 && value !== 1)) return INVALID_ARGUMENT;
            simulated[name] = value;
        }
        settingsChanged();
        return OK;
    };
    X.accessibility_simulate_clear = function () {
        simulated = {};
        simulatedScale = -1;
        settingsChanged();
        return 0;
    };

    X.accessibility_tts_get_voices = function (ab) {
        var h = readHandle(ab, 0);
        if (!h) return INVALID_ARGUMENT;
        getVoices(h);
        return OK;
    };
    X.accessibility_tts_speak = function (ab, size) {
        // text (length, bytes, 0), interrupt, is there a callback, callback
        if (!(ab instanceof ArrayBuffer) || size < 7) return INVALID_ARGUMENT;
        var d = new DataView(ab), n = d.getUint32(0, true);
        if (n + 7 > size) return INVALID_ARGUMENT;
        var text = textFrom(new Uint8Array(ab, 4, n)), at = 4 + n + 1;
        return speak(text, d.getUint8(at) !== 0, d.getUint8(at + 1) !== 0 ? readHandle(ab, at + 2) : null);
    };
    X.accessibility_tts_stop = function () { stopTexts(); return OK; };
    X.accessibility_tts_pause = function () { if (!synth) return UNSUPPORTED; synth.pause(); return OK; };
    X.accessibility_tts_resume = function () { if (!synth) return UNSUPPORTED; synth.resume(); return OK; };
    X.accessibility_tts_is_speaking = function () { return current || queue.length ? 1 : 0; };
    X.accessibility_tts_set_voice = function (id) {
        if (typeof id !== "string" || byteLength(id) > 1024) return INVALID_ARGUMENT;
        voice = id;
        return OK;
    };
    X.accessibility_tts_set_rate = function (v) { if (!(v >= 0.25 && v <= 4)) return INVALID_ARGUMENT; rate = v; return OK; };
    X.accessibility_tts_set_pitch = function (v) { if (!(v >= 0.5 && v <= 2)) return INVALID_ARGUMENT; pitch = v; return OK; };
    X.accessibility_tts_set_volume = function (v) { if (!(v >= 0 && v <= 1)) return INVALID_ARGUMENT; volume = v; return OK; };

    X.accessibility_element_add = function (role, label) {
        if (!(role >= 0 && role <= TAB) || (role | 0) !== role || typeof label !== "string" || label.length > MAX_TEXT || byteLength(label) > MAX_TEXT) return INVALID_ARGUMENT;
        if (elements.length >= MAX_ELEMENTS) return FAILED;
        var p = openPage();
        if (!p) return FAILED;
        var e = { id: nextElement++, role: role, label: label, hint: "", value: "", x: 0, y: 0, w: 0, h: 0, placed: false, now: 0, minimum: 0, maximum: 0,
                  ranged: false, enabled: true, checked: false, selected: false };
        e.node = makeNode(e);
        fillNode(e);
        placeNode(e);
        elements.push(e);
        byId[e.id] = e;
        p.layer.hidden = false;
        p.layer.appendChild(e.node);
        return e.id;
    };
    X.accessibility_element_remove = function (id) {
        var e = byId[id];
        if (!e) return NOT_FOUND;
        elements.splice(elements.indexOf(e), 1);
        removeElement(e);
        if (!elements.length) page.layer.hidden = true;
        return OK;
    };
    X.accessibility_element_clear = function () { clearElements(); return 0; };
    X.accessibility_element_exists = function (id) { return byId[id] ? 1 : 0; };
    X.accessibility_element_count = function () { return elements.length; };
    X.accessibility_element_set_space = function (w, h, aspect) {
        if (!finite(w, h) || w < 0 || h < 0 || (w === 0) !== (h === 0)) return INVALID_ARGUMENT;
        aspect = !!aspect;
        if (w === spaceW && h === spaceH && aspect === spaceAspect) return OK;
        spaceW = w;
        spaceH = h;
        spaceAspect = aspect;
        elements.forEach(placeNode);
        return OK;
    };
    X.accessibility_element_set_rect = function (id, x, y, w, h) {
        if (!finite(x, y, w, h) || w < 0 || h < 0) return INVALID_ARGUMENT;
        var e = byId[id];
        if (!e) return NOT_FOUND;
        if (e.placed && e.x === x && e.y === y && e.w === w && e.h === h) return OK;
        e.x = x; e.y = y; e.w = w; e.h = h;
        e.placed = true;
        placeNode(e);
        return OK;
    };
    X.accessibility_element_set_label = function (id, t) { return setText(id, "label", t); };
    X.accessibility_element_set_hint = function (id, t) { return setText(id, "hint", t); };
    X.accessibility_element_set_value = function (id, t) { return setText(id, "value", t); };
    X.accessibility_element_set_range = function (id, now, minimum, maximum) {
        if (!finite(now, minimum, maximum) || minimum >= maximum || now < minimum || now > maximum) return INVALID_ARGUMENT;
        var e = byId[id];
        if (!e) return NOT_FOUND;
        if (e.role !== SLIDER && e.role !== PROGRESS_BAR) return INVALID_ARGUMENT;
        e.ranged = true;
        e.now = now; e.minimum = minimum; e.maximum = maximum;
        fillNode(e);
        return OK;
    };
    X.accessibility_element_set_enabled = function (id, on) { return setFlag(id, "enabled", on); };
    X.accessibility_element_set_checked = function (id, on) { return setFlag(id, "checked", on, [CHECK_BOX, RADIO_BUTTON]); };
    X.accessibility_element_set_selected = function (id, on) { return setFlag(id, "selected", on, [MENU_ITEM, TAB]); };
    X.accessibility_element_focus = function (id) {
        if (id !== 0 && !byId[id]) return NOT_FOUND;
        if (focused === id) return OK;
        var before = byId[focused];
        focused = id;
        if (id === 0) { if (before) leave(before.node); return OK; }
        ownFocus = true;
        byId[id].node.focus({ preventScroll: true });
        ownFocus = false;
        return OK;
    };
    X.accessibility_element_get_focus = function () { return focused; };
    X.accessibility_element_listen = function (ab) {
        var h = readHandle(ab, 0);
        if (!h) return INVALID_ARGUMENT;
        release(onAction);
        onAction = h;
        return OK;
    };
    X.accessibility_element_unlisten = function () { release(onAction); onAction = null; return 0; };
    X.accessibility_element_simulate = function (id, action) {
        if (!(action >= 0 && action <= DECREMENT) || (action | 0) !== action) return INVALID_ARGUMENT;
        if (!byId[id]) return NOT_FOUND;
        return readerAction(id, action) ? OK : FAILED;
    };

    // ExtensionCore calls this every frame: all waiting packets as one array, or the room they need as a negative number
    X.GMAccessibility_invocation_handler = function (ab) {
        if (!packets.length) return 0;
        var w = new Writer().u8(GM_ARRAY).u16(packets.length);
        packets.forEach(function (p) { w.raw(p); });
        if (!w.into(ab)) return -w.bytes.length;
        packets = [];
        return w.bytes.length;
    };

    Object.keys(X).forEach(function (k) { window["__EXT_NATIVE__" + k] = X[k]; });
    if (synth) voiceList(); // makes the browser load its voices now
})();
