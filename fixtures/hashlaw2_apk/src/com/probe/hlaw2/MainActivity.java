package com.probe.hlaw2;

import android.app.Activity;
import android.os.Bundle;
import java.util.HashMap;

/**
 * F-M39-906 wave 2 probe — THE UNIFIED IDENTITY-HASH LAW.
 *
 * Root cause (machine-proven on notepad 122 b7cf30c1… + cpustats 31):
 * the runtime answered the SAME object's inherited hashCode differently
 * depending on the method-ref spelling — the concrete-class spelling
 * (bridge_arm_49937, avalanche mix) vs the Ljava/lang/Object; spelling
 * (S-OBJHASH, oid*2654435761 Fibonacci) vs System.identityHashCode
 * (Fibonacci). The kotlinx persistent-map builder hashed Compose provider
 * keys via the concrete spelling while the type-erased putAll merge
 * re-hashed them via the Object spelling — the merged CHAMP nodes were
 * positioned by the wrong fragments, every lookup missed, and the
 * composition died with "CompositionLocal LocalConfiguration not present".
 *
 * Rows print as HLAW2|ID|PASS|detail via the engine println law.
 */
public class MainActivity extends Activity {

    static void row(String id, boolean ok, String detail) {
        System.out.println("HLAW2|" + id + "|" + (ok ? "PASS" : "FAIL")
                           + "|" + detail);
    }

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);

        Key k1 = new Key("alpha");
        Key k2 = new Key("beta");

        // The three authorities — must all answer the SAME value.
        int a = Holder.hashConcrete(k1);   // concrete-class spelling
        int b = Holder.hashObject(k1);     // Ljava/lang/Object; spelling
        int c = System.identityHashCode(k1);
        row("PARITY-3WAY", a == b && b == c,
            "concrete=" + a + " object=" + b + " identity=" + c);

        // Repeat-call stability per authority.
        row("STABLE-REPEAT",
            a == Holder.hashConcrete(k1) && b == Holder.hashObject(k1)
                && c == System.identityHashCode(k1),
            "all three stable across repeat calls");

        // Cross-spelling parity on a second, distinct key.
        int d = Holder.hashObject(k2);
        int e = Holder.hashConcrete(k2);
        row("PARITY-SECOND-KEY", d == e,
            "object=" + d + " concrete=" + e);
        row("DISTINCT-KEYS", d != a,
            "distinct objects hash differently (" + a + " vs " + d + ")");

        // null law: identityHashCode(null) == 0, never an exception.
        int n = System.identityHashCode(null);
        row("NULL-ZERO", n == 0, "identityHashCode(null)=" + n);

        // Array round-trip: the receiver arrives via aget-object (an
        // untyped Object[] element — the same shape as the CHAMP buffer
        // arrays in notepad's provider-map merge, where the runtime lost
        // the receiver's class tag and dispatched the Object spelling).
        Object[] box = new Object[] { k1 };
        Object viaArr = box[0];
        int g = viaArr.hashCode();
        row("ARRAY-ELEMENT-PARITY", g == a,
            "array-roundtrip=" + g + " vs concrete=" + a);

        // HashMap round-trip keyed by the non-overriding Key: put through
        // one call frame, containsKey/get through another (HashMap's
        // internal Object-typed key.hashCode() spelling).
        HashMap<Key, String> m = new HashMap<Key, String>();
        m.put(k1, "v1");
        m.put(k2, "v2");
        row("HASHMAP-ROUNDTRIP",
            "v1".equals(m.get(k1)) && "v2".equals(m.get(k2))
                && m.containsKey(k1) && m.containsKey(k2),
            "put/get/containsKey across call frames");
    }
}
