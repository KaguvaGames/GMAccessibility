package ${YYAndroidPackageName};

import ${YYAndroidPackageName}.GMExtWire.GMFunction;
import ${YYAndroidPackageName}.records.*;

import android.accessibilityservice.AccessibilityServiceInfo;
import android.app.Activity;
import android.app.UiModeManager;
import android.content.ContentResolver;
import android.content.Context;
import android.content.res.Configuration;
import android.graphics.Rect;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
import android.os.SystemClock;
import android.provider.Settings;
import android.speech.tts.TextToSpeech;
import android.speech.tts.UtteranceProgressListener;
import android.speech.tts.Voice;
import android.util.Log;
import android.view.MotionEvent;
import android.view.SurfaceView;
import android.view.View;
import android.view.ViewGroup;
import android.view.ViewParent;
import android.view.accessibility.AccessibilityEvent;
import android.view.accessibility.AccessibilityManager;
import android.view.accessibility.AccessibilityNodeInfo;
import android.view.accessibility.AccessibilityNodeProvider;
import android.view.accessibility.CaptioningManager;

import java.util.ArrayDeque;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;
import java.util.Optional;
import java.util.Set;

/**
 * GMAccessibility for Android: TalkBack and other screen readers through AccessibilityManager and an
 * AccessibilityNodeProvider on the game's view, speech with TextToSpeech. The rules (arguments, queue, events) are those of
 * source/src/core/ac_core.cpp.
 *
 * The game calls from its own thread. Views, TextToSpeech and announcements are used on the main thread; the lock is never held while Android
 * or a callback is called.
 */
public class GMAccessibility extends GMAccessibilityInternal {
    private static final String TAG = "GMAccessibility";
    private static final int OK = 0, UNSUPPORTED = -1, INVALID_ARGUMENT = -2, NO_SCREEN_READER = -3, NOT_FOUND = -4, FAILED = -6;
    private static final int UNKNOWN = -1, OFF = 0, ON = 1;
    private static final int TEXT = 0, HEADING = 1, BUTTON = 2, CHECK_BOX = 3, RADIO_BUTTON = 4, SLIDER = 5, PROGRESS_BAR = 6, IMAGE = 7, MENU_ITEM = 8, TAB = 9;
    private static final int FOCUS = 0, ACTIVATE = 1, INCREMENT = 2, DECREMENT = 3;
    private static final int STARTED = 0, WORD = 1, FINISHED = 2, STOPPED = 3, SPEECH_FAILED = 4;
    private static final int MAX_TEXT = 32768, MAX_QUEUE = 256, MAX_ELEMENTS = 4096;

    private final Object lock = new Object();
    private final Handler ui = new Handler(Looper.getMainLooper());

    private static Activity activity() { return RunnerActivity.CurrentActivity; }

    private static int bytes(String t) {
        int n = 0;
        for (int i = 0; i < t.length(); i++) {
            char c = t.charAt(i);
            n += c < 0x80 ? 1 : c < 0x800 ? 2 : Character.isSurrogate(c) ? 2 : 3; // a pair of surrogates is 4 bytes
        }
        return n;
    }
    private static boolean goodText(String t) { return t != null && !t.isEmpty() && bytes(t) <= MAX_TEXT; }
    private static boolean finite(double... all) {
        for (double v : all) if (Double.isNaN(v) || Double.isInfinite(v)) return false;
        return true;
    }

    // ---------------------------------------------------------------------------------------------------------------
    // General
    // ---------------------------------------------------------------------------------------------------------------

    @Override public String accessibility_get_version() { return "GMAccessibility 1.0.0 (Android)"; }

    @Override public void accessibility_shutdown() {
        synchronized (lock) {
            onAction = null;
            onSettings = null;
            queue.clear();
            current = null;
            elements.clear();
            focused = 0;
            spaceW = spaceH = 0;
            voice = "";
            rate = pitch = volume = 1;
            simulated.clear();
            simulatedScale = -1;
        }
        ui.post(() -> {
            ui.removeCallbacks(watcher);
            closeSpeech();
            detachView();
        });
    }

    // ---------------------------------------------------------------------------------------------------------------
    // Screen reader
    // ---------------------------------------------------------------------------------------------------------------

    private long readerTime = 0;
    private int readerState = UNKNOWN;
    private String readerName = "";

    private static AccessibilityManager manager() {
        Activity a = activity();
        return a == null ? null : (AccessibilityManager) a.getSystemService(Context.ACCESSIBILITY_SERVICE);
    }

    // Looks at most twice a second: it asks another process
    private int reader(StringBuilder name) {
        synchronized (lock) {
            if (readerTime != 0 && SystemClock.elapsedRealtime() - readerTime < 500) {
                name.append(readerName);
                return readerState;
            }
        }
        int state = UNKNOWN;
        String found = "";
        try {
            AccessibilityManager m = manager();
            if (m != null) {
                state = m.isEnabled() && m.isTouchExplorationEnabled() ? ON : OFF;
                if (m.isEnabled()) {
                    for (AccessibilityServiceInfo s : m.getEnabledAccessibilityServiceList(AccessibilityServiceInfo.FEEDBACK_SPOKEN)) {
                        state = ON;
                        CharSequence label = s.getResolveInfo() == null ? null : s.getResolveInfo().loadLabel(activity().getPackageManager());
                        if (label != null && found.isEmpty()) found = label.toString();
                    }
                }
            }
        } catch (Exception e) {
            Log.w(TAG, "reader: " + e);
        }
        synchronized (lock) {
            readerTime = SystemClock.elapsedRealtime();
            readerState = state;
            readerName = found;
        }
        name.append(found);
        return state;
    }

