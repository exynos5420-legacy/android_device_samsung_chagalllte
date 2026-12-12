/*
 * Copyright (C) 2026 The chagalllte legacy port
 * SPDX-License-Identifier: Apache-2.0
 *
 * IR blaster test: Philips RC5/RC6 and Samsung codes, sent through the
 * backported ConsumerIrManager or, like pre-4.4 IR remote apps, through
 * Samsung's "irda" IrdaManager found by reflection.
 */
package org.chagalllte.irtest;

import android.app.Activity;
import android.content.Context;
import android.hardware.ConsumerIrManager;
import android.os.Bundle;
import android.view.View;
import android.widget.Button;
import android.widget.CheckBox;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;

import java.lang.reflect.Method;
import java.util.ArrayList;

public class IrTest extends Activity {
    private static final int PHILIPS_CARRIER = 36000;
    private static final int SAMSUNG_CARRIER = 38000;

    /* RC5/RC6 commands shared by Philips devices */
    private static final int CMD_STANDBY = 12;
    private static final int CMD_MUTE = 13;
    private static final int CMD_VOL_UP = 16;
    private static final int CMD_VOL_DOWN = 17;

    /* RC5 system addresses */
    private static final int RC5_SYS_TV = 0;
    private static final int RC5_SYS_AMP = 16;
    private static final int RC5_SYS_TUNER = 17;

    private TextView mLog;
    private CheckBox mUseIrda;
    private boolean mToggle;

    // ------------------------------------------------------------- encoders

    /** Builds on/off durations from half-bit levels (true = carrier on). */
    private static final class Levels {
        final ArrayList<Integer> durations = new ArrayList<Integer>();
        boolean level = true; // patterns start with a mark
        boolean started;

        void add(boolean on, int us) {
            if (!started) {
                if (!on) {
                    return; // leading silence is meaningless
                }
                started = true;
                durations.add(us);
                level = true;
                return;
            }
            if (on == level) {
                int i = durations.size() - 1;
                durations.set(i, durations.get(i) + us);
            } else {
                durations.add(us);
                level = on;
            }
        }

        int[] toArray() {
            int n = durations.size();
            if (n % 2 == 0) {
                n--; // drop the trailing space
            }
            int[] a = new int[n];
            for (int i = 0; i < n; i++) {
                a[i] = durations.get(i);
            }
            return a;
        }
    }

    /** Philips RC5: 889us half bits; 1 = off/on, 0 = on/off. */
    private static void rc5(Levels l, int system, int command, boolean toggle) {
        final int half = 889;
        // S1=1, S2 = inverted bit 6 of the command (RC5X), toggle, 5+6 bits
        int bits = (1 << 13) | ((command & 0x40) == 0 ? 1 << 12 : 0)
                | (toggle ? 1 << 11 : 0) | ((system & 0x1f) << 6) | (command & 0x3f);
        for (int b = 13; b >= 0; b--) {
            boolean one = ((bits >> b) & 1) != 0;
            l.add(!one, half);
            l.add(one, half);
        }
    }

    /** Philips RC6 mode 0: 444us units; 1 = on/off, 0 = off/on. */
    private static void rc6(Levels l, int address, int command, boolean toggle) {
        final int t = 444;
        l.add(true, 6 * t);   // leader
        l.add(false, 2 * t);
        l.add(true, t);       // start bit (1)
        l.add(false, t);
        for (int i = 0; i < 3; i++) { // mode 000
            l.add(false, t);
            l.add(true, t);
        }
        l.add(toggle, 2 * t); // trailer bit, double width
        l.add(!toggle, 2 * t);
        int bits = ((address & 0xff) << 8) | (command & 0xff);
        for (int b = 15; b >= 0; b--) {
            boolean one = ((bits >> b) & 1) != 0;
            l.add(one, t);
            l.add(!one, t);
        }
    }

    /** Two frames with the same toggle bit, as a remote sends a short press. */
    private int[] philips(boolean useRc6, int addr, int cmd) {
        mToggle = !mToggle;
        Levels l = new Levels();
        for (int frame = 0; frame < 2; frame++) {
            if (useRc6) {
                rc6(l, addr, cmd, mToggle);
            } else {
                rc5(l, addr, cmd, mToggle);
            }
            l.add(false, 89000); // inter-frame gap
        }
        return l.toArray();
    }

    /** Samsung32: 4.5ms/4.5ms leader, 32 bits MSB first, 560us marks. */
    private static int[] samsungPattern(int code) {
        int[] p = new int[2 + 64 + 1];
        int n = 0;
        p[n++] = 4500;
        p[n++] = 4500;
        for (int bit = 31; bit >= 0; bit--) {
            p[n++] = 560;
            p[n++] = ((code >>> bit) & 1) != 0 ? 1690 : 560;
        }
        p[n++] = 560;
        return p;
    }

    // ------------------------------------------------------------------- UI

