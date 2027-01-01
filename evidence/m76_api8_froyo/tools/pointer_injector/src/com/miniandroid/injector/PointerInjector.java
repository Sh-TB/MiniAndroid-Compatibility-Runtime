package com.miniandroid.injector;

import android.app.Instrumentation;
import android.os.Bundle;
import android.os.SystemClock;
import android.util.Log;
import android.view.MotionEvent;

/**
 * M76 reference-lab pointer injector.
 *
 * The headless QEMU1 goldfish-events device declares no ABS_X/ABS_Y, so
 * hardware touch injection is impossible on the API8 reference. This
 * instrumentation injects MotionEvents through IWindowManager.injectPointerEvent
 * (the exact mechanism Monkey uses), which delivers directly to the focused
 * window, independent of input device capabilities.
 *
 * Driven by:
 *   am instrument -w -e script "<steps>" com.miniandroid.injector/.PointerInjector
 * Steps (semicolon separated):
 *   tap <x> <y>
 *   drag <x1> <y1> <x2> <y2> [steps]
 *   key <android_keycode>
 *   text <string_with_underscores_for_spaces>
 *   sleep <ms>
 */
public class PointerInjector extends Instrumentation {
    private static final String TAG = "PointerInjector";
    private Bundle mArgs;

    @Override
    public void onCreate(Bundle arguments) {
        super.onCreate(arguments);
        mArgs = arguments;
        start();
    }

    @Override
    public void onStart() {
        int ok = 0, fail = 0;
        String script = "";
        if (mArgs != null) {
            script = mArgs.getString("script");
        }
        if (script == null) {
            script = "";
        }
        String[] steps = script.split(";");
        for (String step : steps) {
            step = step.trim();
            if (step.length() == 0) continue;
            String[] p = step.split("[\\s,]+");
            try {
                if (p[0].equals("tap") && p.length >= 3) {
                    tap(Integer.parseInt(p[1]), Integer.parseInt(p[2]));
                    ok++;
                } else if (p[0].equals("drag") && p.length >= 5) {
                    drag(Integer.parseInt(p[1]), Integer.parseInt(p[2]),
                         Integer.parseInt(p[3]), Integer.parseInt(p[4]),
                         p.length >= 6 ? Integer.parseInt(p[5]) : 10);
                    ok++;
                } else if (p[0].equals("key") && p.length >= 2) {
                    sendKeyDownUpSync(Integer.parseInt(p[1]));
                    ok++;
                } else if (p[0].equals("text") && p.length >= 2) {
                    sendStringSync(p[1].replace('_', ' '));
                    ok++;
                } else if (p[0].equals("sleep") && p.length >= 2) {
                    Thread.sleep(Integer.parseInt(p[1]));
                    ok++;
                } else {
                    Log.e(TAG, "bad step: " + step);
                    fail++;
                }
            } catch (Throwable t) {
                Log.e(TAG, "step failed: " + step, t);
                fail++;
            }
        }
        Log.i(TAG, "done ok=" + ok + " fail=" + fail);
        Bundle res = new Bundle();
        res.putString("result", "ok=" + ok + " fail=" + fail);
        finish(ok > 0 && fail == 0 ? 0 : 1, res);
    }

    private void tap(int x, int y) throws Exception {
        long down = SystemClock.uptimeMillis();
        MotionEvent e = MotionEvent.obtain(down, down, MotionEvent.ACTION_DOWN, x, y, 0);
        sendPointerSync(e);
        e.recycle();
        Thread.sleep(120);
        long up = SystemClock.uptimeMillis();
        e = MotionEvent.obtain(down, up, MotionEvent.ACTION_UP, x, y, 0);
        sendPointerSync(e);
        e.recycle();
    }

    private void drag(int x1, int y1, int x2, int y2, int steps) throws Exception {
        long down = SystemClock.uptimeMillis();
        MotionEvent e = MotionEvent.obtain(down, down, MotionEvent.ACTION_DOWN, x1, y1, 0);
        sendPointerSync(e);
        e.recycle();
        long t = down;
        for (int i = 1; i <= steps; i++) {
            Thread.sleep(50);
            t = SystemClock.uptimeMillis();
            int x = x1 + (x2 - x1) * i / steps;
            int y = y1 + (y2 - y1) * i / steps;
            e = MotionEvent.obtain(down, t, MotionEvent.ACTION_MOVE, x, y, 0);
            sendPointerSync(e);
            e.recycle();
        }
        Thread.sleep(60);
        t = SystemClock.uptimeMillis();
        e = MotionEvent.obtain(down, t, MotionEvent.ACTION_UP, x2, y2, 0);
        sendPointerSync(e);
        e.recycle();
    }
}