    @Override public boolean accessibility_screen_reader_active() { return reader(new StringBuilder()) == ON; }
    @Override public String accessibility_screen_reader_name() {
        StringBuilder n = new StringBuilder();
        reader(n);
        return n.toString();
    }

    @Override public int accessibility_announce(String text, int priority) {
        if (!goodText(text) || priority < 0 || priority > 1) return INVALID_ARGUMENT;
        if (!accessibility_screen_reader_active()) return NO_SCREEN_READER;
        ui.post(() -> {
            View v = gameView();
            if (v == null) return;
            if (priority == 1) interruptReader();
            v.announceForAccessibility(text); // "deprecated" since Android 16, and the only way that says a text once
        });
        return OK;
    }

    private void interruptReader() {
        try {
            AccessibilityManager m = manager();
            if (m != null && m.isEnabled()) m.interrupt();
        } catch (IllegalStateException e) {
            Log.w(TAG, "interrupt: " + e); // switched off at this very moment
        }
    }

    @Override public int accessibility_announce_stop() {
        if (!accessibility_screen_reader_active()) return NO_SCREEN_READER;
        ui.post(this::interruptReader);
        return OK;
    }

    @Override public int accessibility_say(String text, boolean interrupt) {
        if (!goodText(text)) return INVALID_ARGUMENT;
        if (accessibility_screen_reader_active()) return accessibility_announce(text, interrupt ? 1 : 0);
        int id = accessibility_tts_speak(text, interrupt, Optional.empty());
        return id > 0 ? OK : id;
    }

    // ---------------------------------------------------------------------------------------------------------------
    // Settings
    // ---------------------------------------------------------------------------------------------------------------

    private static final List<String> FIELDS = List.of("screen_reader", "reduce_motion", "high_contrast", "reduce_transparency", "invert_colors", "color_help",
            "bold_text", "captions", "mono_audio", "dark_mode");
    private final java.util.HashMap<String, Integer> simulated = new java.util.HashMap<>();
    private double simulatedScale = -1;
    private GMFunction onSettings;
    private AccessibilitySettings told;

    private static int flag(boolean on) { return on ? ON : OFF; }

    // Some of the names are not public: newer Android versions may refuse to tell
    private static int secure(ContentResolver r, String name) {
        try {
            return flag(Settings.Secure.getInt(r, name, 0) != 0);
        } catch (Exception e) {
            return UNKNOWN;
        }
    }

    private static int highContrast(Activity a) {
        int state = UNKNOWN;
        if (Build.VERSION.SDK_INT >= 34) {
            try {
                state = flag(((UiModeManager) a.getSystemService(Context.UI_MODE_SERVICE)).getContrast() > 0);
            } catch (Exception e) {
                Log.w(TAG, "contrast: " + e);
            }
        }
        int text = secure(a.getContentResolver(), "high_text_contrast_enabled");
        return state == ON || text == ON ? ON : state == UNKNOWN ? text : state;
    }

    private AccessibilitySettings read() {
        int motion = UNKNOWN, contrast = UNKNOWN, invert = UNKNOWN, color = UNKNOWN, bold = UNKNOWN, captions = UNKNOWN, mono = UNKNOWN, dark = UNKNOWN;
        double scale = -1;
        StringBuilder name = new StringBuilder();
        int reader = reader(name);
        Activity a = activity();
        if (a != null) {
            ContentResolver r = a.getContentResolver();
            try {
                motion = flag(Settings.Global.getFloat(r, Settings.Global.ANIMATOR_DURATION_SCALE, 1) == 0); // what "Remove animations" sets
            } catch (Exception e) {
                Log.w(TAG, "animations: " + e);
            }
            contrast = highContrast(a);
            invert = secure(r, "accessibility_display_inversion_enabled");
            color = secure(r, "accessibility_display_daltonizer_enabled");
            try {
                mono = flag(Settings.System.getInt(r, "master_mono", 0) != 0);
            } catch (Exception e) {
                mono = UNKNOWN;
            }
            CaptioningManager c = (CaptioningManager) a.getSystemService(Context.CAPTIONING_SERVICE);
            if (c != null) captions = flag(c.isEnabled());
            Configuration now = a.getResources().getConfiguration();
            scale = now.fontScale;
            dark = flag((now.uiMode & Configuration.UI_MODE_NIGHT_MASK) == Configuration.UI_MODE_NIGHT_YES);
            if (Build.VERSION.SDK_INT >= 31 && now.fontWeightAdjustment != Configuration.FONT_WEIGHT_ADJUSTMENT_UNDEFINED) bold = flag(now.fontWeightAdjustment > 0);
        }
        synchronized (lock) {
            boolean any = !simulated.isEmpty() || simulatedScale > 0;
            return new AccessibilitySettings(simulated.getOrDefault("screen_reader", reader), name.toString(), simulated.getOrDefault("reduce_motion", motion),
                    simulated.getOrDefault("high_contrast", contrast), simulated.getOrDefault("reduce_transparency", UNKNOWN),
                    simulated.getOrDefault("invert_colors", invert), simulated.getOrDefault("color_help", color), simulated.getOrDefault("bold_text", bold),
                    simulated.getOrDefault("captions", captions), simulated.getOrDefault("mono_audio", mono), simulated.getOrDefault("dark_mode", dark),
                    simulatedScale > 0 ? simulatedScale : scale, any);
        }
    }