    private interface Code {
        int carrier();
        int[] pattern();
    }

    private void addButton(LinearLayout parent, String label, final Code code) {
        Button b = new Button(this);
        b.setText(label);
        b.setOnClickListener(new View.OnClickListener() {
            public void onClick(View v) {
                send(code.carrier(), code.pattern(), ((Button) v).getText().toString());
            }
        });
        parent.addView(b);
    }

    private Code rc6Code(final int addr, final int cmd) {
        return new Code() {
            public int carrier() { return PHILIPS_CARRIER; }
            public int[] pattern() { return philips(true, addr, cmd); }
        };
    }

    private Code rc5Code(final int sys, final int cmd) {
        return new Code() {
            public int carrier() { return PHILIPS_CARRIER; }
            public int[] pattern() { return philips(false, sys, cmd); }
        };
    }

    private TextView header(String s) {
        TextView t = new TextView(this);
        t.setText(s);
        t.setTextSize(18);
        t.setPadding(0, 16, 0, 4);
        return t;
    }

    @Override
    protected void onCreate(Bundle b) {
        super.onCreate(b);
        LinearLayout l = new LinearLayout(this);
        l.setOrientation(LinearLayout.VERTICAL);
        l.setPadding(16, 16, 16, 16);

        mUseIrda = new CheckBox(this);
        mUseIrda.setText("Send through Samsung IrdaManager (pre-4.4 apps' path)");
        l.addView(mUseIrda);

        l.addView(header("Philips TV (RC6, address 0)"));
        addButton(l, "TV standby", rc6Code(0, CMD_STANDBY));
        addButton(l, "TV volume +", rc6Code(0, CMD_VOL_UP));
        addButton(l, "TV volume -", rc6Code(0, CMD_VOL_DOWN));
        addButton(l, "TV mute", rc6Code(0, CMD_MUTE));
        addButton(l, "TV standby (RC5, older sets)", rc5Code(RC5_SYS_TV, CMD_STANDBY));

        l.addView(header("Philips receiver (RC5)"));
        addButton(l, "Receiver standby (system 16)", rc5Code(RC5_SYS_AMP, CMD_STANDBY));
        addButton(l, "Receiver volume + (system 16)", rc5Code(RC5_SYS_AMP, CMD_VOL_UP));
        addButton(l, "Receiver volume - (system 16)", rc5Code(RC5_SYS_AMP, CMD_VOL_DOWN));
        addButton(l, "Receiver standby (system 17)", rc5Code(RC5_SYS_TUNER, CMD_STANDBY));

        l.addView(header("Samsung TV"));
        addButton(l, "Samsung TV power", new Code() {
            public int carrier() { return SAMSUNG_CARRIER; }
            public int[] pattern() { return samsungPattern(0xE0E040BF); }
        });

        mLog = new TextView(this);
        l.addView(mLog);
        ScrollView sv = new ScrollView(this);
        sv.addView(l);
        setContentView(sv);

        ConsumerIrManager ir = (ConsumerIrManager) getSystemService(Context.CONSUMER_IR_SERVICE);
        StringBuilder sb = new StringBuilder();
        sb.append("ConsumerIrManager: ").append(ir != null);
        if (ir != null) {
            sb.append(", hasIrEmitter: ").append(ir.hasIrEmitter());
            ConsumerIrManager.CarrierFrequencyRange[] r = ir.getCarrierFrequencies();
            if (r != null) {
                sb.append("\ncarriers:");
                for (ConsumerIrManager.CarrierFrequencyRange f : r) {
                    sb.append(' ').append(f.getMinFrequency());
                }
            }
        }
        sb.append("\nirda (Samsung API): ").append(getSystemService("irda") != null);
        mLog.setText(sb);
    }

    private void log(String s) {
        mLog.setText(s + "\n" + mLog.getText());
    }

    private void send(int carrier, int[] pattern, String what) {
        long t = System.currentTimeMillis();
        try {
            if (mUseIrda.isChecked()) {
                // What pre-4.4 Samsung IR apps do: counts in carrier periods
                Object irda = getSystemService("irda");
                Method send = irda.getClass().getMethod("write_irsend", String.class);
                Method result = irda.getClass().getMethod("read_irsend");
                StringBuilder code = new StringBuilder().append(carrier);
                for (int us : pattern) {
                    code.append(',').append(((long) us * carrier + 500000) / 1000000);
                }
                send.invoke(irda, code.toString());
                log(what + ": IrdaManager, result " + result.invoke(irda) + ", "
                        + (System.currentTimeMillis() - t) + " ms");
            } else {
                ConsumerIrManager ir =
                        (ConsumerIrManager) getSystemService(Context.CONSUMER_IR_SERVICE);
                ir.transmit(carrier, pattern);
                log(what + ": ConsumerIrManager, " + (System.currentTimeMillis() - t) + " ms");
            }
        } catch (Exception e) {
            log(what + ": " + e);
        }
    }
}
