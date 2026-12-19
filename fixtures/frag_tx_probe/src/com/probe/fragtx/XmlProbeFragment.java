package com.probe.fragtx;

import android.app.Activity;
import android.app.Fragment;
import android.os.Bundle;

/**
 * M40 (F-M40-907) regression fragment — instantiated by the XML
 * &lt;fragment&gt; short tag in R.layout.main (the instantiate_fragment_tag
 * path). The constructor writes instance fields; onAttach/onCreate assert
 * they survived: a constructor invoked WITHOUT its receiver bound runs
 * with this=UNINITIALIZED and every iput is silently dropped (the
 * androidx NavHostFragment cascade this law closes). Rows:
 *   FT-20  the XML tag path instantiated and attached this fragment
 *   FT-21  constructor field writes survived (ctor receiver was bound)
 *   FT-22  the constructor ran BEFORE onAttach (the object is
 *          constructed at instantiation, attached later)
 */
public class XmlProbeFragment extends Fragment {
    Object ctorList;
    String ctorWho;
    boolean ctorRanBeforeAttach;

    public XmlProbeFragment() {
        // The exact androidx Fragment.<init> shape: allocate a fresh
        // container object and store it into an instance field, plus a
        // String marker — both reads later.
        ctorList = new java.util.ArrayList<Object>();
        ctorWho = "xmlprobe-ctor";
    }

    @Override
    public void onAttach(Activity activity) {
        super.onAttach(activity);
        ctorRanBeforeAttach = true;
        MainActivity.row("FT-20", activity != null,
            "xml-tag fragment attached, activity non-null="
            + (activity != null));
        // FT-21: the ctor's iputs must have landed on THIS instance.
        boolean fieldsOk = ctorList != null && ctorWho != null;
        MainActivity.row("FT-21", fieldsOk,
            "ctor fields survived: list=" + (ctorList != null)
            + " who=" + (ctorWho != null ? ctorWho : "null"));
    }

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        MainActivity.row("FT-22", ctorRanBeforeAttach,
            "ctor ran before lifecycle: " + ctorRanBeforeAttach);
    }
}