    private final Runnable watcher = new Runnable() {
        @Override public void run() {
            synchronized (lock) {
                if (onSettings == null) return;
            }
            settingsChanged();
            ui.removeCallbacks(this);
            ui.postDelayed(this, 1000);
        }
    };

    private void settingsChanged() {
        synchronized (lock) {
            if (onSettings == null) return;
        }
        AccessibilitySettings s = read();
        GMFunction f;
        synchronized (lock) {
            if (onSettings == null || s.equals(told)) return;
            told = s;
            f = onSettings;
        }
        f.call(s);
    }

    @Override public AccessibilitySettings accessibility_get_settings() { return read(); }

    @Override public int accessibility_settings_listen(GMFunction callback) {
        AccessibilitySettings s = read();
        synchronized (lock) {
            onSettings = callback;
            told = s;
        }
        callback.call(s);
        ui.removeCallbacks(watcher);
        ui.postDelayed(watcher, 1000);
        return OK;
    }
    @Override public void accessibility_settings_unlisten() {
        synchronized (lock) {
            onSettings = null;
        }
    }

    @Override public int accessibility_simulate_setting(String name, double value) {
        synchronized (lock) {
            if ("text_scale".equals(name)) {
                if (!(value >= 0.5 && value <= 5)) return INVALID_ARGUMENT;
                simulatedScale = value;
            } else {
                if (!FIELDS.contains(name) || (value != 0 && value != 1)) return INVALID_ARGUMENT;
                simulated.put(name, (int) value);
            }
        }
        settingsChanged();
        return OK;
    }
    @Override public void accessibility_simulate_clear() {
        synchronized (lock) {
            simulated.clear();
            simulatedScale = -1;
        }
        settingsChanged();
    }

    // ---------------------------------------------------------------------------------------------------------------
    // Text to speech
    // ---------------------------------------------------------------------------------------------------------------

    private static final class Spoken {
        int id;
        String text, voice;
        double rate, pitch, volume;
        GMFunction callback;
        boolean given, started; // main thread: to TextToSpeech
    }

    private final ArrayDeque<Spoken> queue = new ArrayDeque<>();
    private Spoken current;
    private int nextUtterance = 1;
    private String voice = "";
    private double rate = 1, pitch = 1, volume = 1;

    // main thread only
    private TextToSpeech tts;
    private boolean ttsReady;
    private String usedVoice = "";
    private final ArrayList<GMFunction> wantVoices = new ArrayList<>();

    private static void tell(Spoken s, int event, int position, int length) {
        if (s.callback != null) s.callback.call(event, s.id, position, length);
    }

    private void openSpeech() {
        Activity a = activity();
        if (tts != null) return;
        if (a == null) {
            speechBroken();
            return;
        }
        ttsReady = false;
        final TextToSpeech[] mine = new TextToSpeech[1];
        mine[0] = new TextToSpeech(a.getApplicationContext(), status -> ui.post(() -> {
            if (tts != mine[0] || ttsReady) return;
            if (status != TextToSpeech.SUCCESS) {
                closeSpeech();
                speechBroken();
                return;
            }
            ttsReady = true;
            tts.setOnUtteranceProgressListener(progress);
            giveVoices();
            pump();
        }));
        tts = mine[0];
        ui.postDelayed(() -> {
            if (tts != mine[0] || ttsReady) return; // the service never answered
            closeSpeech();
            speechBroken();
        }, 15000);
    }

    private void closeSpeech() {
        if (tts != null) {
            tts.stop();
            tts.shutdown();
        }
        tts = null;
        ttsReady = false;
        usedVoice = "";
    }

    private void speechBroken() {
        ArrayList<Spoken> all = new ArrayList<>();
        synchronized (lock) {
            if (current != null) all.add(current);
            all.addAll(queue);
            queue.clear();
            current = null;
        }
        for (Spoken s : all) tell(s, SPEECH_FAILED, 0, 0);
        for (GMFunction f : wantVoices) f.call(new AccessibilityVoices(false, new ArrayList<>()));
        wantVoices.clear();
    }

    private void giveVoices() {
        if (wantVoices.isEmpty()) return;
        ArrayList<AccessibilityVoice> all = new ArrayList<>();
        try {
            Voice standard = tts.getDefaultVoice();
            Set<Voice> voices = tts.getVoices();
            if (voices != null) {
                for (Voice v : voices) {
                    if (v.getFeatures() != null && v.getFeatures().contains(TextToSpeech.Engine.KEY_FEATURE_NOT_INSTALLED)) continue;
                    Locale l = v.getLocale();
                    all.add(new AccessibilityVoice(v.getName(), v.getName(), l == null ? "" : l.toLanguageTag(), standard != null && v.getName().equals(standard.getName()),
                            v.isNetworkConnectionRequired()));
                }
            }
        } catch (Exception e) {
            Log.w(TAG, "voices: " + e); // some speech programs break here
        }
        all.sort((x, y) -> x.language().equals(y.language()) ? x.name().compareTo(y.name()) : x.language().compareTo(y.language()));
        for (GMFunction f : wantVoices) f.call(new AccessibilityVoices(!all.isEmpty(), all));
        wantVoices.clear();
    }

