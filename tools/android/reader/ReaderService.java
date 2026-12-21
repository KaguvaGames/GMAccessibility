package com.kaguva.testreader;

import android.accessibilityservice.AccessibilityService;
import android.graphics.Rect;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;
import android.view.accessibility.AccessibilityEvent;
import android.view.accessibility.AccessibilityNodeInfo;

/**
 * A small stand-in for a screen reader, for the emulator: it counts as one for Android (spoken feedback, exploring by touch), writes down every
 * event of the demo and what its elements look like, and then uses them the way TalkBack does.
 */
public class ReaderService extends AccessibilityService {
    private static final String GAME = "com.kaguva.gmaccessibility";
    private final Handler later = new Handler(Looper.getMainLooper());
    private boolean planned;

    private static void say(String t) { Log.i("TestReader", t); }

    @Override protected void onServiceConnected() { say("connected"); }
    @Override public void onInterrupt() { say("INTERRUPT"); }

    @Override public void onAccessibilityEvent(AccessibilityEvent e) {
        if (!GAME.contentEquals(e.getPackageName() == null ? "" : e.getPackageName())) return;
        AccessibilityNodeInfo n = e.getSource();
        say("EVENT " + AccessibilityEvent.eventTypeToString(e.getEventType()) + " " + e.getText() + (n == null ? "" : " from " + describe(n)));
        if (planned) return;
        planned = true;
        later.postDelayed(this::use, 12000);
    }

    private static String describe(AccessibilityNodeInfo n) {
        Rect r = new Rect();
        n.getBoundsInScreen(r);
        return n.getClassName() + " '" + (n.getText() != null ? n.getText() : n.getContentDescription()) + "' state '" + n.getStateDescription() + "' hint '" + n.getHintText() + "'"
                + (n.isEnabled() ? "" : " disabled") + (n.isCheckable() ? n.isChecked() ? " checked" : " not checked" : "") + (n.isSelected() ? " selected" : "")
                + (n.isHeading() ? " heading" : "") + (n.getRangeInfo() != null ? " range " + n.getRangeInfo().getCurrent() : "") + (n.isAccessibilityFocused() ? " reader-focus" : "")
                + (n.isFocused() ? " focus" : "") + " " + r.toShortString();
    }

    private AccessibilityNodeInfo find(AccessibilityNodeInfo from, String name, boolean print) {
        if (from == null) return null;
        AccessibilityNodeInfo found = null;
        CharSequence label = from.getText() != null ? from.getText() : from.getContentDescription();
        if (print) say("NODE " + describe(from));
        if (label != null && label.toString().equals(name)) found = from;
        for (int i = 0; i < from.getChildCount(); i++) {
            AccessibilityNodeInfo f = find(from.getChild(i), name, print);
            if (found == null) found = f;
        }
        return found;
    }

    private void act(String name, int action) {
        AccessibilityNodeInfo n = find(getRootInActiveWindow(), name, false);
        say("ACTION " + action + " on " + name + ": " + (n == null ? "not found" : String.valueOf(n.performAction(action))));
    }

    private void use() {
        find(getRootInActiveWindow(), "", true);
        act("Play", AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS);
        act("Play", AccessibilityNodeInfo.ACTION_CLICK);
        act("Play online", AccessibilityNodeInfo.ACTION_CLICK);
        act("Music", AccessibilityNodeInfo.ACTION_CLICK);
        act("Volume", AccessibilityNodeInfo.ACTION_SCROLL_FORWARD);
        later.postDelayed(() -> {
            act("Hard", AccessibilityNodeInfo.ACTION_ACCESSIBILITY_FOCUS);
            find(getRootInActiveWindow(), "", true);
            say("READER DONE");
        }, 2000);
    }
}