    private void useVoice(String name) {
        if (name.equals(usedVoice)) return;
        try {
            Voice wanted = null;
            if (!name.isEmpty()) {
                Set<Voice> voices = tts.getVoices();
                if (voices != null) for (Voice v : voices) if (v.getName().equals(name)) wanted = v;
            }
            if (wanted == null) wanted = tts.getDefaultVoice();
            if (wanted != null) tts.setVoice(wanted);
        } catch (Exception e) {
            Log.w(TAG, "voice: " + e);
        }
        usedVoice = name;
    }

    // Starts the next text when nothing is spoken. Main thread
    private void pump() {
        Spoken s;
        synchronized (lock) {
            if (current == null) current = queue.poll();
            s = current;
        }
        if (s == null || s.given) return;
        if (!ttsReady) {
            openSpeech();
            return;
        }
        s.given = true;
        useVoice(s.voice);
        tts.setSpeechRate((float) s.rate);
        tts.setPitch((float) s.pitch);
        // Android takes about 4000 letters at once: longer texts go in pieces, cut at a space
        int most = Math.max(100, TextToSpeech.getMaxSpeechInputLength() - 10), at = 0;
        boolean ok = true;
        while (ok && at < s.text.length()) {
            int end = Math.min(s.text.length(), at + most);
            if (end < s.text.length()) {
                int space = s.text.lastIndexOf(' ', end);
                if (space > at) end = space + 1;
                else if (Character.isLowSurrogate(s.text.charAt(end))) end--;
            }
            Bundle how = new Bundle();
            how.putFloat(TextToSpeech.Engine.KEY_PARAM_VOLUME, (float) s.volume);
            String id = s.id + "/" + at + "/" + (end == s.text.length() ? 1 : 0);
            ok = tts.speak(s.text.substring(at, end), at == 0 ? TextToSpeech.QUEUE_FLUSH : TextToSpeech.QUEUE_ADD, how, id) == TextToSpeech.SUCCESS;
            at = end;
        }
        if (!ok) {
            closeSpeech(); // the service may have ended: the next text starts it again
            event(s.id, SPEECH_FAILED, 0, 0);
            return;
        }
        ui.postDelayed(() -> {
            boolean stuck;
            synchronized (lock) {
                stuck = current == s && !s.started;
            }
            if (!stuck) return;
            closeSpeech();
            event(s.id, SPEECH_FAILED, 0, 0);
        }, 20000);
    }

    // from and to: letters of the whole text, in UTF-16
    private void event(int id, int what, int from, int to) {
        Spoken s;
        int position = 0, length = 0;
        synchronized (lock) {
            s = current;
            if (s == null || s.id != id) return; // it was stopped meanwhile
            if (what == STARTED) {
                if (s.started) return; // the next piece of a long text
                s.started = true;
            }
            if (what == WORD) {
                from = Math.max(0, Math.min(from, s.text.length()));
                to = Math.max(from, Math.min(to, s.text.length()));
                position = s.text.codePointCount(0, from) + 1;
                length = s.text.codePointCount(from, to);
                if (length == 0) return;
            }
            if (what >= FINISHED) current = null;
        }
        tell(s, what, position, length);
        if (what >= FINISHED) ui.post(this::pump);
    }

    private static boolean wordStarts(String t, int at) {
        return at < t.length() && !Character.isWhitespace(t.charAt(at)) && !Character.isLowSurrogate(t.charAt(at)) && (at == 0 || Character.isWhitespace(t.charAt(at - 1)));
    }

    // base: where the spoken piece begins in the whole text. Google's engine counts an emoji as one letter, others as two like Java
    private void word(int id, int base, int start, int end) {
        synchronized (lock) {
            Spoken s = current;
            if (s == null || s.id != id) return;
            int all = s.text.length();
            if (start >= 0 && end >= start && base + end <= all && !wordStarts(s.text, base + start) && s.text.codePointCount(base, all) >= end) {
                int from = s.text.offsetByCodePoints(base, start);
                if (wordStarts(s.text, from)) {
                    end = s.text.offsetByCodePoints(base, end) - base;
                    start = from - base;
                }
            }
        }
        event(id, WORD, base + start, base + end);
    }

    private final UtteranceProgressListener progress = new UtteranceProgressListener() {
        private int part(String id, int n) {
            try {
                return Integer.parseInt(id.split("/")[n]);
            } catch (Exception e) {
                return 0;
            }
        }
        @Override public void onStart(String id) { event(part(id, 0), STARTED, 0, 0); }
        @Override public void onDone(String id) { if (part(id, 2) == 1) event(part(id, 0), FINISHED, 0, 0); }
        @Override public void onError(String id) { event(part(id, 0), SPEECH_FAILED, 0, 0); }
        @Override public void onError(String id, int code) { event(part(id, 0), SPEECH_FAILED, 0, 0); }
        @Override public void onStop(String id, boolean interrupted) { event(part(id, 0), STOPPED, 0, 0); } // by somebody else: ours forgets it first
        @Override public void onRangeStart(String id, int start, int end, int frame) { word(part(id, 0), part(id, 1), start, end); }
    };

    private void stopTexts() {
        ArrayList<Spoken> all = new ArrayList<>();
        synchronized (lock) {
            if (current != null) all.add(current);
            all.addAll(queue);
            queue.clear();
            current = null;
        }
        if (all.isEmpty()) return;
        ui.post(() -> { if (ttsReady) tts.stop(); });
        for (Spoken s : all) tell(s, STOPPED, 0, 0);
    }

    @Override public int accessibility_tts_get_voices(GMFunction callback) {
        ui.post(() -> {
            wantVoices.add(callback);
            if (ttsReady) giveVoices(); else openSpeech();
        });
        return OK;
    }

    @Override public int accessibility_tts_speak(String text, boolean interrupt, Optional<GMFunction> callback) {
        if (!goodText(text)) return INVALID_ARGUMENT;
        if (interrupt) stopTexts();
        Spoken s = new Spoken();
        synchronized (lock) {
            if (queue.size() >= MAX_QUEUE) return FAILED;
            s.id = nextUtterance++;
            s.text = text;
            s.voice = voice;
            s.rate = rate;
            s.pitch = pitch;
            s.volume = volume;
            s.callback = callback.orElse(null);
            queue.add(s);
        }
        ui.post(this::pump);
        return s.id;
    }
    @Override public int accessibility_tts_stop() { stopTexts(); return OK; }
    @Override public int accessibility_tts_pause() { return UNSUPPORTED; }
    @Override public int accessibility_tts_resume() { return UNSUPPORTED; }
    @Override public boolean accessibility_tts_is_speaking() { synchronized (lock) { return current != null || !queue.isEmpty(); } }

    @Override public int accessibility_tts_set_voice(String id) {
        if (id == null || bytes(id) > 1024) return INVALID_ARGUMENT;
        synchronized (lock) { voice = id; }
        return OK;
    }
    @Override public int accessibility_tts_set_rate(double v) {
        if (!(v >= 0.25 && v <= 4)) return INVALID_ARGUMENT;
        synchronized (lock) { rate = v; }
        return OK;
    }
    @Override public int accessibility_tts_set_pitch(double v) {
        if (!(v >= 0.5 && v <= 2)) return INVALID_ARGUMENT;
        synchronized (lock) { pitch = v; }
        return OK;
    }
    @Override public int accessibility_tts_set_volume(double v) {
        if (!(v >= 0 && v <= 1)) return INVALID_ARGUMENT;
        synchronized (lock) { volume = v; }
        return OK;
    }

    // ---------------------------------------------------------------------------------------------------------------
    // Elements
    // ---------------------------------------------------------------------------------------------------------------

    private static final class Element {
        int id, role;
        String label, hint = "", value = "";
        double x, y, w, h;
        boolean placed;
        double now, minimum, maximum;
        boolean ranged, enabled = true, checked, selected;

        boolean canActivate() { return role == BUTTON || role == CHECK_BOX || role == RADIO_BUTTON || role == MENU_ITEM || role == TAB; }
        String valueText() {
            if (!value.isEmpty() || !ranged) return value;
            String s = String.format(Locale.ROOT, "%.2f", now);
            while (s.endsWith("0")) s = s.substring(0, s.length() - 1);
            if (s.endsWith(".")) s = s.substring(0, s.length() - 1);
            return s.isEmpty() || s.equals("-") || s.equals("-0") ? "0" : s;
        }
        Element copy() {
            Element e = new Element();
            e.id = id; e.role = role; e.label = label; e.hint = hint; e.value = value;
            e.x = x; e.y = y; e.w = w; e.h = h; e.placed = placed;
            e.now = now; e.minimum = minimum; e.maximum = maximum; e.ranged = ranged;
            e.enabled = enabled; e.checked = checked; e.selected = selected;
            return e;
        }
    }

    private final ArrayList<Element> elements = new ArrayList<>();
    private int nextElement = 1, focused = 0;
    private double spaceW = 0, spaceH = 0;
    private boolean spaceAspect;
    private GMFunction onAction;

    private Element find(int id) {
        for (Element e : elements) if (e.id == id) return e;
        return null;
    }
    private Element copyOf(int id) {
        synchronized (lock) {
            Element e = find(id);
            return e == null ? null : e.copy();
        }
    }

    private boolean readerAction(int id, int action) {
        GMFunction f;
        synchronized (lock) {
            Element e = find(id);
            if (e == null) return false;
            if (action == FOCUS) {
                if (focused == id) return true; // the echo of the game's own accessibility_element_focus
                focused = id;
            } else if (!e.enabled || (action == ACTIVATE ? !e.canActivate() : e.role != SLIDER)) return false;
            f = onAction;
        }
        if (f != null) f.call(action, id);
        return true;
    }

    @Override public int accessibility_element_add(int role, String label) {
        if (role < 0 || role > TAB || label == null || bytes(label) > MAX_TEXT) return INVALID_ARGUMENT;
        int id;
        synchronized (lock) {
            if (elements.size() >= MAX_ELEMENTS) return FAILED;
            Element e = new Element();
            id = e.id = nextElement++;
            e.role = role;
            e.label = label;
            elements.add(e);
        }
        structureChanged();
        return id;
    }
    @Override public int accessibility_element_remove(int id) {
        synchronized (lock) {
            Element e = find(id);
            if (e == null) return NOT_FOUND;
            elements.remove(e);
            if (focused == id) focused = 0;
        }
        structureChanged();
        return OK;
    }
    @Override public void accessibility_element_clear() {
        synchronized (lock) {
            if (elements.isEmpty()) return;
            elements.clear();
            focused = 0;
        }
        structureChanged();
    }
    @Override public boolean accessibility_element_exists(int id) { synchronized (lock) { return find(id) != null; } }
    @Override public int accessibility_element_count() { synchronized (lock) { return elements.size(); } }

    @Override public int accessibility_element_set_space(double w, double h, boolean keepAspect) {
        if (!finite(w, h) || w < 0 || h < 0 || (w == 0) != (h == 0)) return INVALID_ARGUMENT;
        synchronized (lock) {
            spaceW = w;
            spaceH = h;
            spaceAspect = keepAspect;
        }
        return OK;
    }
    @Override public int accessibility_element_set_rect(int id, double x, double y, double w, double h) {
        if (!finite(x, y, w, h) || w < 0 || h < 0) return INVALID_ARGUMENT;
        synchronized (lock) {
            Element e = find(id);
            if (e == null) return NOT_FOUND;
            e.x = x; e.y = y; e.w = w; e.h = h;
            e.placed = true;
        }
        return OK;
    }

    private int setText(int id, int which, String text) {
        if (text == null || bytes(text) > MAX_TEXT) return INVALID_ARGUMENT;
        synchronized (lock) {
            Element e = find(id);
            if (e == null) return NOT_FOUND;
            if (text.equals(which == 0 ? e.label : which == 1 ? e.hint : e.value)) return OK;
            if (which == 0) e.label = text; else if (which == 1) e.hint = text; else e.value = text;
        }
        contentChanged(id, which == 2 ? stateType() : AccessibilityEvent.CONTENT_CHANGE_TYPE_CONTENT_DESCRIPTION);
        return OK;
    }
    @Override public int accessibility_element_set_label(int id, String label) { return setText(id, 0, label); }
    @Override public int accessibility_element_set_hint(int id, String hint) { return setText(id, 1, hint); }
    @Override public int accessibility_element_set_value(int id, String value) { return setText(id, 2, value); }

    @Override public int accessibility_element_set_range(int id, double now, double minimum, double maximum) {
        if (!finite(now, minimum, maximum) || minimum >= maximum || now < minimum || now > maximum) return INVALID_ARGUMENT;
        synchronized (lock) {
            Element e = find(id);
            if (e == null) return NOT_FOUND;
            if (e.role != SLIDER && e.role != PROGRESS_BAR) return INVALID_ARGUMENT;
            if (e.ranged && e.now == now && e.minimum == minimum && e.maximum == maximum) return OK;
            e.ranged = true;
            e.now = now; e.minimum = minimum; e.maximum = maximum;
        }
        contentChanged(id, stateType());
        return OK;
    }

    private int setFlag(int id, int which, boolean on) {
        synchronized (lock) {
            Element e = find(id);
            if (e == null) return NOT_FOUND;
            if (which == 1 && e.role != CHECK_BOX && e.role != RADIO_BUTTON) return INVALID_ARGUMENT;
            if (which == 2 && e.role != MENU_ITEM && e.role != TAB) return INVALID_ARGUMENT;
            if (on == (which == 0 ? e.enabled : which == 1 ? e.checked : e.selected)) return OK;
            if (which == 0) e.enabled = on; else if (which == 1) e.checked = on; else e.selected = on;
        }
        contentChanged(id, stateType());
        return OK;
    }
    @Override public int accessibility_element_set_enabled(int id, boolean on) { return setFlag(id, 0, on); }
    @Override public int accessibility_element_set_checked(int id, boolean on) { return setFlag(id, 1, on); }
    @Override public int accessibility_element_set_selected(int id, boolean on) { return setFlag(id, 2, on); }

    @Override public int accessibility_element_focus(int id) {
        synchronized (lock) {
            if (id != 0 && find(id) == null) return NOT_FOUND;
            if (focused == id) return OK;
            focused = id;
        }
        // screen readers follow the focus of the keyboard
        if (id != 0) ui.post(() -> {
            attachView();
            send(id, AccessibilityEvent.TYPE_VIEW_FOCUSED, 0);
        });
        return OK;
    }
    @Override public int accessibility_element_get_focus() { synchronized (lock) { return focused; } }
    @Override public int accessibility_element_listen(GMFunction callback) { synchronized (lock) { onAction = callback; } return OK; }
    @Override public void accessibility_element_unlisten() { synchronized (lock) { onAction = null; } }

    @Override public int accessibility_element_simulate(int id, int action) {
        if (action < FOCUS || action > DECREMENT) return INVALID_ARGUMENT;
        if (!accessibility_element_exists(id)) return NOT_FOUND;
        return readerAction(id, action) ? OK : FAILED;
    }

    // ---------------------------------------------------------------------------------------------------------------
    // The game's view, as the screen reader sees it. Main thread
    // ---------------------------------------------------------------------------------------------------------------

    private View view;
    private int hovered = 0, readerFocus = 0;
    private boolean structureWaits;

    private static View findSurface(View v) {
        if (v instanceof SurfaceView) return v;
        if (v instanceof ViewGroup) {
            ViewGroup g = (ViewGroup) v;
            for (int i = 0; i < g.getChildCount(); i++) {
                View found = findSurface(g.getChildAt(i));
                if (found != null) return found;
            }
        }
        return null;
    }

    private View gameView() {
        if (view != null && view.isAttachedToWindow()) return view;
        Activity a = activity();
        if (a == null) return null;
        View root = a.getWindow().getDecorView(), found = findSurface(root);
        return found == null ? root : found;
    }

    private void attachView() {
        View v = gameView();
        if (v == null || v == view) return;
        detachView();
        view = v;
        v.setImportantForAccessibility(View.IMPORTANT_FOR_ACCESSIBILITY_YES);
        v.setAccessibilityDelegate(new View.AccessibilityDelegate() {
            @Override public AccessibilityNodeProvider getAccessibilityNodeProvider(View host) {
                return accessibility_element_count() > 0 ? provider : null; // without elements the view is as before
            }
        });
        v.setOnHoverListener((w, e) -> hover(e));
    }

    private void detachView() {
        if (view == null) return;
        view.setAccessibilityDelegate(null);
        view.setOnHoverListener(null);
        view = null;
        hovered = readerFocus = 0;
    }

    private void structureChanged() {
        synchronized (lock) {
            if (structureWaits) return;
            structureWaits = true;
        }
        ui.post(() -> {
            synchronized (lock) {
                structureWaits = false;
            }
            attachView();
            if (readerFocus != 0 && !accessibility_element_exists(readerFocus)) readerFocus = 0;
            send(View.NO_ID, AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED, AccessibilityEvent.CONTENT_CHANGE_TYPE_SUBTREE);
        });
    }

    private static int stateType() { return Build.VERSION.SDK_INT >= 30 ? AccessibilityEvent.CONTENT_CHANGE_TYPE_STATE_DESCRIPTION : AccessibilityEvent.CONTENT_CHANGE_TYPE_TEXT; }
    private void contentChanged(int id, int type) { ui.post(() -> send(id, AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED, type)); }

    private void send(int id, int type, int change) {
        AccessibilityManager m = manager();
        if (view == null || m == null || !m.isEnabled()) return;
        ViewParent parent = view.getParent();
        if (parent == null) return;
        AccessibilityEvent e = AccessibilityEvent.obtain(type);
        e.setPackageName(view.getContext().getPackageName());
        if (id == View.NO_ID) {
            e.setClassName(view.getClass().getName());
            e.setSource(view);
        } else {
            Element el = copyOf(id);
            if (el == null) return;
            e.setClassName(className(el));
            e.setSource(view, id);
            e.setEnabled(el.enabled);
            e.setChecked(el.checked);
            e.getText().add(el.label);
        }
        if (type == AccessibilityEvent.TYPE_WINDOW_CONTENT_CHANGED) e.setContentChangeTypes(change);
        parent.requestSendAccessibilityEvent(view, e);
    }

    // Exploring by touch: Android turns the finger into hover events
    private boolean hover(MotionEvent e) {
        AccessibilityManager m = manager();
        if (m == null || !m.isTouchExplorationEnabled() || accessibility_element_count() == 0) return false;
        int at = e.getActionMasked() == MotionEvent.ACTION_HOVER_EXIT ? 0 : elementAt(e.getX(), e.getY());
        if (at == hovered) return at != 0;
        int before = hovered;
        hovered = at;
        if (at != 0) send(at, AccessibilityEvent.TYPE_VIEW_HOVER_ENTER, 0);
        if (before != 0) send(before, AccessibilityEvent.TYPE_VIEW_HOVER_EXIT, 0);
        return at != 0 || before != 0;
    }

    private Rect placeOf(Element e) {
        double sx = 1, sy = 1, left = 0, top = 0;
        synchronized (lock) {
            if (spaceW > 0) {
                sx = view.getWidth() / spaceW;
                sy = view.getHeight() / spaceH;
                if (spaceAspect) {
                    sx = sy = Math.min(sx, sy);
                    left = (view.getWidth() - spaceW * sx) / 2;
                    top = (view.getHeight() - spaceH * sy) / 2;
                }
            }
        }
        return new Rect((int) Math.round(left + e.x * sx), (int) Math.round(top + e.y * sy), (int) Math.round(left + (e.x + e.w) * sx), (int) Math.round(top + (e.y + e.h) * sy));
    }
    private int elementAt(float x, float y) {
        ArrayList<Element> all;
        synchronized (lock) {
            all = new ArrayList<>(elements);
        }
        for (int i = all.size() - 1; i >= 0; i--) if (all.get(i).placed && placeOf(all.get(i)).contains((int) x, (int) y)) return all.get(i).id;
        return 0;
    }

    private static String className(Element e) {
        switch (e.role) {
            case BUTTON: case MENU_ITEM: return "android.widget.Button";
            case CHECK_BOX: return "android.widget.CheckBox";
            case RADIO_BUTTON: return "android.widget.RadioButton";
            case SLIDER: return "android.widget.SeekBar";
            case PROGRESS_BAR: return "android.widget.ProgressBar";
            case IMAGE: return "android.widget.ImageView";
            case TAB: return "android.view.View";
            default: return "android.widget.TextView";
        }
    }

    private final AccessibilityNodeProvider provider = new AccessibilityNodeProvider() {
        @Override public AccessibilityNodeInfo createAccessibilityNodeInfo(int id) {
            if (view == null) return null;
            if (id == HOST_VIEW_ID) {
                AccessibilityNodeInfo n = AccessibilityNodeInfo.obtain(view);
                view.onInitializeAccessibilityNodeInfo(n);
                synchronized (lock) {
                    for (Element e : elements) n.addChild(view, e.id);
                }
                return n;
            }
            Element e = copyOf(id);
            if (e == null) return null;
            AccessibilityNodeInfo n = AccessibilityNodeInfo.obtain(view, id);
            n.setPackageName(view.getContext().getPackageName());
            n.setClassName(className(e));
            n.setParent(view);
            n.setSource(view, id);
            n.setVisibleToUser(true);
            n.setEnabled(e.enabled);
            n.setFocusable(true);
            n.setFocused(accessibility_element_get_focus() == id);
            n.setAccessibilityFocused(readerFocus == id);
            n.setViewIdResourceName(view.getContext().getPackageName() + ":id/gm" + id);
            String value = e.valueText(), label = e.label;
            if (!value.isEmpty()) {
                if (Build.VERSION.SDK_INT >= 30) n.setStateDescription(value);
                else label = label.isEmpty() ? value : label + ", " + value;
            }
            if (!e.hint.isEmpty()) {
                if (Build.VERSION.SDK_INT >= 26) n.setHintText(e.hint);
                else label = label + ". " + e.hint;
            }
            if (e.role == TEXT || e.role == HEADING) n.setText(label);
            else n.setContentDescription(label);
            if (Build.VERSION.SDK_INT >= 28) {
                n.setHeading(e.role == HEADING);
                n.setScreenReaderFocusable(true);
            }
            if (e.role == TAB) n.getExtras().putCharSequence("AccessibilityNodeInfo.roleDescription", "Tab");
            n.setCheckable(e.role == CHECK_BOX || e.role == RADIO_BUTTON);
            n.setChecked(e.checked);
            n.setSelected(e.selected);
            if (e.ranged) n.setRangeInfo(AccessibilityNodeInfo.RangeInfo.obtain(AccessibilityNodeInfo.RangeInfo.RANGE_TYPE_FLOAT, (float) e.minimum, (float) e.maximum, (float) e.now));
            if (e.enabled && e.canActivate()) {
                n.setClickable(true);
                n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_CLICK);
            }
            if (e.enabled && e.role == SLIDER) {
                n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_FORWARD);
                n.addAction(AccessibilityNodeInfo.AccessibilityAction.ACTION_SCROLL_BACKWARD);
            }
            n.addAction(readerFocus == id ? AccessibilityNodeInfo.AccessibilityAction.ACTION_CLEAR_ACCESSIBILITY_FOCUS : AccessibilityNodeInfo.AccessibilityAction.ACTION_ACCESSIBILITY_FOCUS);
            Rect r = e.placed ? placeOf(e) : new Rect(0, 0, 1, 1); // a screen reader skips an empty rectangle
            n.setBoundsInParent(new Rect(r));
            int[] at = new int[2];
            view.getLocationOnScreen(at);
            r.offset(at[0], at[1]);
            n.setBoundsInScreen(r);
            return n;
        }

        @Override public boolean performAction(int id, int action, Bundle arguments) {
            if (view == null) return false;
            if (id == HOST_VIEW_ID) return view.performAccessibilityAction(action, arguments);
            if (!accessibility_element_exists(id)) return false;
            switch (action) {
                case AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS: {
                    if (readerFocus == id) return false;
                    int before = readerFocus;
                    readerFocus = id;
                    if (before != 0) send(before, AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUS_CLEARED, 0);
                    view.invalidate();
                    send(id, AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUSED, 0);
                    readerAction(id, FOCUS);
                    return true;
                }
                case AccessibilityNodeInfo.ACTION_CLEAR_ACCESSIBILITY_FOCUS:
                    if (readerFocus != id) return false;
                    readerFocus = 0;
                    view.invalidate();
                    send(id, AccessibilityEvent.TYPE_VIEW_ACCESSIBILITY_FOCUS_CLEARED, 0);
                    return true;
                case AccessibilityNodeInfo.ACTION_CLICK:
                    if (!readerAction(id, ACTIVATE)) return false;
                    send(id, AccessibilityEvent.TYPE_VIEW_CLICKED, 0);
                    return true;
                case AccessibilityNodeInfo.ACTION_SCROLL_FORWARD:
                    return readerAction(id, INCREMENT);
                case AccessibilityNodeInfo.ACTION_SCROLL_BACKWARD:
                    return readerAction(id, DECREMENT);
                default:
                    return false;
            }
        }

        @Override public AccessibilityNodeInfo findFocus(int focus) {
            int id = focus == AccessibilityNodeInfo.FOCUS_ACCESSIBILITY ? readerFocus : accessibility_element_get_focus();
            return id == 0 ? null : createAccessibilityNodeInfo(id);
        }
    };
}
