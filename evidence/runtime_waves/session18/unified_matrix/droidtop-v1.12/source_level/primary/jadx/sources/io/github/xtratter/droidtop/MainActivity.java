            package io.github.xtratter.droidtop;

            import android.app.Activity;
            import android.app.AlertDialog;
            import android.content.ClipData;
            import android.content.ClipboardManager;
            import android.content.Context;
            import android.content.DialogInterface;
            import android.content.Intent;
            import android.content.SharedPreferences;
            import android.content.res.ColorStateList;
            import android.content.res.TypedArray;
            import android.graphics.Bitmap;
            import android.graphics.Insets;
            import android.graphics.drawable.ColorDrawable;
            import android.graphics.drawable.Drawable;
            import android.graphics.drawable.GradientDrawable;
            import android.os.Build;
            import android.os.Bundle;
            import android.os.Handler;
            import android.os.Vibrator;
            import android.os.VibratorManager;
            import android.provider.Settings;
            import android.text.Html;
            import android.text.TextUtils;
            import android.text.method.LinkMovementMethod;
            import android.view.MenuItem;
            import android.view.MotionEvent;
            import android.view.ScaleGestureDetector;
            import android.view.View;
            import android.view.ViewGroup;
            import android.view.Window;
            import android.view.WindowInsets;
            import android.view.WindowInsetsController;
            import android.view.WindowManager;
            import android.view.inputmethod.InputMethodManager;
            import android.widget.AdapterView;
            import android.widget.Button;
            import android.widget.CompoundButton;
            import android.widget.EditText;
            import android.widget.HorizontalScrollView;
            import android.widget.ImageButton;
            import android.widget.ImageView;
            import android.widget.LinearLayout;
            import android.widget.ListAdapter;
            import android.widget.ListView;
            import android.widget.PopupMenu;
            import android.widget.RadioButton;
            import android.widget.RadioGroup;
            import android.widget.ScrollView;
            import android.widget.Switch;
            import android.widget.TextView;
            import android.widget.Toast;
            import b.AbstractC0002b;
            import b.AbstractC0041v;
            import b.B;
            import b.C;
            import b.C0004c;
            import b.C0007d0;
            import b.C0008e;
            import b.C0010f;
            import b.C0012g;
            import b.C0014h;
            import b.C0016i;
            import b.C0017i0;
            import b.C0018j;
            import b.C0020k;
            import b.C0023l0;
            import b.C0024m;
            import b.C0026n;
            import b.C0027n0;
            import b.C0028o;
            import b.C0031p0;
            import b.C0033q0;
            import b.C0048y0;
            import b.C0049z;
            import b.C0050z0;
            import b.D;
            import b.E;
            import b.EnumC0000a;
            import b.EnumC0034r0;
            import b.F;
            import b.F0;
            import b.H;
            import b.J0;
            import b.K0;
            import b.L;
            import b.M;
            import b.M0;
            import b.O0;
            import b.P0;
            import b.Q;
            import b.RunnableC0013g0;
            import b.T0;
            import b.ViewOnClickListenerC0030p;
            import b.ViewOnClickListenerC0039u;
            import b.ViewOnLongClickListenerC0037t;
            import b.W0;
            import b.X;
            import b.i1;
            import b.j1;
            import b.k1;
            import b.l1;
            import b.n1;
            import b.p1;
            import b.r1;
            import c.b;
            import c.e;
            import c.f;
            import c.g;
            import c.i;
            import d.c;
            import d.d;
            import e.h;
            import e.p;
            import e.r;
            import i.a;
            import io.github.xtratter.droidtop.MainActivity;
            import io.github.xtratter.droidtop.OverlayService;
            import io.github.xtratter.droidtop.R;
            import io.github.xtratter.droidtop.RecordService;
            import j.l;
            import java.text.SimpleDateFormat;
            import java.util.ArrayList;
            import java.util.Arrays;
            import java.util.Collection;
            import java.util.Comparator;
            import java.util.Date;
            import java.util.HashMap;
            import java.util.HashSet;
            import java.util.Iterator;
            import java.util.LinkedHashMap;
            import java.util.List;
            import java.util.Locale;
            import java.util.concurrent.ConcurrentHashMap;
            import java.util.regex.Pattern;
            
            /* JADX INFO: loaded from: classes.dex */
            public final class MainActivity extends Activity implements T0 {
                public static final /* synthetic */ int K = 0;
                public F A;
                public i1 C;
                public boolean D;
                public boolean F;
                public int G;
                public int H;
                public boolean I;

                /* JADX INFO: renamed from: a, reason: collision with root package name */
                public C0048y0 f633a;

                /* JADX INFO: renamed from: b, reason: collision with root package name */
                public n1 f634b;

                /* JADX INFO: renamed from: c, reason: collision with root package name */
                public ListView f635c;

                /* JADX INFO: renamed from: d, reason: collision with root package name */
                public View f636d;

                /* JADX INFO: renamed from: e, reason: collision with root package name */
                public LinearLayout f637e;
                public TextView f;

                /* JADX INFO: renamed from: g, reason: collision with root package name */
                public ImageButton f638g;

                /* JADX INFO: renamed from: h, reason: collision with root package name */
                public ImageButton f639h;

                /* JADX INFO: renamed from: i, reason: collision with root package name */
                public View f640i;

                /* JADX INFO: renamed from: j, reason: collision with root package name */
                public EditText f641j;
                public View k;

                /* JADX INFO: renamed from: l, reason: collision with root package name */
                public b f642l;

                /* JADX INFO: renamed from: m, reason: collision with root package name */
                public EnumC0000a f643m;

                /* JADX INFO: renamed from: q, reason: collision with root package name */
                public TextView f647q;

                /* JADX INFO: renamed from: r, reason: collision with root package name */
                public C0028o f648r;
                public C0031p0 s;
                public C0012g t;
                public D u;
                public C0020k v;
                public C0033q0 w;
                public TextView x;
                public HorizontalScrollView y;
                public l1 z;

                /* JADX INFO: renamed from: n, reason: collision with root package name */
                public int f644n = -1;

                /* JADX INFO: renamed from: o, reason: collision with root package name */
                public final HashSet f645o = new HashSet();

                /* JADX INFO: renamed from: p, reason: collision with root package name */
                public Object f646p = p.f630a;
                public final C0023l0 B = new C0023l0(this);
                public String E = "";
                public final d J = new d(new C0010f(this, 2));

                public static final void f(LinearLayout linearLayout, MainActivity mainActivity, View view, float f) {
                    LinearLayout.LayoutParams layoutParams = new LinearLayout.LayoutParams(-1, -2);
                    layoutParams.bottomMargin = mainActivity.j(f);
                    linearLayout.addView(view, layoutParams);
                }

                public static final void l(MainActivity mainActivity, AlertDialog alertDialog, LinearLayout linearLayout) {
                    boolean z = Build.VERSION.SDK_INT >= 31 && ((WindowManager) mainActivity.getSystemService(WindowManager.class)).isCrossWindowBlurEnabled();
                    Window window = alertDialog.getWindow();
                    if (window != null) {
                        window.setBackgroundDrawable(new B(mainActivity, 28.0f, z ? r1.w : r1.x, 8));
                    }
                    Iterator it = h.o(-1, -2, -3).iterator();
                    while (it.hasNext()) {
                        Button button = alertDialog.getButton(((Number) it.next()).intValue());
                        if (button != null) {
                            button.setTextColor(r1.f453a);
                        }
                    }
                    mainActivity.k(alertDialog, linearLayout);
                }

                @Override // b.T0
                public final boolean a() {
                    return true;
                }

                @Override // b.T0
                public final void b(i1 i1Var) {
                    j.d.e(i1Var, "s");
                    this.C = i1Var;
                    if (this.D) {
                        return;
                    }
                    n(false);
                }

                public final void c(EnumC0000a enumC0000a) {
                    C0048y0 c0048y0 = this.f633a;
                    if (c0048y0 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    j.d.e(enumC0000a, "a");
                    String strName = enumC0000a.name();
                    c0048y0.f529c.b(C0048y0.x[1], strName);
                    if (enumC0000a != EnumC0000a.f205a) {
                        Toast.makeText(this, R.string.access_asking, 0).show();
                    }
                    C0017i0 c0017i0 = new C0017i0(this, enumC0000a, 0);
                    Handler handler = W0.f185c;
                    if (handler != null) {
                        handler.post(new O0(enumC0000a, c0017i0, 1));
                    } else {
                        j.d.g("handler");
                        throw null;
                    }
                }

                /* JADX WARN: Code duplicated, block: B:36:0x006d  */
                public final void d() {
                    int i2;
                    n1 n1Var = this.f634b;
                    if (n1Var == null) {
                        j.d.g("table");
                        throw null;
                    }
                    C0048y0 c0048y0 = this.f633a;
                    if (c0048y0 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    n1Var.d(c0048y0.b());
                    C0033q0 c0033q0 = this.w;
                    if (c0033q0 == null) {
                        j.d.g("meters");
                        throw null;
                    }
                    C0048y0 c0048y1 = this.f633a;
                    if (c0048y1 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    c0033q0.setFont(c0048y1.b());
                    C0048y0 c0048y2 = this.f633a;
                    if (c0048y2 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    boolean zE = c0048y2.e();
                    C0028o c0028o = this.f648r;
                    if (c0028o == null) {
                        j.d.g("cpuCard");
                        throw null;
                    }
                    c0028o.setVisibility(zE ? 8 : 0);
                    C0031p0 c0031p0 = this.s;
                    if (c0031p0 == null) {
                        j.d.g("memCard");
                        throw null;
                    }
                    C0028o c0028o2 = this.f648r;
                    if (c0028o2 == null) {
                        j.d.g("cpuCard");
                        throw null;
                    }
                    c0031p0.setVisibility(c0028o2.getVisibility());
                    C0012g c0012g = this.t;
                    if (c0012g == null) {
                        j.d.g("batteryCard");
                        throw null;
                    }
                    C0028o c0028o3 = this.f648r;
                    if (c0028o3 == null) {
                        j.d.g("cpuCard");
                        throw null;
                    }
                    c0012g.setVisibility(c0028o3.getVisibility());
                    D d2 = this.u;
                    if (d2 == null) {
                        j.d.g("gpuCard");
                        throw null;
                    }
                    if (zE) {
                        i2 = 8;
                    } else {
                        i1 i1Var = this.C;
                        if ((i1Var != null ? i1Var.f318n : null) == null) {
                            i2 = 8;
                        } else {
                            i2 = 0;
                        }
                    }
                    d2.setVisibility(i2);
                    C0020k c0020k = this.v;
                    if (c0020k == null) {
                        j.d.g("chips");
                        throw null;
                    }
                    C0028o c0028o4 = this.f648r;
                    if (c0028o4 == null) {
                        j.d.g("cpuCard");
                        throw null;
                    }
                    c0020k.setVisibility(c0028o4.getVisibility());
                    HorizontalScrollView horizontalScrollView = this.y;
                    if (horizontalScrollView == null) {
                        j.d.g("sortScroll");
                        throw null;
                    }
                    C0028o c0028o5 = this.f648r;
                    if (c0028o5 == null) {
                        j.d.g("cpuCard");
                        throw null;
                    }
                    horizontalScrollView.setVisibility(c0028o5.getVisibility());
                    C0033q0 c0033q1 = this.w;
                    if (c0033q1 == null) {
                        j.d.g("meters");
                        throw null;
                    }
                    c0033q1.setVisibility(zE ? 0 : 8);
                    F f = this.A;
                    if (f == null) {
                        j.d.g("header");
                        throw null;
                    }
                    C0033q0 c0033q2 = this.w;
                    if (c0033q2 == null) {
                        j.d.g("meters");
                        throw null;
                    }
                    f.setVisibility(c0033q2.getVisibility());
                    s();
                    F f2 = this.A;
                    if (f2 == null) {
                        j.d.g("header");
                        throw null;
                    }
                    f2.requestLayout();
                    ListView listView = this.f635c;
                    if (listView == null) {
                        j.d.g("list");
                        throw null;
                    }
                    listView.invalidateViews();
                    OverlayService overlayService = OverlayService.f649h;
                    if (overlayService != null) {
                        overlayService.c();
                    }
                    n(false);
                }

                @Override // android.app.Activity, android.view.Window.Callback
                public final boolean dispatchTouchEvent(MotionEvent motionEvent) {
                    j.d.e(motionEvent, "e");
                    C0048y0 c0048y0 = this.f633a;
                    if (c0048y0 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    if (!c0048y0.e()) {
                        return super.dispatchTouchEvent(motionEvent);
                    }
                    d dVar = this.J;
                    ((ScaleGestureDetector) dVar.a()).onTouchEvent(motionEvent);
                    if (!this.I) {
                        return super.dispatchTouchEvent(motionEvent);
                    }
                    if (motionEvent.getActionMasked() == 5 || ((ScaleGestureDetector) dVar.a()).isInProgress()) {
                        MotionEvent motionEventObtain = MotionEvent.obtain(motionEvent);
                        motionEventObtain.setAction(3);
                        super.dispatchTouchEvent(motionEventObtain);
                        motionEventObtain.recycle();
                    }
                    if (motionEvent.getActionMasked() == 1 || motionEvent.getActionMasked() == 3) {
                        this.I = false;
                    }
                    return true;
                }

                public final void e(a aVar) {
                    aVar.a();
                    int i2 = r1.f453a;
                    C0048y0 c0048y0 = this.f633a;
                    if (c0048y0 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    r1.a(this, c0048y0.g());
                    setTheme(r1.f457e ? R.style.AppTheme_Light : R.style.AppTheme);
                    h();
                    getWindow().getDecorView().requestApplyInsets();
                    OverlayService overlayService = OverlayService.f649h;
                    if (overlayService != null) {
                        overlayService.e();
                    }
                }

                public final void h() {
                    e eVar;
                    WindowInsetsController insetsController;
                    final int i2 = 3;
                    final int i3 = 5;
                    final int i4 = 1;
                    getWindow().setBackgroundDrawable(r1.f ? new C0004c() : new ColorDrawable(r1.f456d));
                    int i5 = Build.VERSION.SDK_INT;
                    if (i5 >= 30) {
                        getWindow().setDecorFitsSystemWindows(false);
                    } else {
                        getWindow().getDecorView().setSystemUiVisibility((r1.f457e ? 8208 : 0) | 1792);
                    }
                    if (i5 >= 29) {
                        getWindow().setNavigationBarContrastEnforced(false);
                        getWindow().setStatusBarContrastEnforced(false);
                    }
                    setContentView(R.layout.activity_main);
                    n1 n1Var = new n1(this);
                    String string = getString(R.string.col_command);
                    j.d.e(string, "<set-?>");
                    n1Var.f393j = string;
                    this.f634b = n1Var;
                    this.f635c = (ListView) findViewById(R.id.list);
                    this.f636d = findViewById(R.id.topBar);
                    this.f = (TextView) findViewById(R.id.modeChip);
                    this.f638g = (ImageButton) findViewById(R.id.btnPause);
                    this.f639h = (ImageButton) findViewById(R.id.btnOverlay);
                    this.f640i = findViewById(R.id.searchBox);
                    this.f641j = (EditText) findViewById(R.id.searchField);
                    int i6 = r1.f453a;
                    int iQ = r1.q(r1.i(r1.f456d, r1.y, 0.6f), 0.9f);
                    findViewById(R.id.bar).setBackground(new B(this, 32.0f, iQ, 8));
                    View view = this.f640i;
                    if (view == null) {
                        j.d.g("searchBox");
                        throw null;
                    }
                    view.setBackground(new B(this, 26.0f, iQ, 8));
                    View viewFindViewById = findViewById(R.id.topScrim);
                    this.k = viewFindViewById;
                    if (viewFindViewById == null) {
                        j.d.g("topScrim");
                        throw null;
                    }
                    viewFindViewById.setBackground(new GradientDrawable(GradientDrawable.Orientation.TOP_BOTTOM, new int[]{r1.q(r1.f456d, 0.94f), r1.q(r1.f456d, 0.7f), r1.q(r1.f456d, 0.0f)}));
                    if (i5 >= 30 && (insetsController = getWindow().getInsetsController()) != null) {
                        insetsController.setSystemBarsAppearance(r1.f457e ? 24 : 0, 24);
                    }
                    ColorStateList colorStateListValueOf = ColorStateList.valueOf(r1.f464n);
                    j.d.d(colorStateListValueOf, "valueOf(...)");
                    int[] iArr = {R.id.btnSearch, R.id.btnPause, R.id.btnOverlay, R.id.btnMore, R.id.btnSearchClose};
                    for (int i7 = 0; i7 < 5; i7++) {
                        ((ImageButton) findViewById(iArr[i7])).setImageTintList(colorStateListValueOf);
                    }
                    ((ImageView) findViewById(R.id.searchIcon)).setImageTintList(colorStateListValueOf);
                    ((TextView) findViewById(R.id.title)).setTextColor(r1.f464n);
                    EditText editText = this.f641j;
                    if (editText == null) {
                        j.d.g("searchField");
                        throw null;
                    }
                    editText.setTextColor(r1.f464n);
                    EditText editText2 = this.f641j;
                    if (editText2 == null) {
                        j.d.g("searchField");
                        throw null;
                    }
                    editText2.setHintTextColor(r1.f466p);
                    TextView textView = (TextView) findViewById(R.id.title);
                    textView.setOnClickListener(new View.OnClickListener(this) { // from class: b.a0

                        /* JADX INFO: renamed from: b, reason: collision with root package name */
                        public final /* synthetic */ MainActivity f210b;

                        {
                            this.f210b = this;
                        }

                        /* JADX WARN: Multi-variable type inference failed */
                        /* JADX WARN: Type inference fix 'apply assigned field type' failed
                        java.lang.UnsupportedOperationException: ArgType.getObject(), call class: class jadx.core.dex.instructions.args.ArgType$UnknownArg
                        	at jadx.core.dex.instructions.args.ArgType.getObject(ArgType.java:596)
                        	at jadx.core.dex.attributes.nodes.ClassTypeVarsAttr.getTypeVarsMapFor(ClassTypeVarsAttr.java:35)
                        	at jadx.core.dex.nodes.utils.TypeUtils.replaceClassGenerics(TypeUtils.java:177)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.insertExplicitUseCast(FixTypesVisitor.java:397)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.tryFieldTypeWithNewCasts(FixTypesVisitor.java:359)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.applyFieldType(FixTypesVisitor.java:309)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.visit(FixTypesVisitor.java:94)
                         */
                        @Override // android.view.View.OnClickListener
                        public final void onClick(View view2) {
                            Object[] objArr = 0;
                            final MainActivity mainActivity = this.f210b;
                            switch (i4) {
                                case 0:
                                    int i8 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                                case 1:
                                    int i9 = MainActivity.K;
                                    g.a aVar = p1.f430h;
                                    C0048y0 c0048y0 = mainActivity.f633a;
                                    if (c0048y0 != null) {
                                        mainActivity.r((p1) aVar.get((c0048y0.g().ordinal() + 1) % aVar.a()));
                                        return;
                                    } else {
                                        j.d.g("prefs");
                                        throw null;
                                    }
                                case 2:
                                    View view3 = mainActivity.f640i;
                                    if (view3 != null) {
                                        mainActivity.p(view3.getVisibility() != 0);
                                        return;
                                    } else {
                                        j.d.g("searchBox");
                                        throw null;
                                    }
                                case 3:
                                    int i10 = MainActivity.K;
                                    mainActivity.p(false);
                                    return;
                                case 4:
                                    mainActivity.D = !mainActivity.D;
                                    mainActivity.t();
                                    if (mainActivity.D) {
                                        return;
                                    }
                                    mainActivity.n(false);
                                    return;
                                case 5:
                                    int i11 = MainActivity.K;
                                    if (OverlayService.f649h != null) {
                                        j.d.e(mainActivity, "ctx");
                                        mainActivity.stopService(new Intent(mainActivity, (Class<?>) OverlayService.class));
                                    } else {
                                        mainActivity.q();
                                    }
                                    ImageButton imageButton = mainActivity.f639h;
                                    if (imageButton != null) {
                                        imageButton.postDelayed(new RunnableC0009e0(objArr == true ? 1 : 0, mainActivity), 300L);
                                        return;
                                    } else {
                                        j.d.g("btnOverlay");
                                        throw null;
                                    }
                                case 6:
                                    int i12 = MainActivity.K;
                                    j.d.b(view2);
                                    mainActivity.getClass();
                                    PopupMenu popupMenu = new PopupMenu(mainActivity, view2, 8388613);
                                    popupMenu.getMenuInflater().inflate(R.menu.main, popupMenu.getMenu());
                                    Q q2 = RecordService.k;
                                    if (q2 != null) {
                                        MenuItem menuItemFindItem = popupMenu.getMenu().findItem(R.id.record_stop);
                                        menuItemFindItem.setVisible(true);
                                        menuItemFindItem.setTitle(mainActivity.getString(R.string.rec_stop_named, (String) q2.f159c));
                                    }
                                    popupMenu.setOnMenuItemClickListener(new PopupMenu.OnMenuItemClickListener() { // from class: b.h0
                                        @Override // android.widget.PopupMenu.OnMenuItemClickListener
                                        public final boolean onMenuItemClick(MenuItem menuItem) {
                                            int i13 = 5;
                                            int i14 = 20;
                                            int i15 = 10;
                                            int i16 = 4;
                                            int i17 = 0;
                                            int i18 = MainActivity.K;
                                            int itemId = menuItem.getItemId();
                                            final MainActivity mainActivity2 = mainActivity;
                                            if (itemId == R.id.root) {
                                                mainActivity2.o();
                                            } else {
                                                if (itemId != R.id.device) {
                                                    if (itemId == R.id.copy_summary) {
                                                        i1 i1Var = W0.f191j;
                                                        if (i1Var != null) {
                                                            String string2 = mainActivity2.getString(R.string.app_name);
                                                            j.d.d(string2, "getString(...)");
                                                            C0048y0 c0048y1 = mainActivity2.f633a;
                                                            if (c0048y1 == null) {
                                                                j.d.g("prefs");
                                                                throw null;
                                                            }
                                                            final boolean zC = c0048y1.c();
                                                            StringBuilder sb = new StringBuilder("DroidTop · ");
                                                            Locale locale = Locale.ROOT;
                                                            sb.append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", locale).format(new Date()));
                                                            sb.append(" · ");
                                                            sb.append(Build.MODEL);
                                                            sb.append('\n');
                                                            float f = i1Var.f309c;
                                                            String str = "—";
                                                            String strConcat = Float.isNaN(f) ? "—" : L.s(f).concat("%");
                                                            float f2 = i1Var.f316l;
                                                            if (!Float.isNaN(f2)) {
                                                                Object[] objArrCopyOf = Arrays.copyOf(new Object[]{Float.valueOf(f2)}, 1);
                                                                str = String.format(locale, "%.0f°C", Arrays.copyOf(objArrCopyOf, objArrCopyOf.length));
                                                            }
                                                            String str2 = str;
                                                            ArrayList arrayList = i1Var.f308b;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cpu, strConcat, str2, Integer.valueOf(arrayList.size())));
                                                            sb.append('\n');
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cores, e.g.v(arrayList, " ", null, null, new C0014h(i14), 30)));
                                                            sb.append('\n');
                                                            long j2 = i1Var.f310d;
                                                            long j3 = j2 - i1Var.f311e;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_mem, L.N(mainActivity2, j3), L.N(mainActivity2, j2), L.s((j3 * 100.0f) / d.f.d(j2, 1L))));
                                                            long j4 = i1Var.f312g;
                                                            if (j4 > 0) {
                                                                sb.append(" · ");
                                                                sb.append(L.Q(mainActivity2, R.string.sum_swap, L.N(mainActivity2, j4 - i1Var.f313h), L.N(mainActivity2, j4)));
                                                            }
                                                            sb.append('\n');
                                                            C c2 = i1Var.f318n;
                                                            if (c2 != null) {
                                                                float f3 = c2.f25a;
                                                                Float fValueOf = Float.valueOf(f3);
                                                                if (Float.isNaN(f3)) {
                                                                    fValueOf = null;
                                                                }
                                                                String strConcat2 = fValueOf != null ? L.s(fValueOf.floatValue()).concat("%") : null;
                                                                int i19 = c2.f26b;
                                                                Integer numValueOf = Integer.valueOf(i19);
                                                                if (i19 <= 0) {
                                                                    numValueOf = null;
                                                                }
                                                                String str3 = numValueOf != null ? numValueOf.intValue() + " MHz" : null;
                                                                float f4 = c2.f29e;
                                                                Float fValueOf2 = Float.valueOf(f4);
                                                                if (Float.isNaN(f4)) {
                                                                    fValueOf2 = null;
                                                                }
                                                                ArrayList arrayListP = e.h.p(c2.f28d, strConcat2, str3, fValueOf2 != null ? L.P(fValueOf2.floatValue()) : null);
                                                                sb.append("GPU: ");
                                                                sb.append(e.g.v(arrayListP, " · ", null, null, null, 62));
                                                                sb.append('\n');
                                                            }
                                                            C0008e c0008e = i1Var.f319o;
                                                            if (c0008e != null) {
                                                                Integer numValueOf2 = Integer.valueOf(c0008e.f245a);
                                                                float f5 = c0008e.f;
                                                                sb.append(L.Q(mainActivity2, R.string.sum_battery, numValueOf2, f5 < 10.0f ? L.f("%.2f W", Float.valueOf(f5)) : L.f("%.1f W", Float.valueOf(f5)), L.Q(mainActivity2, c0008e.f246b ? R.string.b_charging : R.string.b_discharging, new Object[0]), L.P(c0008e.f250g)));
                                                                sb.append('\n');
                                                            }
                                                            float[] fArr = i1Var.f314i;
                                                            if (fArr != null) {
                                                                sb.append(L.Q(mainActivity2, R.string.sum_load, L.f("%.2f", Float.valueOf(fArr[0])), L.f("%.2f", Float.valueOf(fArr[1])), L.f("%.2f", Float.valueOf(fArr[2]))));
                                                                sb.append(" · ");
                                                            }
                                                            ArrayList arrayList2 = i1Var.k;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_tasks, Integer.valueOf(arrayList2.size()), Integer.valueOf(i1Var.f321q)));
                                                            sb.append('\n');
                                                            List<C0050z0> listO = n.e.o(n.e.n(new n.i(new C0044w0((n.d) new C0025m0(arrayList2), true, new i.l() { // from class: b.m1
                                                                @Override // i.l
                                                                public final Object b(Object obj) {
                                                                    C0050z0 c0050z0 = (C0050z0) obj;
                                                                    j.d.e(c0050z0, "it");
                                                                    return Boolean.valueOf(zC || !c0050z0.a());
                                                                }
                                                            }), new C0049z(15), 0), 10));
                                                            if (!listO.isEmpty()) {
                                                                sb.append('\n');
                                                                sb.append(L.Q(mainActivity2, R.string.sum_top, Integer.valueOf(listO.size())));
                                                                sb.append('\n');
                                                                for (C0050z0 c0050z0 : listO) {
                                                                    sb.append(String.format(Locale.ROOT, "%7d  %6s%%  %6s  %s", Arrays.copyOf(new Object[]{Integer.valueOf(c0050z0.f544a), L.s(c0050z0.f558q), L.M(c0050z0.k), c0050z0.f555n}, 4)));
                                                                    sb.append('\n');
                                                                }
                                                            }
                                                            String string3 = sb.toString();
                                                            j.d.d(string3, "toString(...)");
                                                            String string4 = o.g.T(string3).toString();
                                                            j.d.e(string4, "text");
                                                            ((ClipboardManager) mainActivity2.getSystemService(ClipboardManager.class)).setPrimaryClip(ClipData.newPlainText(string2, string4));
                                                            if (Build.VERSION.SDK_INT < 33) {
                                                                Toast.makeText(mainActivity2, R.string.copied, 0).show();
                                                            }
                                                        }
                                                    } else if (itemId == R.id.record_stop) {
                                                        Q q3 = RecordService.k;
                                                        j.d.e(mainActivity2, "ctx");
                                                        mainActivity2.startService(new Intent(mainActivity2, (Class<?>) RecordService.class).setAction("stop"));
                                                    } else if (itemId == R.id.settings) {
                                                        C0048y0 c0048y2 = mainActivity2.f633a;
                                                        if (c0048y2 == null) {
                                                            j.d.g("prefs");
                                                            throw null;
                                                        }
                                                        float f6 = mainActivity2.getResources().getDisplayMetrics().density;
                                                        LinearLayout linearLayout = new LinearLayout(mainActivity2);
                                                        linearLayout.setOrientation(1);
                                                        int i20 = (int) (20 * f6);
                                                        int i21 = (int) (8 * f6);
                                                        linearLayout.setPadding(i20, i21, i20, i21);
                                                        j.l lVar = new j.l(0);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_appearance);
                                                        TextView textView2 = new TextView(mainActivity2);
                                                        textView2.setText(mainActivity2.getString(R.string.s_theme) + ": " + mainActivity2.getString(c0048y2.g().f431a));
                                                        textView2.setTextSize(16.0f);
                                                        int i22 = (int) (((float) 48) * f6);
                                                        textView2.setMinHeight(i22);
                                                        textView2.setGravity(16);
                                                        int i23 = r1.f453a;
                                                        textView2.setTextColor(r1.f464n);
                                                        textView2.setOnClickListener(new ViewOnClickListenerC0030p(lVar, mainActivity2, 1));
                                                        linearLayout.addView(textView2);
                                                        g.a aVar2 = c.f.f592e;
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_haptics, e.g.C(e.h.n(aVar2)), new e1(mainActivity2, e.h.o(Integer.valueOf(R.string.hap_off), Integer.valueOf(R.string.hap_light), Integer.valueOf(R.string.hap_medium), Integer.valueOf(R.string.hap_strong)), 1), new C0014h(15), new C0026n(i13, aVar2));
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_list);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_interval, e.h.o(1000, 2000, 3000, 5000, 10000), new C0010f(mainActivity2, i15), new Y0(c0048y2, 11), new Y0(c0048y2, 12));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_font, e.h.o(8, 10, 11, 12, 13, 14, 16, 18, 20, 24), new C0014h(17), new Y0(c0048y2, 14), new Y0(c0048y2, 15));
                                                        final Y0 y0 = new Y0(c0048y2, 6);
                                                        Switch r8 = new Switch(mainActivity2);
                                                        r8.setText(R.string.view_table);
                                                        r8.setTextSize(16.0f);
                                                        r8.setTextColor(r1.f464n);
                                                        r8.setMinHeight(i22);
                                                        r8.setChecked(c0048y2.e());
                                                        r8.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y0.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r8);
                                                        final Y0 y1 = new Y0(c0048y2, 13);
                                                        Switch r9 = new Switch(mainActivity2);
                                                        r9.setText(R.string.s_kernel);
                                                        r9.setTextSize(16.0f);
                                                        r9.setTextColor(r1.f464n);
                                                        r9.setMinHeight(i22);
                                                        r9.setChecked(c0048y2.c());
                                                        r9.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y1.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r9);
                                                        final Y0 y2 = new Y0(c0048y2, 16);
                                                        Switch r10 = new Switch(mainActivity2);
                                                        r10.setText(R.string.s_labels);
                                                        r10.setTextSize(16.0f);
                                                        r10.setTextColor(r1.f464n);
                                                        r10.setMinHeight(i22);
                                                        j.f[] fVarArr = C0048y0.x;
                                                        r10.setChecked(c0048y2.f.b(fVarArr[4]).booleanValue());
                                                        r10.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y2.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r10);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.overlay);
                                                        final List listO2 = e.h.o(Integer.valueOf(R.string.p_cpu), Integer.valueOf(R.string.p_temp), Integer.valueOf(R.string.p_cores), Integer.valueOf(R.string.p_ram), Integer.valueOf(R.string.p_gpu), Integer.valueOf(R.string.p_bat));
                                                        final List listO3 = e.h.o(1, 2, 4, 8, 16, 32);
                                                        final Y0 y3 = new Y0(c0048y2, 17);
                                                        final Y0 y4 = new Y0(c0048y2, 18);
                                                        final TextView textView3 = new TextView(mainActivity2);
                                                        textView3.setTextSize(16.0f);
                                                        textView3.setMinHeight(i22);
                                                        textView3.setGravity(16);
                                                        textView3.setTextColor(r1.f464n);
                                                        L.B(listO3, textView3, mainActivity2, y3, listO2);
                                                        textView3.setOnClickListener(new View.OnClickListener() { // from class: b.a1
                                                            @Override // android.view.View.OnClickListener
                                                            public final void onClick(View view4) {
                                                                final Y0 y5;
                                                                final List list = listO3;
                                                                int size = list.size();
                                                                boolean[] zArr = new boolean[size];
                                                                int i24 = 0;
                                                                while (true) {
                                                                    y5 = y3;
                                                                    if (i24 >= size) {
                                                                        break;
                                                                    }
                                                                    zArr[i24] = (((Number) y5.a()).intValue() & ((Number) list.get(i24)).intValue()) != 0;
                                                                    i24++;
                                                                }
                                                                final MainActivity mainActivity3 = mainActivity2;
                                                                AlertDialog.Builder title = new AlertDialog.Builder(mainActivity3).setTitle(R.string.s_overlay_parts);
                                                                final List list2 = listO2;
                                                                ArrayList arrayList3 = new ArrayList(e.i.r(list2, 10));
                                                                Iterator it = list2.iterator();
                                                                while (it.hasNext()) {
                                                                    arrayList3.add(mainActivity3.getString(((Number) it.next()).intValue()));
                                                                }
                                                                CharSequence[] charSequenceArr = (CharSequence[]) arrayList3.toArray(new String[0]);
                                                                final Y0 y6 = y4;
                                                                final TextView textView4 = textView3;
                                                                AlertDialog alertDialogShow = title.setMultiChoiceItems(charSequenceArr, zArr, new DialogInterface.OnMultiChoiceClickListener() { // from class: b.c1
                                                                    @Override // android.content.DialogInterface.OnMultiChoiceClickListener
                                                                    public final void onClick(DialogInterface dialogInterface, int i25, boolean z) {
                                                                        int iIntValue;
                                                                        Y0 y7 = y5;
                                                                        List list3 = list;
                                                                        if (z) {
                                                                            iIntValue = ((Number) list3.get(i25)).intValue() | ((Number) y7.a()).intValue();
                                                                        } else {
                                                                            iIntValue = (~((Number) list3.get(i25)).intValue()) & ((Number) y7.a()).intValue();
                                                                        }
                                                                        y6.b(Integer.valueOf(iIntValue));
                                                                        TextView textView5 = textView4;
                                                                        List list4 = list2;
                                                                        MainActivity mainActivity4 = mainActivity3;
                                                                        L.B(list3, textView5, mainActivity4, y7, list4);
                                                                        mainActivity4.d();
                                                                        Context context = W0.f183a;
                                                                        W0.e();
                                                                    }
                                                                }).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                                int i25 = r1.f453a;
                                                                j.d.b(alertDialogShow);
                                                                r1.d(alertDialogShow);
                                                            }
                                                        });
                                                        linearLayout.addView(textView3);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top, e.h.o(0, 1, 3, 5, 8, 10), new C0014h(18), new Y0(c0048y2, 19), new Y0(c0048y2, 20));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top_by, e.h.o(0, 1), new C0010f(mainActivity2, 8), new Y0(c0048y2, 0), new Y0(c0048y2, 1));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_size, e.h.o(70, 85, 100, 115, 130, 150), new C0014h(14), new Y0(c0048y2, 2), new Y0(c0048y2, 3));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_width, e.h.o(150, 184, 230), new C0010f(mainActivity2, 9), new Y0(c0048y2, 4), new Y0(c0048y2, 5));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_alpha, e.h.o(100, 85, 70, 50, 30), new C0014h(16), new Y0(c0048y2, 7), new Y0(c0048y2, 8));
                                                        final Y0 y5 = new Y0(c0048y2, 9);
                                                        Switch r2 = new Switch(mainActivity2);
                                                        r2.setText(R.string.s_overlay_lock);
                                                        r2.setTextSize(16.0f);
                                                        r2.setTextColor(r1.f464n);
                                                        r2.setMinHeight(i22);
                                                        r2.setChecked(c0048y2.u.b(fVarArr[19]).booleanValue());
                                                        r2.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y5.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r2);
                                                        final Y0 y6 = new Y0(c0048y2, 10);
                                                        Switch r3 = new Switch(mainActivity2);
                                                        r3.setText(R.string.s_overlay_through);
                                                        r3.setTextSize(16.0f);
                                                        r3.setTextColor(r1.f464n);
                                                        r3.setMinHeight(i22);
                                                        r3.setChecked(c0048y2.f540p.b(fVarArr[14]).booleanValue());
                                                        r3.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y6.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r3);
                                                        AlertDialog.Builder title = new AlertDialog.Builder(mainActivity2).setTitle(R.string.settings);
                                                        ScrollView scrollView = new ScrollView(mainActivity2);
                                                        scrollView.addView(linearLayout);
                                                        AlertDialog alertDialogShow = title.setView(scrollView).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow);
                                                        r1.d(alertDialogShow);
                                                        lVar.f678b = alertDialogShow;
                                                    } else if (itemId == R.id.about) {
                                                        String str4 = mainActivity2.getPackageManager().getPackageInfo(mainActivity2.getPackageName(), 0).versionName;
                                                        TextView textView4 = new TextView(mainActivity2);
                                                        textView4.setText(Html.fromHtml(mainActivity2.getString(R.string.about_text, str4), 0));
                                                        textView4.setMovementMethod(LinkMovementMethod.getInstance());
                                                        int i24 = r1.f453a;
                                                        textView4.setLinkTextColor(r1.f453a);
                                                        textView4.setTextColor(r1.f465o);
                                                        textView4.setPadding(mainActivity2.j(24.0f), mainActivity2.j(8.0f), mainActivity2.j(24.0f), 0);
                                                        textView4.setTextSize(15.0f);
                                                        AlertDialog alertDialogShow2 = new AlertDialog.Builder(mainActivity2).setTitle(R.string.app_name).setView(textView4).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow2);
                                                        r1.d(alertDialogShow2);
                                                    }
                                                    return true;
                                                }
                                                j.d.e(mainActivity2, "a");
                                                float f7 = mainActivity2.getResources().getDisplayMetrics().density;
                                                LinearLayout linearLayout2 = new LinearLayout(mainActivity2);
                                                linearLayout2.setOrientation(1);
                                                int i25 = (int) (22.0f * f7);
                                                linearLayout2.setPadding(i25, i25, i25, (int) (8.0f * f7));
                                                TextView textView5 = new TextView(mainActivity2);
                                                textView5.setText(R.string.dev_title);
                                                textView5.setTextSize(20.0f);
                                                int i26 = r1.f453a;
                                                textView5.setTypeface(r1.C);
                                                textView5.setTextColor(r1.f464n);
                                                linearLayout2.addView(textView5);
                                                TextView textView6 = new TextView(mainActivity2);
                                                textView6.setText(R.string.dev_hint);
                                                textView6.setTextSize(12.0f);
                                                textView6.setTextColor(r1.f466p);
                                                textView6.setPadding(0, (int) (2.0f * f7), 0, (int) (4.0f * f7));
                                                linearLayout2.addView(textView6);
                                                LinearLayout linearLayout3 = new LinearLayout(mainActivity2);
                                                linearLayout3.setOrientation(1);
                                                TextView textView7 = new TextView(mainActivity2);
                                                textView7.setText(R.string.ch_collecting);
                                                textView7.setTextSize(13.0f);
                                                textView7.setTextColor(r1.f465o);
                                                int i27 = (int) (12.0f * f7);
                                                textView7.setPadding(0, i27, 0, i27);
                                                linearLayout3.addView(textView7);
                                                linearLayout2.addView(linearLayout3);
                                                j.l lVar2 = new j.l(0);
                                                lVar2.f678b = e.o.f629a;
                                                AlertDialog.Builder builder = new AlertDialog.Builder(mainActivity2);
                                                ScrollView scrollView2 = new ScrollView(mainActivity2);
                                                scrollView2.addView(linearLayout2);
                                                AlertDialog alertDialogCreate = builder.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.copy_all, (DialogInterface.OnClickListener) null).create();
                                                alertDialogCreate.show();
                                                r1.d(alertDialogCreate);
                                                alertDialogCreate.getButton(-3).setOnClickListener(new ViewOnClickListenerC0030p(lVar2, mainActivity2, i17));
                                                Context context = W0.f183a;
                                                W0.b(new C0032q(mainActivity2, W0.f191j, alertDialogCreate, lVar2, linearLayout3, f7), "getprop | grep -F -e '" + e.g.v(A.f0a, "]' -e '", null, null, new C0014h(i16), 30) + "]'; echo @; cat /proc/version 2>/dev/null; echo @; cat /proc/cpuinfo 2>/dev/null; echo @; grep -sH '' /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_max_freq /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_min_freq /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; echo @; getenforce 2>/dev/null; echo @; grep -sH '' /sys/class/power_supply/battery/charge_full /sys/class/power_supply/battery/charge_full_design /sys/class/power_supply/battery/cycle_count /sys/class/power_supply/bms/charge_full /sys/class/power_supply/bms/charge_full_design; echo @; grep -sH '' /sys/class/thermal/thermal_zone*/type /sys/class/thermal/thermal_zone*/temp; echo @; ls /sys/block 2>/dev/null; echo @; cat /sys/block/zram0/comp_algorithm /sys/block/zram0/disksize 2>/dev/null");
                                            }
                                            return true;
                                        }
                                    });
                                    popupMenu.show();
                                    return;
                                default:
                                    int i13 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                            }
                        }
                    });
                    textView.setOnLongClickListener(new View.OnLongClickListener() { // from class: b.c0
                        @Override // android.view.View.OnLongClickListener
                        public final boolean onLongClick(View view2) {
                            int i8 = MainActivity.K;
                            p1.f425b.getClass();
                            this.f230a.r(p1.SYSTEM);
                            return true;
                        }
                    });
                    final int i8 = 2;
                    findViewById(R.id.btnSearch).setOnClickListener(new View.OnClickListener(this) { // from class: b.a0

                        /* JADX INFO: renamed from: b, reason: collision with root package name */
                        public final /* synthetic */ MainActivity f210b;

                        {
                            this.f210b = this;
                        }

                        /* JADX WARN: Multi-variable type inference failed */
                        /* JADX WARN: Type inference fix 'apply assigned field type' failed
                        java.lang.UnsupportedOperationException: ArgType.getObject(), call class: class jadx.core.dex.instructions.args.ArgType$UnknownArg
                        	at jadx.core.dex.instructions.args.ArgType.getObject(ArgType.java:596)
                        	at jadx.core.dex.attributes.nodes.ClassTypeVarsAttr.getTypeVarsMapFor(ClassTypeVarsAttr.java:35)
                        	at jadx.core.dex.nodes.utils.TypeUtils.replaceClassGenerics(TypeUtils.java:177)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.insertExplicitUseCast(FixTypesVisitor.java:397)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.tryFieldTypeWithNewCasts(FixTypesVisitor.java:359)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.applyFieldType(FixTypesVisitor.java:309)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.visit(FixTypesVisitor.java:94)
                         */
                        @Override // android.view.View.OnClickListener
                        public final void onClick(View view2) {
                            Object[] objArr = 0;
                            final MainActivity mainActivity = this.f210b;
                            switch (i8) {
                                case 0:
                                    int i9 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                                case 1:
                                    int i10 = MainActivity.K;
                                    g.a aVar = p1.f430h;
                                    C0048y0 c0048y0 = mainActivity.f633a;
                                    if (c0048y0 != null) {
                                        mainActivity.r((p1) aVar.get((c0048y0.g().ordinal() + 1) % aVar.a()));
                                        return;
                                    } else {
                                        j.d.g("prefs");
                                        throw null;
                                    }
                                case 2:
                                    View view3 = mainActivity.f640i;
                                    if (view3 != null) {
                                        mainActivity.p(view3.getVisibility() != 0);
                                        return;
                                    } else {
                                        j.d.g("searchBox");
                                        throw null;
                                    }
                                case 3:
                                    int i11 = MainActivity.K;
                                    mainActivity.p(false);
                                    return;
                                case 4:
                                    mainActivity.D = !mainActivity.D;
                                    mainActivity.t();
                                    if (mainActivity.D) {
                                        return;
                                    }
                                    mainActivity.n(false);
                                    return;
                                case 5:
                                    int i12 = MainActivity.K;
                                    if (OverlayService.f649h != null) {
                                        j.d.e(mainActivity, "ctx");
                                        mainActivity.stopService(new Intent(mainActivity, (Class<?>) OverlayService.class));
                                    } else {
                                        mainActivity.q();
                                    }
                                    ImageButton imageButton = mainActivity.f639h;
                                    if (imageButton != null) {
                                        imageButton.postDelayed(new RunnableC0009e0(objArr == true ? 1 : 0, mainActivity), 300L);
                                        return;
                                    } else {
                                        j.d.g("btnOverlay");
                                        throw null;
                                    }
                                case 6:
                                    int i13 = MainActivity.K;
                                    j.d.b(view2);
                                    mainActivity.getClass();
                                    PopupMenu popupMenu = new PopupMenu(mainActivity, view2, 8388613);
                                    popupMenu.getMenuInflater().inflate(R.menu.main, popupMenu.getMenu());
                                    Q q2 = RecordService.k;
                                    if (q2 != null) {
                                        MenuItem menuItemFindItem = popupMenu.getMenu().findItem(R.id.record_stop);
                                        menuItemFindItem.setVisible(true);
                                        menuItemFindItem.setTitle(mainActivity.getString(R.string.rec_stop_named, (String) q2.f159c));
                                    }
                                    popupMenu.setOnMenuItemClickListener(new PopupMenu.OnMenuItemClickListener() { // from class: b.h0
                                        @Override // android.widget.PopupMenu.OnMenuItemClickListener
                                        public final boolean onMenuItemClick(MenuItem menuItem) {
                                            int i14 = 5;
                                            int i15 = 20;
                                            int i16 = 10;
                                            int i17 = 4;
                                            int i18 = 0;
                                            int i19 = MainActivity.K;
                                            int itemId = menuItem.getItemId();
                                            final MainActivity mainActivity2 = mainActivity;
                                            if (itemId == R.id.root) {
                                                mainActivity2.o();
                                            } else {
                                                if (itemId != R.id.device) {
                                                    if (itemId == R.id.copy_summary) {
                                                        i1 i1Var = W0.f191j;
                                                        if (i1Var != null) {
                                                            String string2 = mainActivity2.getString(R.string.app_name);
                                                            j.d.d(string2, "getString(...)");
                                                            C0048y0 c0048y1 = mainActivity2.f633a;
                                                            if (c0048y1 == null) {
                                                                j.d.g("prefs");
                                                                throw null;
                                                            }
                                                            final boolean zC = c0048y1.c();
                                                            StringBuilder sb = new StringBuilder("DroidTop · ");
                                                            Locale locale = Locale.ROOT;
                                                            sb.append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", locale).format(new Date()));
                                                            sb.append(" · ");
                                                            sb.append(Build.MODEL);
                                                            sb.append('\n');
                                                            float f = i1Var.f309c;
                                                            String str = "—";
                                                            String strConcat = Float.isNaN(f) ? "—" : L.s(f).concat("%");
                                                            float f2 = i1Var.f316l;
                                                            if (!Float.isNaN(f2)) {
                                                                Object[] objArrCopyOf = Arrays.copyOf(new Object[]{Float.valueOf(f2)}, 1);
                                                                str = String.format(locale, "%.0f°C", Arrays.copyOf(objArrCopyOf, objArrCopyOf.length));
                                                            }
                                                            String str2 = str;
                                                            ArrayList arrayList = i1Var.f308b;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cpu, strConcat, str2, Integer.valueOf(arrayList.size())));
                                                            sb.append('\n');
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cores, e.g.v(arrayList, " ", null, null, new C0014h(i15), 30)));
                                                            sb.append('\n');
                                                            long j2 = i1Var.f310d;
                                                            long j3 = j2 - i1Var.f311e;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_mem, L.N(mainActivity2, j3), L.N(mainActivity2, j2), L.s((j3 * 100.0f) / d.f.d(j2, 1L))));
                                                            long j4 = i1Var.f312g;
                                                            if (j4 > 0) {
                                                                sb.append(" · ");
                                                                sb.append(L.Q(mainActivity2, R.string.sum_swap, L.N(mainActivity2, j4 - i1Var.f313h), L.N(mainActivity2, j4)));
                                                            }
                                                            sb.append('\n');
                                                            C c2 = i1Var.f318n;
                                                            if (c2 != null) {
                                                                float f3 = c2.f25a;
                                                                Float fValueOf = Float.valueOf(f3);
                                                                if (Float.isNaN(f3)) {
                                                                    fValueOf = null;
                                                                }
                                                                String strConcat2 = fValueOf != null ? L.s(fValueOf.floatValue()).concat("%") : null;
                                                                int i110 = c2.f26b;
                                                                Integer numValueOf = Integer.valueOf(i110);
                                                                if (i110 <= 0) {
                                                                    numValueOf = null;
                                                                }
                                                                String str3 = numValueOf != null ? numValueOf.intValue() + " MHz" : null;
                                                                float f4 = c2.f29e;
                                                                Float fValueOf2 = Float.valueOf(f4);
                                                                if (Float.isNaN(f4)) {
                                                                    fValueOf2 = null;
                                                                }
                                                                ArrayList arrayListP = e.h.p(c2.f28d, strConcat2, str3, fValueOf2 != null ? L.P(fValueOf2.floatValue()) : null);
                                                                sb.append("GPU: ");
                                                                sb.append(e.g.v(arrayListP, " · ", null, null, null, 62));
                                                                sb.append('\n');
                                                            }
                                                            C0008e c0008e = i1Var.f319o;
                                                            if (c0008e != null) {
                                                                Integer numValueOf2 = Integer.valueOf(c0008e.f245a);
                                                                float f5 = c0008e.f;
                                                                sb.append(L.Q(mainActivity2, R.string.sum_battery, numValueOf2, f5 < 10.0f ? L.f("%.2f W", Float.valueOf(f5)) : L.f("%.1f W", Float.valueOf(f5)), L.Q(mainActivity2, c0008e.f246b ? R.string.b_charging : R.string.b_discharging, new Object[0]), L.P(c0008e.f250g)));
                                                                sb.append('\n');
                                                            }
                                                            float[] fArr = i1Var.f314i;
                                                            if (fArr != null) {
                                                                sb.append(L.Q(mainActivity2, R.string.sum_load, L.f("%.2f", Float.valueOf(fArr[0])), L.f("%.2f", Float.valueOf(fArr[1])), L.f("%.2f", Float.valueOf(fArr[2]))));
                                                                sb.append(" · ");
                                                            }
                                                            ArrayList arrayList2 = i1Var.k;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_tasks, Integer.valueOf(arrayList2.size()), Integer.valueOf(i1Var.f321q)));
                                                            sb.append('\n');
                                                            List<C0050z0> listO = n.e.o(n.e.n(new n.i(new C0044w0((n.d) new C0025m0(arrayList2), true, new i.l() { // from class: b.m1
                                                                @Override // i.l
                                                                public final Object b(Object obj) {
                                                                    C0050z0 c0050z0 = (C0050z0) obj;
                                                                    j.d.e(c0050z0, "it");
                                                                    return Boolean.valueOf(zC || !c0050z0.a());
                                                                }
                                                            }), new C0049z(15), 0), 10));
                                                            if (!listO.isEmpty()) {
                                                                sb.append('\n');
                                                                sb.append(L.Q(mainActivity2, R.string.sum_top, Integer.valueOf(listO.size())));
                                                                sb.append('\n');
                                                                for (C0050z0 c0050z0 : listO) {
                                                                    sb.append(String.format(Locale.ROOT, "%7d  %6s%%  %6s  %s", Arrays.copyOf(new Object[]{Integer.valueOf(c0050z0.f544a), L.s(c0050z0.f558q), L.M(c0050z0.k), c0050z0.f555n}, 4)));
                                                                    sb.append('\n');
                                                                }
                                                            }
                                                            String string3 = sb.toString();
                                                            j.d.d(string3, "toString(...)");
                                                            String string4 = o.g.T(string3).toString();
                                                            j.d.e(string4, "text");
                                                            ((ClipboardManager) mainActivity2.getSystemService(ClipboardManager.class)).setPrimaryClip(ClipData.newPlainText(string2, string4));
                                                            if (Build.VERSION.SDK_INT < 33) {
                                                                Toast.makeText(mainActivity2, R.string.copied, 0).show();
                                                            }
                                                        }
                                                    } else if (itemId == R.id.record_stop) {
                                                        Q q3 = RecordService.k;
                                                        j.d.e(mainActivity2, "ctx");
                                                        mainActivity2.startService(new Intent(mainActivity2, (Class<?>) RecordService.class).setAction("stop"));
                                                    } else if (itemId == R.id.settings) {
                                                        C0048y0 c0048y2 = mainActivity2.f633a;
                                                        if (c0048y2 == null) {
                                                            j.d.g("prefs");
                                                            throw null;
                                                        }
                                                        float f6 = mainActivity2.getResources().getDisplayMetrics().density;
                                                        LinearLayout linearLayout = new LinearLayout(mainActivity2);
                                                        linearLayout.setOrientation(1);
                                                        int i20 = (int) (20 * f6);
                                                        int i21 = (int) (8 * f6);
                                                        linearLayout.setPadding(i20, i21, i20, i21);
                                                        j.l lVar = new j.l(0);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_appearance);
                                                        TextView textView2 = new TextView(mainActivity2);
                                                        textView2.setText(mainActivity2.getString(R.string.s_theme) + ": " + mainActivity2.getString(c0048y2.g().f431a));
                                                        textView2.setTextSize(16.0f);
                                                        int i22 = (int) (((float) 48) * f6);
                                                        textView2.setMinHeight(i22);
                                                        textView2.setGravity(16);
                                                        int i23 = r1.f453a;
                                                        textView2.setTextColor(r1.f464n);
                                                        textView2.setOnClickListener(new ViewOnClickListenerC0030p(lVar, mainActivity2, 1));
                                                        linearLayout.addView(textView2);
                                                        g.a aVar2 = c.f.f592e;
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_haptics, e.g.C(e.h.n(aVar2)), new e1(mainActivity2, e.h.o(Integer.valueOf(R.string.hap_off), Integer.valueOf(R.string.hap_light), Integer.valueOf(R.string.hap_medium), Integer.valueOf(R.string.hap_strong)), 1), new C0014h(15), new C0026n(i14, aVar2));
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_list);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_interval, e.h.o(1000, 2000, 3000, 5000, 10000), new C0010f(mainActivity2, i16), new Y0(c0048y2, 11), new Y0(c0048y2, 12));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_font, e.h.o(8, 10, 11, 12, 13, 14, 16, 18, 20, 24), new C0014h(17), new Y0(c0048y2, 14), new Y0(c0048y2, 15));
                                                        final i.l y0 = new Y0(c0048y2, 6);
                                                        Switch r8 = new Switch(mainActivity2);
                                                        r8.setText(R.string.view_table);
                                                        r8.setTextSize(16.0f);
                                                        r8.setTextColor(r1.f464n);
                                                        r8.setMinHeight(i22);
                                                        r8.setChecked(c0048y2.e());
                                                        r8.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y0.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r8);
                                                        final i.l y1 = new Y0(c0048y2, 13);
                                                        Switch r9 = new Switch(mainActivity2);
                                                        r9.setText(R.string.s_kernel);
                                                        r9.setTextSize(16.0f);
                                                        r9.setTextColor(r1.f464n);
                                                        r9.setMinHeight(i22);
                                                        r9.setChecked(c0048y2.c());
                                                        r9.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y1.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r9);
                                                        final i.l y2 = new Y0(c0048y2, 16);
                                                        Switch r10 = new Switch(mainActivity2);
                                                        r10.setText(R.string.s_labels);
                                                        r10.setTextSize(16.0f);
                                                        r10.setTextColor(r1.f464n);
                                                        r10.setMinHeight(i22);
                                                        j.f[] fVarArr = C0048y0.x;
                                                        r10.setChecked(c0048y2.f.b(fVarArr[4]).booleanValue());
                                                        r10.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y2.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r10);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.overlay);
                                                        final List listO2 = e.h.o(Integer.valueOf(R.string.p_cpu), Integer.valueOf(R.string.p_temp), Integer.valueOf(R.string.p_cores), Integer.valueOf(R.string.p_ram), Integer.valueOf(R.string.p_gpu), Integer.valueOf(R.string.p_bat));
                                                        final List listO3 = e.h.o(1, 2, 4, 8, 16, 32);
                                                        final Y0 y3 = new Y0(c0048y2, 17);
                                                        final Y0 y4 = new Y0(c0048y2, 18);
                                                        final TextView textView3 = new TextView(mainActivity2);
                                                        textView3.setTextSize(16.0f);
                                                        textView3.setMinHeight(i22);
                                                        textView3.setGravity(16);
                                                        textView3.setTextColor(r1.f464n);
                                                        L.B(listO3, textView3, mainActivity2, y3, listO2);
                                                        textView3.setOnClickListener(new View.OnClickListener() { // from class: b.a1
                                                            @Override // android.view.View.OnClickListener
                                                            public final void onClick(View view4) {
                                                                final Y0 y5;
                                                                final List list = listO3;
                                                                int size = list.size();
                                                                boolean[] zArr = new boolean[size];
                                                                int i24 = 0;
                                                                while (true) {
                                                                    y5 = y3;
                                                                    if (i24 >= size) {
                                                                        break;
                                                                    }
                                                                    zArr[i24] = (((Number) y5.a()).intValue() & ((Number) list.get(i24)).intValue()) != 0;
                                                                    i24++;
                                                                }
                                                                final MainActivity mainActivity3 = mainActivity2;
                                                                AlertDialog.Builder title = new AlertDialog.Builder(mainActivity3).setTitle(R.string.s_overlay_parts);
                                                                final List list2 = listO2;
                                                                ArrayList arrayList3 = new ArrayList(e.i.r(list2, 10));
                                                                Iterator it = list2.iterator();
                                                                while (it.hasNext()) {
                                                                    arrayList3.add(mainActivity3.getString(((Number) it.next()).intValue()));
                                                                }
                                                                CharSequence[] charSequenceArr = (CharSequence[]) arrayList3.toArray(new String[0]);
                                                                final Y0 y6 = y4;
                                                                final TextView textView4 = textView3;
                                                                AlertDialog alertDialogShow = title.setMultiChoiceItems(charSequenceArr, zArr, new DialogInterface.OnMultiChoiceClickListener() { // from class: b.c1
                                                                    @Override // android.content.DialogInterface.OnMultiChoiceClickListener
                                                                    public final void onClick(DialogInterface dialogInterface, int i25, boolean z) {
                                                                        int iIntValue;
                                                                        Y0 y7 = y5;
                                                                        List list3 = list;
                                                                        if (z) {
                                                                            iIntValue = ((Number) list3.get(i25)).intValue() | ((Number) y7.a()).intValue();
                                                                        } else {
                                                                            iIntValue = (~((Number) list3.get(i25)).intValue()) & ((Number) y7.a()).intValue();
                                                                        }
                                                                        y6.b(Integer.valueOf(iIntValue));
                                                                        TextView textView5 = textView4;
                                                                        List list4 = list2;
                                                                        MainActivity mainActivity4 = mainActivity3;
                                                                        L.B(list3, textView5, mainActivity4, y7, list4);
                                                                        mainActivity4.d();
                                                                        Context context = W0.f183a;
                                                                        W0.e();
                                                                    }
                                                                }).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                                int i25 = r1.f453a;
                                                                j.d.b(alertDialogShow);
                                                                r1.d(alertDialogShow);
                                                            }
                                                        });
                                                        linearLayout.addView(textView3);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top, e.h.o(0, 1, 3, 5, 8, 10), new C0014h(18), new Y0(c0048y2, 19), new Y0(c0048y2, 20));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top_by, e.h.o(0, 1), new C0010f(mainActivity2, 8), new Y0(c0048y2, 0), new Y0(c0048y2, 1));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_size, e.h.o(70, 85, 100, 115, 130, 150), new C0014h(14), new Y0(c0048y2, 2), new Y0(c0048y2, 3));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_width, e.h.o(150, 184, 230), new C0010f(mainActivity2, 9), new Y0(c0048y2, 4), new Y0(c0048y2, 5));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_alpha, e.h.o(100, 85, 70, 50, 30), new C0014h(16), new Y0(c0048y2, 7), new Y0(c0048y2, 8));
                                                        final i.l y5 = new Y0(c0048y2, 9);
                                                        Switch r2 = new Switch(mainActivity2);
                                                        r2.setText(R.string.s_overlay_lock);
                                                        r2.setTextSize(16.0f);
                                                        r2.setTextColor(r1.f464n);
                                                        r2.setMinHeight(i22);
                                                        r2.setChecked(c0048y2.u.b(fVarArr[19]).booleanValue());
                                                        r2.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y5.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r2);
                                                        final i.l y6 = new Y0(c0048y2, 10);
                                                        Switch r3 = new Switch(mainActivity2);
                                                        r3.setText(R.string.s_overlay_through);
                                                        r3.setTextSize(16.0f);
                                                        r3.setTextColor(r1.f464n);
                                                        r3.setMinHeight(i22);
                                                        r3.setChecked(c0048y2.f540p.b(fVarArr[14]).booleanValue());
                                                        r3.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y6.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r3);
                                                        AlertDialog.Builder title = new AlertDialog.Builder(mainActivity2).setTitle(R.string.settings);
                                                        ScrollView scrollView = new ScrollView(mainActivity2);
                                                        scrollView.addView(linearLayout);
                                                        AlertDialog alertDialogShow = title.setView(scrollView).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow);
                                                        r1.d(alertDialogShow);
                                                        lVar.f678b = alertDialogShow;
                                                    } else if (itemId == R.id.about) {
                                                        String str4 = mainActivity2.getPackageManager().getPackageInfo(mainActivity2.getPackageName(), 0).versionName;
                                                        TextView textView4 = new TextView(mainActivity2);
                                                        textView4.setText(Html.fromHtml(mainActivity2.getString(R.string.about_text, str4), 0));
                                                        textView4.setMovementMethod(LinkMovementMethod.getInstance());
                                                        int i24 = r1.f453a;
                                                        textView4.setLinkTextColor(r1.f453a);
                                                        textView4.setTextColor(r1.f465o);
                                                        textView4.setPadding(mainActivity2.j(24.0f), mainActivity2.j(8.0f), mainActivity2.j(24.0f), 0);
                                                        textView4.setTextSize(15.0f);
                                                        AlertDialog alertDialogShow2 = new AlertDialog.Builder(mainActivity2).setTitle(R.string.app_name).setView(textView4).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow2);
                                                        r1.d(alertDialogShow2);
                                                    }
                                                    return true;
                                                }
                                                j.d.e(mainActivity2, "a");
                                                float f7 = mainActivity2.getResources().getDisplayMetrics().density;
                                                LinearLayout linearLayout2 = new LinearLayout(mainActivity2);
                                                linearLayout2.setOrientation(1);
                                                int i25 = (int) (22.0f * f7);
                                                linearLayout2.setPadding(i25, i25, i25, (int) (8.0f * f7));
                                                TextView textView5 = new TextView(mainActivity2);
                                                textView5.setText(R.string.dev_title);
                                                textView5.setTextSize(20.0f);
                                                int i26 = r1.f453a;
                                                textView5.setTypeface(r1.C);
                                                textView5.setTextColor(r1.f464n);
                                                linearLayout2.addView(textView5);
                                                TextView textView6 = new TextView(mainActivity2);
                                                textView6.setText(R.string.dev_hint);
                                                textView6.setTextSize(12.0f);
                                                textView6.setTextColor(r1.f466p);
                                                textView6.setPadding(0, (int) (2.0f * f7), 0, (int) (4.0f * f7));
                                                linearLayout2.addView(textView6);
                                                LinearLayout linearLayout3 = new LinearLayout(mainActivity2);
                                                linearLayout3.setOrientation(1);
                                                TextView textView7 = new TextView(mainActivity2);
                                                textView7.setText(R.string.ch_collecting);
                                                textView7.setTextSize(13.0f);
                                                textView7.setTextColor(r1.f465o);
                                                int i27 = (int) (12.0f * f7);
                                                textView7.setPadding(0, i27, 0, i27);
                                                linearLayout3.addView(textView7);
                                                linearLayout2.addView(linearLayout3);
                                                j.l lVar2 = new j.l(0);
                                                lVar2.f678b = e.o.f629a;
                                                AlertDialog.Builder builder = new AlertDialog.Builder(mainActivity2);
                                                ScrollView scrollView2 = new ScrollView(mainActivity2);
                                                scrollView2.addView(linearLayout2);
                                                AlertDialog alertDialogCreate = builder.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.copy_all, (DialogInterface.OnClickListener) null).create();
                                                alertDialogCreate.show();
                                                r1.d(alertDialogCreate);
                                                alertDialogCreate.getButton(-3).setOnClickListener(new ViewOnClickListenerC0030p(lVar2, mainActivity2, i18));
                                                Context context = W0.f183a;
                                                W0.b(new C0032q(mainActivity2, W0.f191j, alertDialogCreate, lVar2, linearLayout3, f7), "getprop | grep -F -e '" + e.g.v(A.f0a, "]' -e '", null, null, new C0014h(i17), 30) + "]'; echo @; cat /proc/version 2>/dev/null; echo @; cat /proc/cpuinfo 2>/dev/null; echo @; grep -sH '' /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_max_freq /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_min_freq /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; echo @; getenforce 2>/dev/null; echo @; grep -sH '' /sys/class/power_supply/battery/charge_full /sys/class/power_supply/battery/charge_full_design /sys/class/power_supply/battery/cycle_count /sys/class/power_supply/bms/charge_full /sys/class/power_supply/bms/charge_full_design; echo @; grep -sH '' /sys/class/thermal/thermal_zone*/type /sys/class/thermal/thermal_zone*/temp; echo @; ls /sys/block 2>/dev/null; echo @; cat /sys/block/zram0/comp_algorithm /sys/block/zram0/disksize 2>/dev/null");
                                            }
                                            return true;
                                        }
                                    });
                                    popupMenu.show();
                                    return;
                                default:
                                    int i14 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                            }
                        }
                    });
                    findViewById(R.id.btnSearchClose).setOnClickListener(new View.OnClickListener(this) { // from class: b.a0

                        /* JADX INFO: renamed from: b, reason: collision with root package name */
                        public final /* synthetic */ MainActivity f210b;

                        {
                            this.f210b = this;
                        }

                        /* JADX WARN: Multi-variable type inference failed */
                        /* JADX WARN: Type inference fix 'apply assigned field type' failed
                        java.lang.UnsupportedOperationException: ArgType.getObject(), call class: class jadx.core.dex.instructions.args.ArgType$UnknownArg
                        	at jadx.core.dex.instructions.args.ArgType.getObject(ArgType.java:596)
                        	at jadx.core.dex.attributes.nodes.ClassTypeVarsAttr.getTypeVarsMapFor(ClassTypeVarsAttr.java:35)
                        	at jadx.core.dex.nodes.utils.TypeUtils.replaceClassGenerics(TypeUtils.java:177)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.insertExplicitUseCast(FixTypesVisitor.java:397)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.tryFieldTypeWithNewCasts(FixTypesVisitor.java:359)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.applyFieldType(FixTypesVisitor.java:309)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.visit(FixTypesVisitor.java:94)
                         */
                        @Override // android.view.View.OnClickListener
                        public final void onClick(View view2) {
                            Object[] objArr = 0;
                            final MainActivity mainActivity = this.f210b;
                            switch (i2) {
                                case 0:
                                    int i9 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                                case 1:
                                    int i10 = MainActivity.K;
                                    g.a aVar = p1.f430h;
                                    C0048y0 c0048y0 = mainActivity.f633a;
                                    if (c0048y0 != null) {
                                        mainActivity.r((p1) aVar.get((c0048y0.g().ordinal() + 1) % aVar.a()));
                                        return;
                                    } else {
                                        j.d.g("prefs");
                                        throw null;
                                    }
                                case 2:
                                    View view3 = mainActivity.f640i;
                                    if (view3 != null) {
                                        mainActivity.p(view3.getVisibility() != 0);
                                        return;
                                    } else {
                                        j.d.g("searchBox");
                                        throw null;
                                    }
                                case 3:
                                    int i11 = MainActivity.K;
                                    mainActivity.p(false);
                                    return;
                                case 4:
                                    mainActivity.D = !mainActivity.D;
                                    mainActivity.t();
                                    if (mainActivity.D) {
                                        return;
                                    }
                                    mainActivity.n(false);
                                    return;
                                case 5:
                                    int i12 = MainActivity.K;
                                    if (OverlayService.f649h != null) {
                                        j.d.e(mainActivity, "ctx");
                                        mainActivity.stopService(new Intent(mainActivity, (Class<?>) OverlayService.class));
                                    } else {
                                        mainActivity.q();
                                    }
                                    ImageButton imageButton = mainActivity.f639h;
                                    if (imageButton != null) {
                                        imageButton.postDelayed(new RunnableC0009e0(objArr == true ? 1 : 0, mainActivity), 300L);
                                        return;
                                    } else {
                                        j.d.g("btnOverlay");
                                        throw null;
                                    }
                                case 6:
                                    int i13 = MainActivity.K;
                                    j.d.b(view2);
                                    mainActivity.getClass();
                                    PopupMenu popupMenu = new PopupMenu(mainActivity, view2, 8388613);
                                    popupMenu.getMenuInflater().inflate(R.menu.main, popupMenu.getMenu());
                                    Q q2 = RecordService.k;
                                    if (q2 != null) {
                                        MenuItem menuItemFindItem = popupMenu.getMenu().findItem(R.id.record_stop);
                                        menuItemFindItem.setVisible(true);
                                        menuItemFindItem.setTitle(mainActivity.getString(R.string.rec_stop_named, (String) q2.f159c));
                                    }
                                    popupMenu.setOnMenuItemClickListener(new PopupMenu.OnMenuItemClickListener() { // from class: b.h0
                                        @Override // android.widget.PopupMenu.OnMenuItemClickListener
                                        public final boolean onMenuItemClick(MenuItem menuItem) {
                                            int i14 = 5;
                                            int i15 = 20;
                                            int i16 = 10;
                                            int i17 = 4;
                                            int i18 = 0;
                                            int i19 = MainActivity.K;
                                            int itemId = menuItem.getItemId();
                                            final MainActivity mainActivity2 = mainActivity;
                                            if (itemId == R.id.root) {
                                                mainActivity2.o();
                                            } else {
                                                if (itemId != R.id.device) {
                                                    if (itemId == R.id.copy_summary) {
                                                        i1 i1Var = W0.f191j;
                                                        if (i1Var != null) {
                                                            String string2 = mainActivity2.getString(R.string.app_name);
                                                            j.d.d(string2, "getString(...)");
                                                            C0048y0 c0048y1 = mainActivity2.f633a;
                                                            if (c0048y1 == null) {
                                                                j.d.g("prefs");
                                                                throw null;
                                                            }
                                                            final boolean zC = c0048y1.c();
                                                            StringBuilder sb = new StringBuilder("DroidTop · ");
                                                            Locale locale = Locale.ROOT;
                                                            sb.append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", locale).format(new Date()));
                                                            sb.append(" · ");
                                                            sb.append(Build.MODEL);
                                                            sb.append('\n');
                                                            float f = i1Var.f309c;
                                                            String str = "—";
                                                            String strConcat = Float.isNaN(f) ? "—" : L.s(f).concat("%");
                                                            float f2 = i1Var.f316l;
                                                            if (!Float.isNaN(f2)) {
                                                                Object[] objArrCopyOf = Arrays.copyOf(new Object[]{Float.valueOf(f2)}, 1);
                                                                str = String.format(locale, "%.0f°C", Arrays.copyOf(objArrCopyOf, objArrCopyOf.length));
                                                            }
                                                            String str2 = str;
                                                            ArrayList arrayList = i1Var.f308b;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cpu, strConcat, str2, Integer.valueOf(arrayList.size())));
                                                            sb.append('\n');
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cores, e.g.v(arrayList, " ", null, null, new C0014h(i15), 30)));
                                                            sb.append('\n');
                                                            long j2 = i1Var.f310d;
                                                            long j3 = j2 - i1Var.f311e;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_mem, L.N(mainActivity2, j3), L.N(mainActivity2, j2), L.s((j3 * 100.0f) / d.f.d(j2, 1L))));
                                                            long j4 = i1Var.f312g;
                                                            if (j4 > 0) {
                                                                sb.append(" · ");
                                                                sb.append(L.Q(mainActivity2, R.string.sum_swap, L.N(mainActivity2, j4 - i1Var.f313h), L.N(mainActivity2, j4)));
                                                            }
                                                            sb.append('\n');
                                                            C c2 = i1Var.f318n;
                                                            if (c2 != null) {
                                                                float f3 = c2.f25a;
                                                                Float fValueOf = Float.valueOf(f3);
                                                                if (Float.isNaN(f3)) {
                                                                    fValueOf = null;
                                                                }
                                                                String strConcat2 = fValueOf != null ? L.s(fValueOf.floatValue()).concat("%") : null;
                                                                int i110 = c2.f26b;
                                                                Integer numValueOf = Integer.valueOf(i110);
                                                                if (i110 <= 0) {
                                                                    numValueOf = null;
                                                                }
                                                                String str3 = numValueOf != null ? numValueOf.intValue() + " MHz" : null;
                                                                float f4 = c2.f29e;
                                                                Float fValueOf2 = Float.valueOf(f4);
                                                                if (Float.isNaN(f4)) {
                                                                    fValueOf2 = null;
                                                                }
                                                                ArrayList arrayListP = e.h.p(c2.f28d, strConcat2, str3, fValueOf2 != null ? L.P(fValueOf2.floatValue()) : null);
                                                                sb.append("GPU: ");
                                                                sb.append(e.g.v(arrayListP, " · ", null, null, null, 62));
                                                                sb.append('\n');
                                                            }
                                                            C0008e c0008e = i1Var.f319o;
                                                            if (c0008e != null) {
                                                                Integer numValueOf2 = Integer.valueOf(c0008e.f245a);
                                                                float f5 = c0008e.f;
                                                                sb.append(L.Q(mainActivity2, R.string.sum_battery, numValueOf2, f5 < 10.0f ? L.f("%.2f W", Float.valueOf(f5)) : L.f("%.1f W", Float.valueOf(f5)), L.Q(mainActivity2, c0008e.f246b ? R.string.b_charging : R.string.b_discharging, new Object[0]), L.P(c0008e.f250g)));
                                                                sb.append('\n');
                                                            }
                                                            float[] fArr = i1Var.f314i;
                                                            if (fArr != null) {
                                                                sb.append(L.Q(mainActivity2, R.string.sum_load, L.f("%.2f", Float.valueOf(fArr[0])), L.f("%.2f", Float.valueOf(fArr[1])), L.f("%.2f", Float.valueOf(fArr[2]))));
                                                                sb.append(" · ");
                                                            }
                                                            ArrayList arrayList2 = i1Var.k;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_tasks, Integer.valueOf(arrayList2.size()), Integer.valueOf(i1Var.f321q)));
                                                            sb.append('\n');
                                                            List<C0050z0> listO = n.e.o(n.e.n(new n.i(new C0044w0((n.d) new C0025m0(arrayList2), true, new i.l() { // from class: b.m1
                                                                @Override // i.l
                                                                public final Object b(Object obj) {
                                                                    C0050z0 c0050z0 = (C0050z0) obj;
                                                                    j.d.e(c0050z0, "it");
                                                                    return Boolean.valueOf(zC || !c0050z0.a());
                                                                }
                                                            }), new C0049z(15), 0), 10));
                                                            if (!listO.isEmpty()) {
                                                                sb.append('\n');
                                                                sb.append(L.Q(mainActivity2, R.string.sum_top, Integer.valueOf(listO.size())));
                                                                sb.append('\n');
                                                                for (C0050z0 c0050z0 : listO) {
                                                                    sb.append(String.format(Locale.ROOT, "%7d  %6s%%  %6s  %s", Arrays.copyOf(new Object[]{Integer.valueOf(c0050z0.f544a), L.s(c0050z0.f558q), L.M(c0050z0.k), c0050z0.f555n}, 4)));
                                                                    sb.append('\n');
                                                                }
                                                            }
                                                            String string3 = sb.toString();
                                                            j.d.d(string3, "toString(...)");
                                                            String string4 = o.g.T(string3).toString();
                                                            j.d.e(string4, "text");
                                                            ((ClipboardManager) mainActivity2.getSystemService(ClipboardManager.class)).setPrimaryClip(ClipData.newPlainText(string2, string4));
                                                            if (Build.VERSION.SDK_INT < 33) {
                                                                Toast.makeText(mainActivity2, R.string.copied, 0).show();
                                                            }
                                                        }
                                                    } else if (itemId == R.id.record_stop) {
                                                        Q q3 = RecordService.k;
                                                        j.d.e(mainActivity2, "ctx");
                                                        mainActivity2.startService(new Intent(mainActivity2, (Class<?>) RecordService.class).setAction("stop"));
                                                    } else if (itemId == R.id.settings) {
                                                        C0048y0 c0048y2 = mainActivity2.f633a;
                                                        if (c0048y2 == null) {
                                                            j.d.g("prefs");
                                                            throw null;
                                                        }
                                                        float f6 = mainActivity2.getResources().getDisplayMetrics().density;
                                                        LinearLayout linearLayout = new LinearLayout(mainActivity2);
                                                        linearLayout.setOrientation(1);
                                                        int i20 = (int) (20 * f6);
                                                        int i21 = (int) (8 * f6);
                                                        linearLayout.setPadding(i20, i21, i20, i21);
                                                        j.l lVar = new j.l(0);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_appearance);
                                                        TextView textView2 = new TextView(mainActivity2);
                                                        textView2.setText(mainActivity2.getString(R.string.s_theme) + ": " + mainActivity2.getString(c0048y2.g().f431a));
                                                        textView2.setTextSize(16.0f);
                                                        int i22 = (int) (((float) 48) * f6);
                                                        textView2.setMinHeight(i22);
                                                        textView2.setGravity(16);
                                                        int i23 = r1.f453a;
                                                        textView2.setTextColor(r1.f464n);
                                                        textView2.setOnClickListener(new ViewOnClickListenerC0030p(lVar, mainActivity2, 1));
                                                        linearLayout.addView(textView2);
                                                        g.a aVar2 = c.f.f592e;
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_haptics, e.g.C(e.h.n(aVar2)), new e1(mainActivity2, e.h.o(Integer.valueOf(R.string.hap_off), Integer.valueOf(R.string.hap_light), Integer.valueOf(R.string.hap_medium), Integer.valueOf(R.string.hap_strong)), 1), new C0014h(15), new C0026n(i14, aVar2));
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_list);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_interval, e.h.o(1000, 2000, 3000, 5000, 10000), new C0010f(mainActivity2, i16), new Y0(c0048y2, 11), new Y0(c0048y2, 12));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_font, e.h.o(8, 10, 11, 12, 13, 14, 16, 18, 20, 24), new C0014h(17), new Y0(c0048y2, 14), new Y0(c0048y2, 15));
                                                        final i.l y0 = new Y0(c0048y2, 6);
                                                        Switch r8 = new Switch(mainActivity2);
                                                        r8.setText(R.string.view_table);
                                                        r8.setTextSize(16.0f);
                                                        r8.setTextColor(r1.f464n);
                                                        r8.setMinHeight(i22);
                                                        r8.setChecked(c0048y2.e());
                                                        r8.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y0.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r8);
                                                        final i.l y1 = new Y0(c0048y2, 13);
                                                        Switch r9 = new Switch(mainActivity2);
                                                        r9.setText(R.string.s_kernel);
                                                        r9.setTextSize(16.0f);
                                                        r9.setTextColor(r1.f464n);
                                                        r9.setMinHeight(i22);
                                                        r9.setChecked(c0048y2.c());
                                                        r9.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y1.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r9);
                                                        final i.l y2 = new Y0(c0048y2, 16);
                                                        Switch r10 = new Switch(mainActivity2);
                                                        r10.setText(R.string.s_labels);
                                                        r10.setTextSize(16.0f);
                                                        r10.setTextColor(r1.f464n);
                                                        r10.setMinHeight(i22);
                                                        j.f[] fVarArr = C0048y0.x;
                                                        r10.setChecked(c0048y2.f.b(fVarArr[4]).booleanValue());
                                                        r10.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y2.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r10);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.overlay);
                                                        final List listO2 = e.h.o(Integer.valueOf(R.string.p_cpu), Integer.valueOf(R.string.p_temp), Integer.valueOf(R.string.p_cores), Integer.valueOf(R.string.p_ram), Integer.valueOf(R.string.p_gpu), Integer.valueOf(R.string.p_bat));
                                                        final List listO3 = e.h.o(1, 2, 4, 8, 16, 32);
                                                        final Y0 y3 = new Y0(c0048y2, 17);
                                                        final Y0 y4 = new Y0(c0048y2, 18);
                                                        final TextView textView3 = new TextView(mainActivity2);
                                                        textView3.setTextSize(16.0f);
                                                        textView3.setMinHeight(i22);
                                                        textView3.setGravity(16);
                                                        textView3.setTextColor(r1.f464n);
                                                        L.B(listO3, textView3, mainActivity2, y3, listO2);
                                                        textView3.setOnClickListener(new View.OnClickListener() { // from class: b.a1
                                                            @Override // android.view.View.OnClickListener
                                                            public final void onClick(View view4) {
                                                                final Y0 y5;
                                                                final List list = listO3;
                                                                int size = list.size();
                                                                boolean[] zArr = new boolean[size];
                                                                int i24 = 0;
                                                                while (true) {
                                                                    y5 = y3;
                                                                    if (i24 >= size) {
                                                                        break;
                                                                    }
                                                                    zArr[i24] = (((Number) y5.a()).intValue() & ((Number) list.get(i24)).intValue()) != 0;
                                                                    i24++;
                                                                }
                                                                final MainActivity mainActivity3 = mainActivity2;
                                                                AlertDialog.Builder title = new AlertDialog.Builder(mainActivity3).setTitle(R.string.s_overlay_parts);
                                                                final List list2 = listO2;
                                                                ArrayList arrayList3 = new ArrayList(e.i.r(list2, 10));
                                                                Iterator it = list2.iterator();
                                                                while (it.hasNext()) {
                                                                    arrayList3.add(mainActivity3.getString(((Number) it.next()).intValue()));
                                                                }
                                                                CharSequence[] charSequenceArr = (CharSequence[]) arrayList3.toArray(new String[0]);
                                                                final Y0 y6 = y4;
                                                                final TextView textView4 = textView3;
                                                                AlertDialog alertDialogShow = title.setMultiChoiceItems(charSequenceArr, zArr, new DialogInterface.OnMultiChoiceClickListener() { // from class: b.c1
                                                                    @Override // android.content.DialogInterface.OnMultiChoiceClickListener
                                                                    public final void onClick(DialogInterface dialogInterface, int i25, boolean z) {
                                                                        int iIntValue;
                                                                        Y0 y7 = y5;
                                                                        List list3 = list;
                                                                        if (z) {
                                                                            iIntValue = ((Number) list3.get(i25)).intValue() | ((Number) y7.a()).intValue();
                                                                        } else {
                                                                            iIntValue = (~((Number) list3.get(i25)).intValue()) & ((Number) y7.a()).intValue();
                                                                        }
                                                                        y6.b(Integer.valueOf(iIntValue));
                                                                        TextView textView5 = textView4;
                                                                        List list4 = list2;
                                                                        MainActivity mainActivity4 = mainActivity3;
                                                                        L.B(list3, textView5, mainActivity4, y7, list4);
                                                                        mainActivity4.d();
                                                                        Context context = W0.f183a;
                                                                        W0.e();
                                                                    }
                                                                }).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                                int i25 = r1.f453a;
                                                                j.d.b(alertDialogShow);
                                                                r1.d(alertDialogShow);
                                                            }
                                                        });
                                                        linearLayout.addView(textView3);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top, e.h.o(0, 1, 3, 5, 8, 10), new C0014h(18), new Y0(c0048y2, 19), new Y0(c0048y2, 20));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top_by, e.h.o(0, 1), new C0010f(mainActivity2, 8), new Y0(c0048y2, 0), new Y0(c0048y2, 1));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_size, e.h.o(70, 85, 100, 115, 130, 150), new C0014h(14), new Y0(c0048y2, 2), new Y0(c0048y2, 3));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_width, e.h.o(150, 184, 230), new C0010f(mainActivity2, 9), new Y0(c0048y2, 4), new Y0(c0048y2, 5));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_alpha, e.h.o(100, 85, 70, 50, 30), new C0014h(16), new Y0(c0048y2, 7), new Y0(c0048y2, 8));
                                                        final i.l y5 = new Y0(c0048y2, 9);
                                                        Switch r2 = new Switch(mainActivity2);
                                                        r2.setText(R.string.s_overlay_lock);
                                                        r2.setTextSize(16.0f);
                                                        r2.setTextColor(r1.f464n);
                                                        r2.setMinHeight(i22);
                                                        r2.setChecked(c0048y2.u.b(fVarArr[19]).booleanValue());
                                                        r2.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y5.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r2);
                                                        final i.l y6 = new Y0(c0048y2, 10);
                                                        Switch r3 = new Switch(mainActivity2);
                                                        r3.setText(R.string.s_overlay_through);
                                                        r3.setTextSize(16.0f);
                                                        r3.setTextColor(r1.f464n);
                                                        r3.setMinHeight(i22);
                                                        r3.setChecked(c0048y2.f540p.b(fVarArr[14]).booleanValue());
                                                        r3.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y6.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r3);
                                                        AlertDialog.Builder title = new AlertDialog.Builder(mainActivity2).setTitle(R.string.settings);
                                                        ScrollView scrollView = new ScrollView(mainActivity2);
                                                        scrollView.addView(linearLayout);
                                                        AlertDialog alertDialogShow = title.setView(scrollView).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow);
                                                        r1.d(alertDialogShow);
                                                        lVar.f678b = alertDialogShow;
                                                    } else if (itemId == R.id.about) {
                                                        String str4 = mainActivity2.getPackageManager().getPackageInfo(mainActivity2.getPackageName(), 0).versionName;
                                                        TextView textView4 = new TextView(mainActivity2);
                                                        textView4.setText(Html.fromHtml(mainActivity2.getString(R.string.about_text, str4), 0));
                                                        textView4.setMovementMethod(LinkMovementMethod.getInstance());
                                                        int i24 = r1.f453a;
                                                        textView4.setLinkTextColor(r1.f453a);
                                                        textView4.setTextColor(r1.f465o);
                                                        textView4.setPadding(mainActivity2.j(24.0f), mainActivity2.j(8.0f), mainActivity2.j(24.0f), 0);
                                                        textView4.setTextSize(15.0f);
                                                        AlertDialog alertDialogShow2 = new AlertDialog.Builder(mainActivity2).setTitle(R.string.app_name).setView(textView4).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow2);
                                                        r1.d(alertDialogShow2);
                                                    }
                                                    return true;
                                                }
                                                j.d.e(mainActivity2, "a");
                                                float f7 = mainActivity2.getResources().getDisplayMetrics().density;
                                                LinearLayout linearLayout2 = new LinearLayout(mainActivity2);
                                                linearLayout2.setOrientation(1);
                                                int i25 = (int) (22.0f * f7);
                                                linearLayout2.setPadding(i25, i25, i25, (int) (8.0f * f7));
                                                TextView textView5 = new TextView(mainActivity2);
                                                textView5.setText(R.string.dev_title);
                                                textView5.setTextSize(20.0f);
                                                int i26 = r1.f453a;
                                                textView5.setTypeface(r1.C);
                                                textView5.setTextColor(r1.f464n);
                                                linearLayout2.addView(textView5);
                                                TextView textView6 = new TextView(mainActivity2);
                                                textView6.setText(R.string.dev_hint);
                                                textView6.setTextSize(12.0f);
                                                textView6.setTextColor(r1.f466p);
                                                textView6.setPadding(0, (int) (2.0f * f7), 0, (int) (4.0f * f7));
                                                linearLayout2.addView(textView6);
                                                LinearLayout linearLayout3 = new LinearLayout(mainActivity2);
                                                linearLayout3.setOrientation(1);
                                                TextView textView7 = new TextView(mainActivity2);
                                                textView7.setText(R.string.ch_collecting);
                                                textView7.setTextSize(13.0f);
                                                textView7.setTextColor(r1.f465o);
                                                int i27 = (int) (12.0f * f7);
                                                textView7.setPadding(0, i27, 0, i27);
                                                linearLayout3.addView(textView7);
                                                linearLayout2.addView(linearLayout3);
                                                j.l lVar2 = new j.l(0);
                                                lVar2.f678b = e.o.f629a;
                                                AlertDialog.Builder builder = new AlertDialog.Builder(mainActivity2);
                                                ScrollView scrollView2 = new ScrollView(mainActivity2);
                                                scrollView2.addView(linearLayout2);
                                                AlertDialog alertDialogCreate = builder.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.copy_all, (DialogInterface.OnClickListener) null).create();
                                                alertDialogCreate.show();
                                                r1.d(alertDialogCreate);
                                                alertDialogCreate.getButton(-3).setOnClickListener(new ViewOnClickListenerC0030p(lVar2, mainActivity2, i18));
                                                Context context = W0.f183a;
                                                W0.b(new C0032q(mainActivity2, W0.f191j, alertDialogCreate, lVar2, linearLayout3, f7), "getprop | grep -F -e '" + e.g.v(A.f0a, "]' -e '", null, null, new C0014h(i17), 30) + "]'; echo @; cat /proc/version 2>/dev/null; echo @; cat /proc/cpuinfo 2>/dev/null; echo @; grep -sH '' /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_max_freq /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_min_freq /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; echo @; getenforce 2>/dev/null; echo @; grep -sH '' /sys/class/power_supply/battery/charge_full /sys/class/power_supply/battery/charge_full_design /sys/class/power_supply/battery/cycle_count /sys/class/power_supply/bms/charge_full /sys/class/power_supply/bms/charge_full_design; echo @; grep -sH '' /sys/class/thermal/thermal_zone*/type /sys/class/thermal/thermal_zone*/temp; echo @; ls /sys/block 2>/dev/null; echo @; cat /sys/block/zram0/comp_algorithm /sys/block/zram0/disksize 2>/dev/null");
                                            }
                                            return true;
                                        }
                                    });
                                    popupMenu.show();
                                    return;
                                default:
                                    int i14 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                            }
                        }
                    });
                    ImageButton imageButton = this.f638g;
                    if (imageButton == null) {
                        j.d.g("btnPause");
                        throw null;
                    }
                    final int i9 = 4;
                    imageButton.setOnClickListener(new View.OnClickListener(this) { // from class: b.a0

                        /* JADX INFO: renamed from: b, reason: collision with root package name */
                        public final /* synthetic */ MainActivity f210b;

                        {
                            this.f210b = this;
                        }

                        /* JADX WARN: Multi-variable type inference failed */
                        /* JADX WARN: Type inference fix 'apply assigned field type' failed
                        java.lang.UnsupportedOperationException: ArgType.getObject(), call class: class jadx.core.dex.instructions.args.ArgType$UnknownArg
                        	at jadx.core.dex.instructions.args.ArgType.getObject(ArgType.java:596)
                        	at jadx.core.dex.attributes.nodes.ClassTypeVarsAttr.getTypeVarsMapFor(ClassTypeVarsAttr.java:35)
                        	at jadx.core.dex.nodes.utils.TypeUtils.replaceClassGenerics(TypeUtils.java:177)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.insertExplicitUseCast(FixTypesVisitor.java:397)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.tryFieldTypeWithNewCasts(FixTypesVisitor.java:359)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.applyFieldType(FixTypesVisitor.java:309)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.visit(FixTypesVisitor.java:94)
                         */
                        @Override // android.view.View.OnClickListener
                        public final void onClick(View view2) {
                            Object[] objArr = 0;
                            final MainActivity mainActivity = this.f210b;
                            switch (i9) {
                                case 0:
                                    int i10 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                                case 1:
                                    int i11 = MainActivity.K;
                                    g.a aVar = p1.f430h;
                                    C0048y0 c0048y0 = mainActivity.f633a;
                                    if (c0048y0 != null) {
                                        mainActivity.r((p1) aVar.get((c0048y0.g().ordinal() + 1) % aVar.a()));
                                        return;
                                    } else {
                                        j.d.g("prefs");
                                        throw null;
                                    }
                                case 2:
                                    View view3 = mainActivity.f640i;
                                    if (view3 != null) {
                                        mainActivity.p(view3.getVisibility() != 0);
                                        return;
                                    } else {
                                        j.d.g("searchBox");
                                        throw null;
                                    }
                                case 3:
                                    int i12 = MainActivity.K;
                                    mainActivity.p(false);
                                    return;
                                case 4:
                                    mainActivity.D = !mainActivity.D;
                                    mainActivity.t();
                                    if (mainActivity.D) {
                                        return;
                                    }
                                    mainActivity.n(false);
                                    return;
                                case 5:
                                    int i13 = MainActivity.K;
                                    if (OverlayService.f649h != null) {
                                        j.d.e(mainActivity, "ctx");
                                        mainActivity.stopService(new Intent(mainActivity, (Class<?>) OverlayService.class));
                                    } else {
                                        mainActivity.q();
                                    }
                                    ImageButton imageButton2 = mainActivity.f639h;
                                    if (imageButton2 != null) {
                                        imageButton2.postDelayed(new RunnableC0009e0(objArr == true ? 1 : 0, mainActivity), 300L);
                                        return;
                                    } else {
                                        j.d.g("btnOverlay");
                                        throw null;
                                    }
                                case 6:
                                    int i14 = MainActivity.K;
                                    j.d.b(view2);
                                    mainActivity.getClass();
                                    PopupMenu popupMenu = new PopupMenu(mainActivity, view2, 8388613);
                                    popupMenu.getMenuInflater().inflate(R.menu.main, popupMenu.getMenu());
                                    Q q2 = RecordService.k;
                                    if (q2 != null) {
                                        MenuItem menuItemFindItem = popupMenu.getMenu().findItem(R.id.record_stop);
                                        menuItemFindItem.setVisible(true);
                                        menuItemFindItem.setTitle(mainActivity.getString(R.string.rec_stop_named, (String) q2.f159c));
                                    }
                                    popupMenu.setOnMenuItemClickListener(new PopupMenu.OnMenuItemClickListener() { // from class: b.h0
                                        @Override // android.widget.PopupMenu.OnMenuItemClickListener
                                        public final boolean onMenuItemClick(MenuItem menuItem) {
                                            int i15 = 5;
                                            int i16 = 20;
                                            int i17 = 10;
                                            int i18 = 4;
                                            int i19 = 0;
                                            int i110 = MainActivity.K;
                                            int itemId = menuItem.getItemId();
                                            final MainActivity mainActivity2 = mainActivity;
                                            if (itemId == R.id.root) {
                                                mainActivity2.o();
                                            } else {
                                                if (itemId != R.id.device) {
                                                    if (itemId == R.id.copy_summary) {
                                                        i1 i1Var = W0.f191j;
                                                        if (i1Var != null) {
                                                            String string2 = mainActivity2.getString(R.string.app_name);
                                                            j.d.d(string2, "getString(...)");
                                                            C0048y0 c0048y1 = mainActivity2.f633a;
                                                            if (c0048y1 == null) {
                                                                j.d.g("prefs");
                                                                throw null;
                                                            }
                                                            final boolean zC = c0048y1.c();
                                                            StringBuilder sb = new StringBuilder("DroidTop · ");
                                                            Locale locale = Locale.ROOT;
                                                            sb.append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", locale).format(new Date()));
                                                            sb.append(" · ");
                                                            sb.append(Build.MODEL);
                                                            sb.append('\n');
                                                            float f = i1Var.f309c;
                                                            String str = "—";
                                                            String strConcat = Float.isNaN(f) ? "—" : L.s(f).concat("%");
                                                            float f2 = i1Var.f316l;
                                                            if (!Float.isNaN(f2)) {
                                                                Object[] objArrCopyOf = Arrays.copyOf(new Object[]{Float.valueOf(f2)}, 1);
                                                                str = String.format(locale, "%.0f°C", Arrays.copyOf(objArrCopyOf, objArrCopyOf.length));
                                                            }
                                                            String str2 = str;
                                                            ArrayList arrayList = i1Var.f308b;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cpu, strConcat, str2, Integer.valueOf(arrayList.size())));
                                                            sb.append('\n');
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cores, e.g.v(arrayList, " ", null, null, new C0014h(i16), 30)));
                                                            sb.append('\n');
                                                            long j2 = i1Var.f310d;
                                                            long j3 = j2 - i1Var.f311e;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_mem, L.N(mainActivity2, j3), L.N(mainActivity2, j2), L.s((j3 * 100.0f) / d.f.d(j2, 1L))));
                                                            long j4 = i1Var.f312g;
                                                            if (j4 > 0) {
                                                                sb.append(" · ");
                                                                sb.append(L.Q(mainActivity2, R.string.sum_swap, L.N(mainActivity2, j4 - i1Var.f313h), L.N(mainActivity2, j4)));
                                                            }
                                                            sb.append('\n');
                                                            C c2 = i1Var.f318n;
                                                            if (c2 != null) {
                                                                float f3 = c2.f25a;
                                                                Float fValueOf = Float.valueOf(f3);
                                                                if (Float.isNaN(f3)) {
                                                                    fValueOf = null;
                                                                }
                                                                String strConcat2 = fValueOf != null ? L.s(fValueOf.floatValue()).concat("%") : null;
                                                                int i111 = c2.f26b;
                                                                Integer numValueOf = Integer.valueOf(i111);
                                                                if (i111 <= 0) {
                                                                    numValueOf = null;
                                                                }
                                                                String str3 = numValueOf != null ? numValueOf.intValue() + " MHz" : null;
                                                                float f4 = c2.f29e;
                                                                Float fValueOf2 = Float.valueOf(f4);
                                                                if (Float.isNaN(f4)) {
                                                                    fValueOf2 = null;
                                                                }
                                                                ArrayList arrayListP = e.h.p(c2.f28d, strConcat2, str3, fValueOf2 != null ? L.P(fValueOf2.floatValue()) : null);
                                                                sb.append("GPU: ");
                                                                sb.append(e.g.v(arrayListP, " · ", null, null, null, 62));
                                                                sb.append('\n');
                                                            }
                                                            C0008e c0008e = i1Var.f319o;
                                                            if (c0008e != null) {
                                                                Integer numValueOf2 = Integer.valueOf(c0008e.f245a);
                                                                float f5 = c0008e.f;
                                                                sb.append(L.Q(mainActivity2, R.string.sum_battery, numValueOf2, f5 < 10.0f ? L.f("%.2f W", Float.valueOf(f5)) : L.f("%.1f W", Float.valueOf(f5)), L.Q(mainActivity2, c0008e.f246b ? R.string.b_charging : R.string.b_discharging, new Object[0]), L.P(c0008e.f250g)));
                                                                sb.append('\n');
                                                            }
                                                            float[] fArr = i1Var.f314i;
                                                            if (fArr != null) {
                                                                sb.append(L.Q(mainActivity2, R.string.sum_load, L.f("%.2f", Float.valueOf(fArr[0])), L.f("%.2f", Float.valueOf(fArr[1])), L.f("%.2f", Float.valueOf(fArr[2]))));
                                                                sb.append(" · ");
                                                            }
                                                            ArrayList arrayList2 = i1Var.k;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_tasks, Integer.valueOf(arrayList2.size()), Integer.valueOf(i1Var.f321q)));
                                                            sb.append('\n');
                                                            List<C0050z0> listO = n.e.o(n.e.n(new n.i(new C0044w0((n.d) new C0025m0(arrayList2), true, new i.l() { // from class: b.m1
                                                                @Override // i.l
                                                                public final Object b(Object obj) {
                                                                    C0050z0 c0050z0 = (C0050z0) obj;
                                                                    j.d.e(c0050z0, "it");
                                                                    return Boolean.valueOf(zC || !c0050z0.a());
                                                                }
                                                            }), new C0049z(15), 0), 10));
                                                            if (!listO.isEmpty()) {
                                                                sb.append('\n');
                                                                sb.append(L.Q(mainActivity2, R.string.sum_top, Integer.valueOf(listO.size())));
                                                                sb.append('\n');
                                                                for (C0050z0 c0050z0 : listO) {
                                                                    sb.append(String.format(Locale.ROOT, "%7d  %6s%%  %6s  %s", Arrays.copyOf(new Object[]{Integer.valueOf(c0050z0.f544a), L.s(c0050z0.f558q), L.M(c0050z0.k), c0050z0.f555n}, 4)));
                                                                    sb.append('\n');
                                                                }
                                                            }
                                                            String string3 = sb.toString();
                                                            j.d.d(string3, "toString(...)");
                                                            String string4 = o.g.T(string3).toString();
                                                            j.d.e(string4, "text");
                                                            ((ClipboardManager) mainActivity2.getSystemService(ClipboardManager.class)).setPrimaryClip(ClipData.newPlainText(string2, string4));
                                                            if (Build.VERSION.SDK_INT < 33) {
                                                                Toast.makeText(mainActivity2, R.string.copied, 0).show();
                                                            }
                                                        }
                                                    } else if (itemId == R.id.record_stop) {
                                                        Q q3 = RecordService.k;
                                                        j.d.e(mainActivity2, "ctx");
                                                        mainActivity2.startService(new Intent(mainActivity2, (Class<?>) RecordService.class).setAction("stop"));
                                                    } else if (itemId == R.id.settings) {
                                                        C0048y0 c0048y2 = mainActivity2.f633a;
                                                        if (c0048y2 == null) {
                                                            j.d.g("prefs");
                                                            throw null;
                                                        }
                                                        float f6 = mainActivity2.getResources().getDisplayMetrics().density;
                                                        LinearLayout linearLayout = new LinearLayout(mainActivity2);
                                                        linearLayout.setOrientation(1);
                                                        int i20 = (int) (20 * f6);
                                                        int i21 = (int) (8 * f6);
                                                        linearLayout.setPadding(i20, i21, i20, i21);
                                                        j.l lVar = new j.l(0);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_appearance);
                                                        TextView textView2 = new TextView(mainActivity2);
                                                        textView2.setText(mainActivity2.getString(R.string.s_theme) + ": " + mainActivity2.getString(c0048y2.g().f431a));
                                                        textView2.setTextSize(16.0f);
                                                        int i22 = (int) (((float) 48) * f6);
                                                        textView2.setMinHeight(i22);
                                                        textView2.setGravity(16);
                                                        int i23 = r1.f453a;
                                                        textView2.setTextColor(r1.f464n);
                                                        textView2.setOnClickListener(new ViewOnClickListenerC0030p(lVar, mainActivity2, 1));
                                                        linearLayout.addView(textView2);
                                                        g.a aVar2 = c.f.f592e;
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_haptics, e.g.C(e.h.n(aVar2)), new e1(mainActivity2, e.h.o(Integer.valueOf(R.string.hap_off), Integer.valueOf(R.string.hap_light), Integer.valueOf(R.string.hap_medium), Integer.valueOf(R.string.hap_strong)), 1), new C0014h(15), new C0026n(i15, aVar2));
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_list);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_interval, e.h.o(1000, 2000, 3000, 5000, 10000), new C0010f(mainActivity2, i17), new Y0(c0048y2, 11), new Y0(c0048y2, 12));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_font, e.h.o(8, 10, 11, 12, 13, 14, 16, 18, 20, 24), new C0014h(17), new Y0(c0048y2, 14), new Y0(c0048y2, 15));
                                                        final i.l y0 = new Y0(c0048y2, 6);
                                                        Switch r8 = new Switch(mainActivity2);
                                                        r8.setText(R.string.view_table);
                                                        r8.setTextSize(16.0f);
                                                        r8.setTextColor(r1.f464n);
                                                        r8.setMinHeight(i22);
                                                        r8.setChecked(c0048y2.e());
                                                        r8.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y0.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r8);
                                                        final i.l y1 = new Y0(c0048y2, 13);
                                                        Switch r9 = new Switch(mainActivity2);
                                                        r9.setText(R.string.s_kernel);
                                                        r9.setTextSize(16.0f);
                                                        r9.setTextColor(r1.f464n);
                                                        r9.setMinHeight(i22);
                                                        r9.setChecked(c0048y2.c());
                                                        r9.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y1.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r9);
                                                        final i.l y2 = new Y0(c0048y2, 16);
                                                        Switch r10 = new Switch(mainActivity2);
                                                        r10.setText(R.string.s_labels);
                                                        r10.setTextSize(16.0f);
                                                        r10.setTextColor(r1.f464n);
                                                        r10.setMinHeight(i22);
                                                        j.f[] fVarArr = C0048y0.x;
                                                        r10.setChecked(c0048y2.f.b(fVarArr[4]).booleanValue());
                                                        r10.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y2.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r10);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.overlay);
                                                        final List listO2 = e.h.o(Integer.valueOf(R.string.p_cpu), Integer.valueOf(R.string.p_temp), Integer.valueOf(R.string.p_cores), Integer.valueOf(R.string.p_ram), Integer.valueOf(R.string.p_gpu), Integer.valueOf(R.string.p_bat));
                                                        final List listO3 = e.h.o(1, 2, 4, 8, 16, 32);
                                                        final Y0 y3 = new Y0(c0048y2, 17);
                                                        final Y0 y4 = new Y0(c0048y2, 18);
                                                        final TextView textView3 = new TextView(mainActivity2);
                                                        textView3.setTextSize(16.0f);
                                                        textView3.setMinHeight(i22);
                                                        textView3.setGravity(16);
                                                        textView3.setTextColor(r1.f464n);
                                                        L.B(listO3, textView3, mainActivity2, y3, listO2);
                                                        textView3.setOnClickListener(new View.OnClickListener() { // from class: b.a1
                                                            @Override // android.view.View.OnClickListener
                                                            public final void onClick(View view4) {
                                                                final Y0 y5;
                                                                final List list = listO3;
                                                                int size = list.size();
                                                                boolean[] zArr = new boolean[size];
                                                                int i24 = 0;
                                                                while (true) {
                                                                    y5 = y3;
                                                                    if (i24 >= size) {
                                                                        break;
                                                                    }
                                                                    zArr[i24] = (((Number) y5.a()).intValue() & ((Number) list.get(i24)).intValue()) != 0;
                                                                    i24++;
                                                                }
                                                                final MainActivity mainActivity3 = mainActivity2;
                                                                AlertDialog.Builder title = new AlertDialog.Builder(mainActivity3).setTitle(R.string.s_overlay_parts);
                                                                final List list2 = listO2;
                                                                ArrayList arrayList3 = new ArrayList(e.i.r(list2, 10));
                                                                Iterator it = list2.iterator();
                                                                while (it.hasNext()) {
                                                                    arrayList3.add(mainActivity3.getString(((Number) it.next()).intValue()));
                                                                }
                                                                CharSequence[] charSequenceArr = (CharSequence[]) arrayList3.toArray(new String[0]);
                                                                final Y0 y6 = y4;
                                                                final TextView textView4 = textView3;
                                                                AlertDialog alertDialogShow = title.setMultiChoiceItems(charSequenceArr, zArr, new DialogInterface.OnMultiChoiceClickListener() { // from class: b.c1
                                                                    @Override // android.content.DialogInterface.OnMultiChoiceClickListener
                                                                    public final void onClick(DialogInterface dialogInterface, int i25, boolean z) {
                                                                        int iIntValue;
                                                                        Y0 y7 = y5;
                                                                        List list3 = list;
                                                                        if (z) {
                                                                            iIntValue = ((Number) list3.get(i25)).intValue() | ((Number) y7.a()).intValue();
                                                                        } else {
                                                                            iIntValue = (~((Number) list3.get(i25)).intValue()) & ((Number) y7.a()).intValue();
                                                                        }
                                                                        y6.b(Integer.valueOf(iIntValue));
                                                                        TextView textView5 = textView4;
                                                                        List list4 = list2;
                                                                        MainActivity mainActivity4 = mainActivity3;
                                                                        L.B(list3, textView5, mainActivity4, y7, list4);
                                                                        mainActivity4.d();
                                                                        Context context = W0.f183a;
                                                                        W0.e();
                                                                    }
                                                                }).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                                int i25 = r1.f453a;
                                                                j.d.b(alertDialogShow);
                                                                r1.d(alertDialogShow);
                                                            }
                                                        });
                                                        linearLayout.addView(textView3);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top, e.h.o(0, 1, 3, 5, 8, 10), new C0014h(18), new Y0(c0048y2, 19), new Y0(c0048y2, 20));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top_by, e.h.o(0, 1), new C0010f(mainActivity2, 8), new Y0(c0048y2, 0), new Y0(c0048y2, 1));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_size, e.h.o(70, 85, 100, 115, 130, 150), new C0014h(14), new Y0(c0048y2, 2), new Y0(c0048y2, 3));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_width, e.h.o(150, 184, 230), new C0010f(mainActivity2, 9), new Y0(c0048y2, 4), new Y0(c0048y2, 5));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_alpha, e.h.o(100, 85, 70, 50, 30), new C0014h(16), new Y0(c0048y2, 7), new Y0(c0048y2, 8));
                                                        final i.l y5 = new Y0(c0048y2, 9);
                                                        Switch r2 = new Switch(mainActivity2);
                                                        r2.setText(R.string.s_overlay_lock);
                                                        r2.setTextSize(16.0f);
                                                        r2.setTextColor(r1.f464n);
                                                        r2.setMinHeight(i22);
                                                        r2.setChecked(c0048y2.u.b(fVarArr[19]).booleanValue());
                                                        r2.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y5.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r2);
                                                        final i.l y6 = new Y0(c0048y2, 10);
                                                        Switch r3 = new Switch(mainActivity2);
                                                        r3.setText(R.string.s_overlay_through);
                                                        r3.setTextSize(16.0f);
                                                        r3.setTextColor(r1.f464n);
                                                        r3.setMinHeight(i22);
                                                        r3.setChecked(c0048y2.f540p.b(fVarArr[14]).booleanValue());
                                                        r3.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y6.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r3);
                                                        AlertDialog.Builder title = new AlertDialog.Builder(mainActivity2).setTitle(R.string.settings);
                                                        ScrollView scrollView = new ScrollView(mainActivity2);
                                                        scrollView.addView(linearLayout);
                                                        AlertDialog alertDialogShow = title.setView(scrollView).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow);
                                                        r1.d(alertDialogShow);
                                                        lVar.f678b = alertDialogShow;
                                                    } else if (itemId == R.id.about) {
                                                        String str4 = mainActivity2.getPackageManager().getPackageInfo(mainActivity2.getPackageName(), 0).versionName;
                                                        TextView textView4 = new TextView(mainActivity2);
                                                        textView4.setText(Html.fromHtml(mainActivity2.getString(R.string.about_text, str4), 0));
                                                        textView4.setMovementMethod(LinkMovementMethod.getInstance());
                                                        int i24 = r1.f453a;
                                                        textView4.setLinkTextColor(r1.f453a);
                                                        textView4.setTextColor(r1.f465o);
                                                        textView4.setPadding(mainActivity2.j(24.0f), mainActivity2.j(8.0f), mainActivity2.j(24.0f), 0);
                                                        textView4.setTextSize(15.0f);
                                                        AlertDialog alertDialogShow2 = new AlertDialog.Builder(mainActivity2).setTitle(R.string.app_name).setView(textView4).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow2);
                                                        r1.d(alertDialogShow2);
                                                    }
                                                    return true;
                                                }
                                                j.d.e(mainActivity2, "a");
                                                float f7 = mainActivity2.getResources().getDisplayMetrics().density;
                                                LinearLayout linearLayout2 = new LinearLayout(mainActivity2);
                                                linearLayout2.setOrientation(1);
                                                int i25 = (int) (22.0f * f7);
                                                linearLayout2.setPadding(i25, i25, i25, (int) (8.0f * f7));
                                                TextView textView5 = new TextView(mainActivity2);
                                                textView5.setText(R.string.dev_title);
                                                textView5.setTextSize(20.0f);
                                                int i26 = r1.f453a;
                                                textView5.setTypeface(r1.C);
                                                textView5.setTextColor(r1.f464n);
                                                linearLayout2.addView(textView5);
                                                TextView textView6 = new TextView(mainActivity2);
                                                textView6.setText(R.string.dev_hint);
                                                textView6.setTextSize(12.0f);
                                                textView6.setTextColor(r1.f466p);
                                                textView6.setPadding(0, (int) (2.0f * f7), 0, (int) (4.0f * f7));
                                                linearLayout2.addView(textView6);
                                                LinearLayout linearLayout3 = new LinearLayout(mainActivity2);
                                                linearLayout3.setOrientation(1);
                                                TextView textView7 = new TextView(mainActivity2);
                                                textView7.setText(R.string.ch_collecting);
                                                textView7.setTextSize(13.0f);
                                                textView7.setTextColor(r1.f465o);
                                                int i27 = (int) (12.0f * f7);
                                                textView7.setPadding(0, i27, 0, i27);
                                                linearLayout3.addView(textView7);
                                                linearLayout2.addView(linearLayout3);
                                                j.l lVar2 = new j.l(0);
                                                lVar2.f678b = e.o.f629a;
                                                AlertDialog.Builder builder = new AlertDialog.Builder(mainActivity2);
                                                ScrollView scrollView2 = new ScrollView(mainActivity2);
                                                scrollView2.addView(linearLayout2);
                                                AlertDialog alertDialogCreate = builder.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.copy_all, (DialogInterface.OnClickListener) null).create();
                                                alertDialogCreate.show();
                                                r1.d(alertDialogCreate);
                                                alertDialogCreate.getButton(-3).setOnClickListener(new ViewOnClickListenerC0030p(lVar2, mainActivity2, i19));
                                                Context context = W0.f183a;
                                                W0.b(new C0032q(mainActivity2, W0.f191j, alertDialogCreate, lVar2, linearLayout3, f7), "getprop | grep -F -e '" + e.g.v(A.f0a, "]' -e '", null, null, new C0014h(i18), 30) + "]'; echo @; cat /proc/version 2>/dev/null; echo @; cat /proc/cpuinfo 2>/dev/null; echo @; grep -sH '' /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_max_freq /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_min_freq /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; echo @; getenforce 2>/dev/null; echo @; grep -sH '' /sys/class/power_supply/battery/charge_full /sys/class/power_supply/battery/charge_full_design /sys/class/power_supply/battery/cycle_count /sys/class/power_supply/bms/charge_full /sys/class/power_supply/bms/charge_full_design; echo @; grep -sH '' /sys/class/thermal/thermal_zone*/type /sys/class/thermal/thermal_zone*/temp; echo @; ls /sys/block 2>/dev/null; echo @; cat /sys/block/zram0/comp_algorithm /sys/block/zram0/disksize 2>/dev/null");
                                            }
                                            return true;
                                        }
                                    });
                                    popupMenu.show();
                                    return;
                                default:
                                    int i15 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                            }
                        }
                    });
                    ImageButton imageButton2 = this.f639h;
                    if (imageButton2 == null) {
                        j.d.g("btnOverlay");
                        throw null;
                    }
                    imageButton2.setOnClickListener(new View.OnClickListener(this) { // from class: b.a0

                        /* JADX INFO: renamed from: b, reason: collision with root package name */
                        public final /* synthetic */ MainActivity f210b;

                        {
                            this.f210b = this;
                        }

                        /* JADX WARN: Multi-variable type inference failed */
                        /* JADX WARN: Type inference fix 'apply assigned field type' failed
                        java.lang.UnsupportedOperationException: ArgType.getObject(), call class: class jadx.core.dex.instructions.args.ArgType$UnknownArg
                        	at jadx.core.dex.instructions.args.ArgType.getObject(ArgType.java:596)
                        	at jadx.core.dex.attributes.nodes.ClassTypeVarsAttr.getTypeVarsMapFor(ClassTypeVarsAttr.java:35)
                        	at jadx.core.dex.nodes.utils.TypeUtils.replaceClassGenerics(TypeUtils.java:177)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.insertExplicitUseCast(FixTypesVisitor.java:397)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.tryFieldTypeWithNewCasts(FixTypesVisitor.java:359)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.applyFieldType(FixTypesVisitor.java:309)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.visit(FixTypesVisitor.java:94)
                         */
                        @Override // android.view.View.OnClickListener
                        public final void onClick(View view2) {
                            Object[] objArr = 0;
                            final MainActivity mainActivity = this.f210b;
                            switch (i3) {
                                case 0:
                                    int i10 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                                case 1:
                                    int i11 = MainActivity.K;
                                    g.a aVar = p1.f430h;
                                    C0048y0 c0048y0 = mainActivity.f633a;
                                    if (c0048y0 != null) {
                                        mainActivity.r((p1) aVar.get((c0048y0.g().ordinal() + 1) % aVar.a()));
                                        return;
                                    } else {
                                        j.d.g("prefs");
                                        throw null;
                                    }
                                case 2:
                                    View view3 = mainActivity.f640i;
                                    if (view3 != null) {
                                        mainActivity.p(view3.getVisibility() != 0);
                                        return;
                                    } else {
                                        j.d.g("searchBox");
                                        throw null;
                                    }
                                case 3:
                                    int i12 = MainActivity.K;
                                    mainActivity.p(false);
                                    return;
                                case 4:
                                    mainActivity.D = !mainActivity.D;
                                    mainActivity.t();
                                    if (mainActivity.D) {
                                        return;
                                    }
                                    mainActivity.n(false);
                                    return;
                                case 5:
                                    int i13 = MainActivity.K;
                                    if (OverlayService.f649h != null) {
                                        j.d.e(mainActivity, "ctx");
                                        mainActivity.stopService(new Intent(mainActivity, (Class<?>) OverlayService.class));
                                    } else {
                                        mainActivity.q();
                                    }
                                    ImageButton imageButton3 = mainActivity.f639h;
                                    if (imageButton3 != null) {
                                        imageButton3.postDelayed(new RunnableC0009e0(objArr == true ? 1 : 0, mainActivity), 300L);
                                        return;
                                    } else {
                                        j.d.g("btnOverlay");
                                        throw null;
                                    }
                                case 6:
                                    int i14 = MainActivity.K;
                                    j.d.b(view2);
                                    mainActivity.getClass();
                                    PopupMenu popupMenu = new PopupMenu(mainActivity, view2, 8388613);
                                    popupMenu.getMenuInflater().inflate(R.menu.main, popupMenu.getMenu());
                                    Q q2 = RecordService.k;
                                    if (q2 != null) {
                                        MenuItem menuItemFindItem = popupMenu.getMenu().findItem(R.id.record_stop);
                                        menuItemFindItem.setVisible(true);
                                        menuItemFindItem.setTitle(mainActivity.getString(R.string.rec_stop_named, (String) q2.f159c));
                                    }
                                    popupMenu.setOnMenuItemClickListener(new PopupMenu.OnMenuItemClickListener() { // from class: b.h0
                                        @Override // android.widget.PopupMenu.OnMenuItemClickListener
                                        public final boolean onMenuItemClick(MenuItem menuItem) {
                                            int i15 = 5;
                                            int i16 = 20;
                                            int i17 = 10;
                                            int i18 = 4;
                                            int i19 = 0;
                                            int i110 = MainActivity.K;
                                            int itemId = menuItem.getItemId();
                                            final MainActivity mainActivity2 = mainActivity;
                                            if (itemId == R.id.root) {
                                                mainActivity2.o();
                                            } else {
                                                if (itemId != R.id.device) {
                                                    if (itemId == R.id.copy_summary) {
                                                        i1 i1Var = W0.f191j;
                                                        if (i1Var != null) {
                                                            String string2 = mainActivity2.getString(R.string.app_name);
                                                            j.d.d(string2, "getString(...)");
                                                            C0048y0 c0048y1 = mainActivity2.f633a;
                                                            if (c0048y1 == null) {
                                                                j.d.g("prefs");
                                                                throw null;
                                                            }
                                                            final boolean zC = c0048y1.c();
                                                            StringBuilder sb = new StringBuilder("DroidTop · ");
                                                            Locale locale = Locale.ROOT;
                                                            sb.append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", locale).format(new Date()));
                                                            sb.append(" · ");
                                                            sb.append(Build.MODEL);
                                                            sb.append('\n');
                                                            float f = i1Var.f309c;
                                                            String str = "—";
                                                            String strConcat = Float.isNaN(f) ? "—" : L.s(f).concat("%");
                                                            float f2 = i1Var.f316l;
                                                            if (!Float.isNaN(f2)) {
                                                                Object[] objArrCopyOf = Arrays.copyOf(new Object[]{Float.valueOf(f2)}, 1);
                                                                str = String.format(locale, "%.0f°C", Arrays.copyOf(objArrCopyOf, objArrCopyOf.length));
                                                            }
                                                            String str2 = str;
                                                            ArrayList arrayList = i1Var.f308b;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cpu, strConcat, str2, Integer.valueOf(arrayList.size())));
                                                            sb.append('\n');
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cores, e.g.v(arrayList, " ", null, null, new C0014h(i16), 30)));
                                                            sb.append('\n');
                                                            long j2 = i1Var.f310d;
                                                            long j3 = j2 - i1Var.f311e;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_mem, L.N(mainActivity2, j3), L.N(mainActivity2, j2), L.s((j3 * 100.0f) / d.f.d(j2, 1L))));
                                                            long j4 = i1Var.f312g;
                                                            if (j4 > 0) {
                                                                sb.append(" · ");
                                                                sb.append(L.Q(mainActivity2, R.string.sum_swap, L.N(mainActivity2, j4 - i1Var.f313h), L.N(mainActivity2, j4)));
                                                            }
                                                            sb.append('\n');
                                                            C c2 = i1Var.f318n;
                                                            if (c2 != null) {
                                                                float f3 = c2.f25a;
                                                                Float fValueOf = Float.valueOf(f3);
                                                                if (Float.isNaN(f3)) {
                                                                    fValueOf = null;
                                                                }
                                                                String strConcat2 = fValueOf != null ? L.s(fValueOf.floatValue()).concat("%") : null;
                                                                int i111 = c2.f26b;
                                                                Integer numValueOf = Integer.valueOf(i111);
                                                                if (i111 <= 0) {
                                                                    numValueOf = null;
                                                                }
                                                                String str3 = numValueOf != null ? numValueOf.intValue() + " MHz" : null;
                                                                float f4 = c2.f29e;
                                                                Float fValueOf2 = Float.valueOf(f4);
                                                                if (Float.isNaN(f4)) {
                                                                    fValueOf2 = null;
                                                                }
                                                                ArrayList arrayListP = e.h.p(c2.f28d, strConcat2, str3, fValueOf2 != null ? L.P(fValueOf2.floatValue()) : null);
                                                                sb.append("GPU: ");
                                                                sb.append(e.g.v(arrayListP, " · ", null, null, null, 62));
                                                                sb.append('\n');
                                                            }
                                                            C0008e c0008e = i1Var.f319o;
                                                            if (c0008e != null) {
                                                                Integer numValueOf2 = Integer.valueOf(c0008e.f245a);
                                                                float f5 = c0008e.f;
                                                                sb.append(L.Q(mainActivity2, R.string.sum_battery, numValueOf2, f5 < 10.0f ? L.f("%.2f W", Float.valueOf(f5)) : L.f("%.1f W", Float.valueOf(f5)), L.Q(mainActivity2, c0008e.f246b ? R.string.b_charging : R.string.b_discharging, new Object[0]), L.P(c0008e.f250g)));
                                                                sb.append('\n');
                                                            }
                                                            float[] fArr = i1Var.f314i;
                                                            if (fArr != null) {
                                                                sb.append(L.Q(mainActivity2, R.string.sum_load, L.f("%.2f", Float.valueOf(fArr[0])), L.f("%.2f", Float.valueOf(fArr[1])), L.f("%.2f", Float.valueOf(fArr[2]))));
                                                                sb.append(" · ");
                                                            }
                                                            ArrayList arrayList2 = i1Var.k;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_tasks, Integer.valueOf(arrayList2.size()), Integer.valueOf(i1Var.f321q)));
                                                            sb.append('\n');
                                                            List<C0050z0> listO = n.e.o(n.e.n(new n.i(new C0044w0((n.d) new C0025m0(arrayList2), true, new i.l() { // from class: b.m1
                                                                @Override // i.l
                                                                public final Object b(Object obj) {
                                                                    C0050z0 c0050z0 = (C0050z0) obj;
                                                                    j.d.e(c0050z0, "it");
                                                                    return Boolean.valueOf(zC || !c0050z0.a());
                                                                }
                                                            }), new C0049z(15), 0), 10));
                                                            if (!listO.isEmpty()) {
                                                                sb.append('\n');
                                                                sb.append(L.Q(mainActivity2, R.string.sum_top, Integer.valueOf(listO.size())));
                                                                sb.append('\n');
                                                                for (C0050z0 c0050z0 : listO) {
                                                                    sb.append(String.format(Locale.ROOT, "%7d  %6s%%  %6s  %s", Arrays.copyOf(new Object[]{Integer.valueOf(c0050z0.f544a), L.s(c0050z0.f558q), L.M(c0050z0.k), c0050z0.f555n}, 4)));
                                                                    sb.append('\n');
                                                                }
                                                            }
                                                            String string3 = sb.toString();
                                                            j.d.d(string3, "toString(...)");
                                                            String string4 = o.g.T(string3).toString();
                                                            j.d.e(string4, "text");
                                                            ((ClipboardManager) mainActivity2.getSystemService(ClipboardManager.class)).setPrimaryClip(ClipData.newPlainText(string2, string4));
                                                            if (Build.VERSION.SDK_INT < 33) {
                                                                Toast.makeText(mainActivity2, R.string.copied, 0).show();
                                                            }
                                                        }
                                                    } else if (itemId == R.id.record_stop) {
                                                        Q q3 = RecordService.k;
                                                        j.d.e(mainActivity2, "ctx");
                                                        mainActivity2.startService(new Intent(mainActivity2, (Class<?>) RecordService.class).setAction("stop"));
                                                    } else if (itemId == R.id.settings) {
                                                        C0048y0 c0048y2 = mainActivity2.f633a;
                                                        if (c0048y2 == null) {
                                                            j.d.g("prefs");
                                                            throw null;
                                                        }
                                                        float f6 = mainActivity2.getResources().getDisplayMetrics().density;
                                                        LinearLayout linearLayout = new LinearLayout(mainActivity2);
                                                        linearLayout.setOrientation(1);
                                                        int i20 = (int) (20 * f6);
                                                        int i21 = (int) (8 * f6);
                                                        linearLayout.setPadding(i20, i21, i20, i21);
                                                        j.l lVar = new j.l(0);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_appearance);
                                                        TextView textView2 = new TextView(mainActivity2);
                                                        textView2.setText(mainActivity2.getString(R.string.s_theme) + ": " + mainActivity2.getString(c0048y2.g().f431a));
                                                        textView2.setTextSize(16.0f);
                                                        int i22 = (int) (((float) 48) * f6);
                                                        textView2.setMinHeight(i22);
                                                        textView2.setGravity(16);
                                                        int i23 = r1.f453a;
                                                        textView2.setTextColor(r1.f464n);
                                                        textView2.setOnClickListener(new ViewOnClickListenerC0030p(lVar, mainActivity2, 1));
                                                        linearLayout.addView(textView2);
                                                        g.a aVar2 = c.f.f592e;
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_haptics, e.g.C(e.h.n(aVar2)), new e1(mainActivity2, e.h.o(Integer.valueOf(R.string.hap_off), Integer.valueOf(R.string.hap_light), Integer.valueOf(R.string.hap_medium), Integer.valueOf(R.string.hap_strong)), 1), new C0014h(15), new C0026n(i15, aVar2));
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_list);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_interval, e.h.o(1000, 2000, 3000, 5000, 10000), new C0010f(mainActivity2, i17), new Y0(c0048y2, 11), new Y0(c0048y2, 12));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_font, e.h.o(8, 10, 11, 12, 13, 14, 16, 18, 20, 24), new C0014h(17), new Y0(c0048y2, 14), new Y0(c0048y2, 15));
                                                        final i.l y0 = new Y0(c0048y2, 6);
                                                        Switch r8 = new Switch(mainActivity2);
                                                        r8.setText(R.string.view_table);
                                                        r8.setTextSize(16.0f);
                                                        r8.setTextColor(r1.f464n);
                                                        r8.setMinHeight(i22);
                                                        r8.setChecked(c0048y2.e());
                                                        r8.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y0.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r8);
                                                        final i.l y1 = new Y0(c0048y2, 13);
                                                        Switch r9 = new Switch(mainActivity2);
                                                        r9.setText(R.string.s_kernel);
                                                        r9.setTextSize(16.0f);
                                                        r9.setTextColor(r1.f464n);
                                                        r9.setMinHeight(i22);
                                                        r9.setChecked(c0048y2.c());
                                                        r9.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y1.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r9);
                                                        final i.l y2 = new Y0(c0048y2, 16);
                                                        Switch r10 = new Switch(mainActivity2);
                                                        r10.setText(R.string.s_labels);
                                                        r10.setTextSize(16.0f);
                                                        r10.setTextColor(r1.f464n);
                                                        r10.setMinHeight(i22);
                                                        j.f[] fVarArr = C0048y0.x;
                                                        r10.setChecked(c0048y2.f.b(fVarArr[4]).booleanValue());
                                                        r10.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y2.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r10);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.overlay);
                                                        final List listO2 = e.h.o(Integer.valueOf(R.string.p_cpu), Integer.valueOf(R.string.p_temp), Integer.valueOf(R.string.p_cores), Integer.valueOf(R.string.p_ram), Integer.valueOf(R.string.p_gpu), Integer.valueOf(R.string.p_bat));
                                                        final List listO3 = e.h.o(1, 2, 4, 8, 16, 32);
                                                        final Y0 y3 = new Y0(c0048y2, 17);
                                                        final Y0 y4 = new Y0(c0048y2, 18);
                                                        final TextView textView3 = new TextView(mainActivity2);
                                                        textView3.setTextSize(16.0f);
                                                        textView3.setMinHeight(i22);
                                                        textView3.setGravity(16);
                                                        textView3.setTextColor(r1.f464n);
                                                        L.B(listO3, textView3, mainActivity2, y3, listO2);
                                                        textView3.setOnClickListener(new View.OnClickListener() { // from class: b.a1
                                                            @Override // android.view.View.OnClickListener
                                                            public final void onClick(View view4) {
                                                                final Y0 y5;
                                                                final List list = listO3;
                                                                int size = list.size();
                                                                boolean[] zArr = new boolean[size];
                                                                int i24 = 0;
                                                                while (true) {
                                                                    y5 = y3;
                                                                    if (i24 >= size) {
                                                                        break;
                                                                    }
                                                                    zArr[i24] = (((Number) y5.a()).intValue() & ((Number) list.get(i24)).intValue()) != 0;
                                                                    i24++;
                                                                }
                                                                final MainActivity mainActivity3 = mainActivity2;
                                                                AlertDialog.Builder title = new AlertDialog.Builder(mainActivity3).setTitle(R.string.s_overlay_parts);
                                                                final List list2 = listO2;
                                                                ArrayList arrayList3 = new ArrayList(e.i.r(list2, 10));
                                                                Iterator it = list2.iterator();
                                                                while (it.hasNext()) {
                                                                    arrayList3.add(mainActivity3.getString(((Number) it.next()).intValue()));
                                                                }
                                                                CharSequence[] charSequenceArr = (CharSequence[]) arrayList3.toArray(new String[0]);
                                                                final Y0 y6 = y4;
                                                                final TextView textView4 = textView3;
                                                                AlertDialog alertDialogShow = title.setMultiChoiceItems(charSequenceArr, zArr, new DialogInterface.OnMultiChoiceClickListener() { // from class: b.c1
                                                                    @Override // android.content.DialogInterface.OnMultiChoiceClickListener
                                                                    public final void onClick(DialogInterface dialogInterface, int i25, boolean z) {
                                                                        int iIntValue;
                                                                        Y0 y7 = y5;
                                                                        List list3 = list;
                                                                        if (z) {
                                                                            iIntValue = ((Number) list3.get(i25)).intValue() | ((Number) y7.a()).intValue();
                                                                        } else {
                                                                            iIntValue = (~((Number) list3.get(i25)).intValue()) & ((Number) y7.a()).intValue();
                                                                        }
                                                                        y6.b(Integer.valueOf(iIntValue));
                                                                        TextView textView5 = textView4;
                                                                        List list4 = list2;
                                                                        MainActivity mainActivity4 = mainActivity3;
                                                                        L.B(list3, textView5, mainActivity4, y7, list4);
                                                                        mainActivity4.d();
                                                                        Context context = W0.f183a;
                                                                        W0.e();
                                                                    }
                                                                }).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                                int i25 = r1.f453a;
                                                                j.d.b(alertDialogShow);
                                                                r1.d(alertDialogShow);
                                                            }
                                                        });
                                                        linearLayout.addView(textView3);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top, e.h.o(0, 1, 3, 5, 8, 10), new C0014h(18), new Y0(c0048y2, 19), new Y0(c0048y2, 20));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top_by, e.h.o(0, 1), new C0010f(mainActivity2, 8), new Y0(c0048y2, 0), new Y0(c0048y2, 1));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_size, e.h.o(70, 85, 100, 115, 130, 150), new C0014h(14), new Y0(c0048y2, 2), new Y0(c0048y2, 3));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_width, e.h.o(150, 184, 230), new C0010f(mainActivity2, 9), new Y0(c0048y2, 4), new Y0(c0048y2, 5));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_alpha, e.h.o(100, 85, 70, 50, 30), new C0014h(16), new Y0(c0048y2, 7), new Y0(c0048y2, 8));
                                                        final i.l y5 = new Y0(c0048y2, 9);
                                                        Switch r2 = new Switch(mainActivity2);
                                                        r2.setText(R.string.s_overlay_lock);
                                                        r2.setTextSize(16.0f);
                                                        r2.setTextColor(r1.f464n);
                                                        r2.setMinHeight(i22);
                                                        r2.setChecked(c0048y2.u.b(fVarArr[19]).booleanValue());
                                                        r2.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y5.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r2);
                                                        final i.l y6 = new Y0(c0048y2, 10);
                                                        Switch r3 = new Switch(mainActivity2);
                                                        r3.setText(R.string.s_overlay_through);
                                                        r3.setTextSize(16.0f);
                                                        r3.setTextColor(r1.f464n);
                                                        r3.setMinHeight(i22);
                                                        r3.setChecked(c0048y2.f540p.b(fVarArr[14]).booleanValue());
                                                        r3.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y6.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r3);
                                                        AlertDialog.Builder title = new AlertDialog.Builder(mainActivity2).setTitle(R.string.settings);
                                                        ScrollView scrollView = new ScrollView(mainActivity2);
                                                        scrollView.addView(linearLayout);
                                                        AlertDialog alertDialogShow = title.setView(scrollView).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow);
                                                        r1.d(alertDialogShow);
                                                        lVar.f678b = alertDialogShow;
                                                    } else if (itemId == R.id.about) {
                                                        String str4 = mainActivity2.getPackageManager().getPackageInfo(mainActivity2.getPackageName(), 0).versionName;
                                                        TextView textView4 = new TextView(mainActivity2);
                                                        textView4.setText(Html.fromHtml(mainActivity2.getString(R.string.about_text, str4), 0));
                                                        textView4.setMovementMethod(LinkMovementMethod.getInstance());
                                                        int i24 = r1.f453a;
                                                        textView4.setLinkTextColor(r1.f453a);
                                                        textView4.setTextColor(r1.f465o);
                                                        textView4.setPadding(mainActivity2.j(24.0f), mainActivity2.j(8.0f), mainActivity2.j(24.0f), 0);
                                                        textView4.setTextSize(15.0f);
                                                        AlertDialog alertDialogShow2 = new AlertDialog.Builder(mainActivity2).setTitle(R.string.app_name).setView(textView4).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow2);
                                                        r1.d(alertDialogShow2);
                                                    }
                                                    return true;
                                                }
                                                j.d.e(mainActivity2, "a");
                                                float f7 = mainActivity2.getResources().getDisplayMetrics().density;
                                                LinearLayout linearLayout2 = new LinearLayout(mainActivity2);
                                                linearLayout2.setOrientation(1);
                                                int i25 = (int) (22.0f * f7);
                                                linearLayout2.setPadding(i25, i25, i25, (int) (8.0f * f7));
                                                TextView textView5 = new TextView(mainActivity2);
                                                textView5.setText(R.string.dev_title);
                                                textView5.setTextSize(20.0f);
                                                int i26 = r1.f453a;
                                                textView5.setTypeface(r1.C);
                                                textView5.setTextColor(r1.f464n);
                                                linearLayout2.addView(textView5);
                                                TextView textView6 = new TextView(mainActivity2);
                                                textView6.setText(R.string.dev_hint);
                                                textView6.setTextSize(12.0f);
                                                textView6.setTextColor(r1.f466p);
                                                textView6.setPadding(0, (int) (2.0f * f7), 0, (int) (4.0f * f7));
                                                linearLayout2.addView(textView6);
                                                LinearLayout linearLayout3 = new LinearLayout(mainActivity2);
                                                linearLayout3.setOrientation(1);
                                                TextView textView7 = new TextView(mainActivity2);
                                                textView7.setText(R.string.ch_collecting);
                                                textView7.setTextSize(13.0f);
                                                textView7.setTextColor(r1.f465o);
                                                int i27 = (int) (12.0f * f7);
                                                textView7.setPadding(0, i27, 0, i27);
                                                linearLayout3.addView(textView7);
                                                linearLayout2.addView(linearLayout3);
                                                j.l lVar2 = new j.l(0);
                                                lVar2.f678b = e.o.f629a;
                                                AlertDialog.Builder builder = new AlertDialog.Builder(mainActivity2);
                                                ScrollView scrollView2 = new ScrollView(mainActivity2);
                                                scrollView2.addView(linearLayout2);
                                                AlertDialog alertDialogCreate = builder.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.copy_all, (DialogInterface.OnClickListener) null).create();
                                                alertDialogCreate.show();
                                                r1.d(alertDialogCreate);
                                                alertDialogCreate.getButton(-3).setOnClickListener(new ViewOnClickListenerC0030p(lVar2, mainActivity2, i19));
                                                Context context = W0.f183a;
                                                W0.b(new C0032q(mainActivity2, W0.f191j, alertDialogCreate, lVar2, linearLayout3, f7), "getprop | grep -F -e '" + e.g.v(A.f0a, "]' -e '", null, null, new C0014h(i18), 30) + "]'; echo @; cat /proc/version 2>/dev/null; echo @; cat /proc/cpuinfo 2>/dev/null; echo @; grep -sH '' /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_max_freq /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_min_freq /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; echo @; getenforce 2>/dev/null; echo @; grep -sH '' /sys/class/power_supply/battery/charge_full /sys/class/power_supply/battery/charge_full_design /sys/class/power_supply/battery/cycle_count /sys/class/power_supply/bms/charge_full /sys/class/power_supply/bms/charge_full_design; echo @; grep -sH '' /sys/class/thermal/thermal_zone*/type /sys/class/thermal/thermal_zone*/temp; echo @; ls /sys/block 2>/dev/null; echo @; cat /sys/block/zram0/comp_algorithm /sys/block/zram0/disksize 2>/dev/null");
                                            }
                                            return true;
                                        }
                                    });
                                    popupMenu.show();
                                    return;
                                default:
                                    int i15 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                            }
                        }
                    });
                    final int i10 = 6;
                    findViewById(R.id.btnMore).setOnClickListener(new View.OnClickListener(this) { // from class: b.a0

                        /* JADX INFO: renamed from: b, reason: collision with root package name */
                        public final /* synthetic */ MainActivity f210b;

                        {
                            this.f210b = this;
                        }

                        /* JADX WARN: Multi-variable type inference failed */
                        /* JADX WARN: Type inference fix 'apply assigned field type' failed
                        java.lang.UnsupportedOperationException: ArgType.getObject(), call class: class jadx.core.dex.instructions.args.ArgType$UnknownArg
                        	at jadx.core.dex.instructions.args.ArgType.getObject(ArgType.java:596)
                        	at jadx.core.dex.attributes.nodes.ClassTypeVarsAttr.getTypeVarsMapFor(ClassTypeVarsAttr.java:35)
                        	at jadx.core.dex.nodes.utils.TypeUtils.replaceClassGenerics(TypeUtils.java:177)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.insertExplicitUseCast(FixTypesVisitor.java:397)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.tryFieldTypeWithNewCasts(FixTypesVisitor.java:359)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.applyFieldType(FixTypesVisitor.java:309)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.visit(FixTypesVisitor.java:94)
                         */
                        @Override // android.view.View.OnClickListener
                        public final void onClick(View view2) {
                            Object[] objArr = 0;
                            final MainActivity mainActivity = this.f210b;
                            switch (i10) {
                                case 0:
                                    int i11 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                                case 1:
                                    int i12 = MainActivity.K;
                                    g.a aVar = p1.f430h;
                                    C0048y0 c0048y0 = mainActivity.f633a;
                                    if (c0048y0 != null) {
                                        mainActivity.r((p1) aVar.get((c0048y0.g().ordinal() + 1) % aVar.a()));
                                        return;
                                    } else {
                                        j.d.g("prefs");
                                        throw null;
                                    }
                                case 2:
                                    View view3 = mainActivity.f640i;
                                    if (view3 != null) {
                                        mainActivity.p(view3.getVisibility() != 0);
                                        return;
                                    } else {
                                        j.d.g("searchBox");
                                        throw null;
                                    }
                                case 3:
                                    int i13 = MainActivity.K;
                                    mainActivity.p(false);
                                    return;
                                case 4:
                                    mainActivity.D = !mainActivity.D;
                                    mainActivity.t();
                                    if (mainActivity.D) {
                                        return;
                                    }
                                    mainActivity.n(false);
                                    return;
                                case 5:
                                    int i14 = MainActivity.K;
                                    if (OverlayService.f649h != null) {
                                        j.d.e(mainActivity, "ctx");
                                        mainActivity.stopService(new Intent(mainActivity, (Class<?>) OverlayService.class));
                                    } else {
                                        mainActivity.q();
                                    }
                                    ImageButton imageButton3 = mainActivity.f639h;
                                    if (imageButton3 != null) {
                                        imageButton3.postDelayed(new RunnableC0009e0(objArr == true ? 1 : 0, mainActivity), 300L);
                                        return;
                                    } else {
                                        j.d.g("btnOverlay");
                                        throw null;
                                    }
                                case 6:
                                    int i15 = MainActivity.K;
                                    j.d.b(view2);
                                    mainActivity.getClass();
                                    PopupMenu popupMenu = new PopupMenu(mainActivity, view2, 8388613);
                                    popupMenu.getMenuInflater().inflate(R.menu.main, popupMenu.getMenu());
                                    Q q2 = RecordService.k;
                                    if (q2 != null) {
                                        MenuItem menuItemFindItem = popupMenu.getMenu().findItem(R.id.record_stop);
                                        menuItemFindItem.setVisible(true);
                                        menuItemFindItem.setTitle(mainActivity.getString(R.string.rec_stop_named, (String) q2.f159c));
                                    }
                                    popupMenu.setOnMenuItemClickListener(new PopupMenu.OnMenuItemClickListener() { // from class: b.h0
                                        @Override // android.widget.PopupMenu.OnMenuItemClickListener
                                        public final boolean onMenuItemClick(MenuItem menuItem) {
                                            int i16 = 5;
                                            int i17 = 20;
                                            int i18 = 10;
                                            int i19 = 4;
                                            int i110 = 0;
                                            int i111 = MainActivity.K;
                                            int itemId = menuItem.getItemId();
                                            final MainActivity mainActivity2 = mainActivity;
                                            if (itemId == R.id.root) {
                                                mainActivity2.o();
                                            } else {
                                                if (itemId != R.id.device) {
                                                    if (itemId == R.id.copy_summary) {
                                                        i1 i1Var = W0.f191j;
                                                        if (i1Var != null) {
                                                            String string2 = mainActivity2.getString(R.string.app_name);
                                                            j.d.d(string2, "getString(...)");
                                                            C0048y0 c0048y1 = mainActivity2.f633a;
                                                            if (c0048y1 == null) {
                                                                j.d.g("prefs");
                                                                throw null;
                                                            }
                                                            final boolean zC = c0048y1.c();
                                                            StringBuilder sb = new StringBuilder("DroidTop · ");
                                                            Locale locale = Locale.ROOT;
                                                            sb.append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", locale).format(new Date()));
                                                            sb.append(" · ");
                                                            sb.append(Build.MODEL);
                                                            sb.append('\n');
                                                            float f = i1Var.f309c;
                                                            String str = "—";
                                                            String strConcat = Float.isNaN(f) ? "—" : L.s(f).concat("%");
                                                            float f2 = i1Var.f316l;
                                                            if (!Float.isNaN(f2)) {
                                                                Object[] objArrCopyOf = Arrays.copyOf(new Object[]{Float.valueOf(f2)}, 1);
                                                                str = String.format(locale, "%.0f°C", Arrays.copyOf(objArrCopyOf, objArrCopyOf.length));
                                                            }
                                                            String str2 = str;
                                                            ArrayList arrayList = i1Var.f308b;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cpu, strConcat, str2, Integer.valueOf(arrayList.size())));
                                                            sb.append('\n');
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cores, e.g.v(arrayList, " ", null, null, new C0014h(i17), 30)));
                                                            sb.append('\n');
                                                            long j2 = i1Var.f310d;
                                                            long j3 = j2 - i1Var.f311e;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_mem, L.N(mainActivity2, j3), L.N(mainActivity2, j2), L.s((j3 * 100.0f) / d.f.d(j2, 1L))));
                                                            long j4 = i1Var.f312g;
                                                            if (j4 > 0) {
                                                                sb.append(" · ");
                                                                sb.append(L.Q(mainActivity2, R.string.sum_swap, L.N(mainActivity2, j4 - i1Var.f313h), L.N(mainActivity2, j4)));
                                                            }
                                                            sb.append('\n');
                                                            C c2 = i1Var.f318n;
                                                            if (c2 != null) {
                                                                float f3 = c2.f25a;
                                                                Float fValueOf = Float.valueOf(f3);
                                                                if (Float.isNaN(f3)) {
                                                                    fValueOf = null;
                                                                }
                                                                String strConcat2 = fValueOf != null ? L.s(fValueOf.floatValue()).concat("%") : null;
                                                                int i112 = c2.f26b;
                                                                Integer numValueOf = Integer.valueOf(i112);
                                                                if (i112 <= 0) {
                                                                    numValueOf = null;
                                                                }
                                                                String str3 = numValueOf != null ? numValueOf.intValue() + " MHz" : null;
                                                                float f4 = c2.f29e;
                                                                Float fValueOf2 = Float.valueOf(f4);
                                                                if (Float.isNaN(f4)) {
                                                                    fValueOf2 = null;
                                                                }
                                                                ArrayList arrayListP = e.h.p(c2.f28d, strConcat2, str3, fValueOf2 != null ? L.P(fValueOf2.floatValue()) : null);
                                                                sb.append("GPU: ");
                                                                sb.append(e.g.v(arrayListP, " · ", null, null, null, 62));
                                                                sb.append('\n');
                                                            }
                                                            C0008e c0008e = i1Var.f319o;
                                                            if (c0008e != null) {
                                                                Integer numValueOf2 = Integer.valueOf(c0008e.f245a);
                                                                float f5 = c0008e.f;
                                                                sb.append(L.Q(mainActivity2, R.string.sum_battery, numValueOf2, f5 < 10.0f ? L.f("%.2f W", Float.valueOf(f5)) : L.f("%.1f W", Float.valueOf(f5)), L.Q(mainActivity2, c0008e.f246b ? R.string.b_charging : R.string.b_discharging, new Object[0]), L.P(c0008e.f250g)));
                                                                sb.append('\n');
                                                            }
                                                            float[] fArr = i1Var.f314i;
                                                            if (fArr != null) {
                                                                sb.append(L.Q(mainActivity2, R.string.sum_load, L.f("%.2f", Float.valueOf(fArr[0])), L.f("%.2f", Float.valueOf(fArr[1])), L.f("%.2f", Float.valueOf(fArr[2]))));
                                                                sb.append(" · ");
                                                            }
                                                            ArrayList arrayList2 = i1Var.k;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_tasks, Integer.valueOf(arrayList2.size()), Integer.valueOf(i1Var.f321q)));
                                                            sb.append('\n');
                                                            List<C0050z0> listO = n.e.o(n.e.n(new n.i(new C0044w0((n.d) new C0025m0(arrayList2), true, new i.l() { // from class: b.m1
                                                                @Override // i.l
                                                                public final Object b(Object obj) {
                                                                    C0050z0 c0050z0 = (C0050z0) obj;
                                                                    j.d.e(c0050z0, "it");
                                                                    return Boolean.valueOf(zC || !c0050z0.a());
                                                                }
                                                            }), new C0049z(15), 0), 10));
                                                            if (!listO.isEmpty()) {
                                                                sb.append('\n');
                                                                sb.append(L.Q(mainActivity2, R.string.sum_top, Integer.valueOf(listO.size())));
                                                                sb.append('\n');
                                                                for (C0050z0 c0050z0 : listO) {
                                                                    sb.append(String.format(Locale.ROOT, "%7d  %6s%%  %6s  %s", Arrays.copyOf(new Object[]{Integer.valueOf(c0050z0.f544a), L.s(c0050z0.f558q), L.M(c0050z0.k), c0050z0.f555n}, 4)));
                                                                    sb.append('\n');
                                                                }
                                                            }
                                                            String string3 = sb.toString();
                                                            j.d.d(string3, "toString(...)");
                                                            String string4 = o.g.T(string3).toString();
                                                            j.d.e(string4, "text");
                                                            ((ClipboardManager) mainActivity2.getSystemService(ClipboardManager.class)).setPrimaryClip(ClipData.newPlainText(string2, string4));
                                                            if (Build.VERSION.SDK_INT < 33) {
                                                                Toast.makeText(mainActivity2, R.string.copied, 0).show();
                                                            }
                                                        }
                                                    } else if (itemId == R.id.record_stop) {
                                                        Q q3 = RecordService.k;
                                                        j.d.e(mainActivity2, "ctx");
                                                        mainActivity2.startService(new Intent(mainActivity2, (Class<?>) RecordService.class).setAction("stop"));
                                                    } else if (itemId == R.id.settings) {
                                                        C0048y0 c0048y2 = mainActivity2.f633a;
                                                        if (c0048y2 == null) {
                                                            j.d.g("prefs");
                                                            throw null;
                                                        }
                                                        float f6 = mainActivity2.getResources().getDisplayMetrics().density;
                                                        LinearLayout linearLayout = new LinearLayout(mainActivity2);
                                                        linearLayout.setOrientation(1);
                                                        int i20 = (int) (20 * f6);
                                                        int i21 = (int) (8 * f6);
                                                        linearLayout.setPadding(i20, i21, i20, i21);
                                                        j.l lVar = new j.l(0);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_appearance);
                                                        TextView textView2 = new TextView(mainActivity2);
                                                        textView2.setText(mainActivity2.getString(R.string.s_theme) + ": " + mainActivity2.getString(c0048y2.g().f431a));
                                                        textView2.setTextSize(16.0f);
                                                        int i22 = (int) (((float) 48) * f6);
                                                        textView2.setMinHeight(i22);
                                                        textView2.setGravity(16);
                                                        int i23 = r1.f453a;
                                                        textView2.setTextColor(r1.f464n);
                                                        textView2.setOnClickListener(new ViewOnClickListenerC0030p(lVar, mainActivity2, 1));
                                                        linearLayout.addView(textView2);
                                                        g.a aVar2 = c.f.f592e;
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_haptics, e.g.C(e.h.n(aVar2)), new e1(mainActivity2, e.h.o(Integer.valueOf(R.string.hap_off), Integer.valueOf(R.string.hap_light), Integer.valueOf(R.string.hap_medium), Integer.valueOf(R.string.hap_strong)), 1), new C0014h(15), new C0026n(i16, aVar2));
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_list);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_interval, e.h.o(1000, 2000, 3000, 5000, 10000), new C0010f(mainActivity2, i18), new Y0(c0048y2, 11), new Y0(c0048y2, 12));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_font, e.h.o(8, 10, 11, 12, 13, 14, 16, 18, 20, 24), new C0014h(17), new Y0(c0048y2, 14), new Y0(c0048y2, 15));
                                                        final i.l y0 = new Y0(c0048y2, 6);
                                                        Switch r8 = new Switch(mainActivity2);
                                                        r8.setText(R.string.view_table);
                                                        r8.setTextSize(16.0f);
                                                        r8.setTextColor(r1.f464n);
                                                        r8.setMinHeight(i22);
                                                        r8.setChecked(c0048y2.e());
                                                        r8.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y0.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r8);
                                                        final i.l y1 = new Y0(c0048y2, 13);
                                                        Switch r9 = new Switch(mainActivity2);
                                                        r9.setText(R.string.s_kernel);
                                                        r9.setTextSize(16.0f);
                                                        r9.setTextColor(r1.f464n);
                                                        r9.setMinHeight(i22);
                                                        r9.setChecked(c0048y2.c());
                                                        r9.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y1.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r9);
                                                        final i.l y2 = new Y0(c0048y2, 16);
                                                        Switch r10 = new Switch(mainActivity2);
                                                        r10.setText(R.string.s_labels);
                                                        r10.setTextSize(16.0f);
                                                        r10.setTextColor(r1.f464n);
                                                        r10.setMinHeight(i22);
                                                        j.f[] fVarArr = C0048y0.x;
                                                        r10.setChecked(c0048y2.f.b(fVarArr[4]).booleanValue());
                                                        r10.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y2.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r10);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.overlay);
                                                        final List listO2 = e.h.o(Integer.valueOf(R.string.p_cpu), Integer.valueOf(R.string.p_temp), Integer.valueOf(R.string.p_cores), Integer.valueOf(R.string.p_ram), Integer.valueOf(R.string.p_gpu), Integer.valueOf(R.string.p_bat));
                                                        final List listO3 = e.h.o(1, 2, 4, 8, 16, 32);
                                                        final Y0 y3 = new Y0(c0048y2, 17);
                                                        final Y0 y4 = new Y0(c0048y2, 18);
                                                        final TextView textView3 = new TextView(mainActivity2);
                                                        textView3.setTextSize(16.0f);
                                                        textView3.setMinHeight(i22);
                                                        textView3.setGravity(16);
                                                        textView3.setTextColor(r1.f464n);
                                                        L.B(listO3, textView3, mainActivity2, y3, listO2);
                                                        textView3.setOnClickListener(new View.OnClickListener() { // from class: b.a1
                                                            @Override // android.view.View.OnClickListener
                                                            public final void onClick(View view4) {
                                                                final Y0 y5;
                                                                final List list = listO3;
                                                                int size = list.size();
                                                                boolean[] zArr = new boolean[size];
                                                                int i24 = 0;
                                                                while (true) {
                                                                    y5 = y3;
                                                                    if (i24 >= size) {
                                                                        break;
                                                                    }
                                                                    zArr[i24] = (((Number) y5.a()).intValue() & ((Number) list.get(i24)).intValue()) != 0;
                                                                    i24++;
                                                                }
                                                                final MainActivity mainActivity3 = mainActivity2;
                                                                AlertDialog.Builder title = new AlertDialog.Builder(mainActivity3).setTitle(R.string.s_overlay_parts);
                                                                final List list2 = listO2;
                                                                ArrayList arrayList3 = new ArrayList(e.i.r(list2, 10));
                                                                Iterator it = list2.iterator();
                                                                while (it.hasNext()) {
                                                                    arrayList3.add(mainActivity3.getString(((Number) it.next()).intValue()));
                                                                }
                                                                CharSequence[] charSequenceArr = (CharSequence[]) arrayList3.toArray(new String[0]);
                                                                final Y0 y6 = y4;
                                                                final TextView textView4 = textView3;
                                                                AlertDialog alertDialogShow = title.setMultiChoiceItems(charSequenceArr, zArr, new DialogInterface.OnMultiChoiceClickListener() { // from class: b.c1
                                                                    @Override // android.content.DialogInterface.OnMultiChoiceClickListener
                                                                    public final void onClick(DialogInterface dialogInterface, int i25, boolean z) {
                                                                        int iIntValue;
                                                                        Y0 y7 = y5;
                                                                        List list3 = list;
                                                                        if (z) {
                                                                            iIntValue = ((Number) list3.get(i25)).intValue() | ((Number) y7.a()).intValue();
                                                                        } else {
                                                                            iIntValue = (~((Number) list3.get(i25)).intValue()) & ((Number) y7.a()).intValue();
                                                                        }
                                                                        y6.b(Integer.valueOf(iIntValue));
                                                                        TextView textView5 = textView4;
                                                                        List list4 = list2;
                                                                        MainActivity mainActivity4 = mainActivity3;
                                                                        L.B(list3, textView5, mainActivity4, y7, list4);
                                                                        mainActivity4.d();
                                                                        Context context = W0.f183a;
                                                                        W0.e();
                                                                    }
                                                                }).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                                int i25 = r1.f453a;
                                                                j.d.b(alertDialogShow);
                                                                r1.d(alertDialogShow);
                                                            }
                                                        });
                                                        linearLayout.addView(textView3);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top, e.h.o(0, 1, 3, 5, 8, 10), new C0014h(18), new Y0(c0048y2, 19), new Y0(c0048y2, 20));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top_by, e.h.o(0, 1), new C0010f(mainActivity2, 8), new Y0(c0048y2, 0), new Y0(c0048y2, 1));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_size, e.h.o(70, 85, 100, 115, 130, 150), new C0014h(14), new Y0(c0048y2, 2), new Y0(c0048y2, 3));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_width, e.h.o(150, 184, 230), new C0010f(mainActivity2, 9), new Y0(c0048y2, 4), new Y0(c0048y2, 5));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_alpha, e.h.o(100, 85, 70, 50, 30), new C0014h(16), new Y0(c0048y2, 7), new Y0(c0048y2, 8));
                                                        final i.l y5 = new Y0(c0048y2, 9);
                                                        Switch r2 = new Switch(mainActivity2);
                                                        r2.setText(R.string.s_overlay_lock);
                                                        r2.setTextSize(16.0f);
                                                        r2.setTextColor(r1.f464n);
                                                        r2.setMinHeight(i22);
                                                        r2.setChecked(c0048y2.u.b(fVarArr[19]).booleanValue());
                                                        r2.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y5.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r2);
                                                        final i.l y6 = new Y0(c0048y2, 10);
                                                        Switch r3 = new Switch(mainActivity2);
                                                        r3.setText(R.string.s_overlay_through);
                                                        r3.setTextSize(16.0f);
                                                        r3.setTextColor(r1.f464n);
                                                        r3.setMinHeight(i22);
                                                        r3.setChecked(c0048y2.f540p.b(fVarArr[14]).booleanValue());
                                                        r3.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y6.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r3);
                                                        AlertDialog.Builder title = new AlertDialog.Builder(mainActivity2).setTitle(R.string.settings);
                                                        ScrollView scrollView = new ScrollView(mainActivity2);
                                                        scrollView.addView(linearLayout);
                                                        AlertDialog alertDialogShow = title.setView(scrollView).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow);
                                                        r1.d(alertDialogShow);
                                                        lVar.f678b = alertDialogShow;
                                                    } else if (itemId == R.id.about) {
                                                        String str4 = mainActivity2.getPackageManager().getPackageInfo(mainActivity2.getPackageName(), 0).versionName;
                                                        TextView textView4 = new TextView(mainActivity2);
                                                        textView4.setText(Html.fromHtml(mainActivity2.getString(R.string.about_text, str4), 0));
                                                        textView4.setMovementMethod(LinkMovementMethod.getInstance());
                                                        int i24 = r1.f453a;
                                                        textView4.setLinkTextColor(r1.f453a);
                                                        textView4.setTextColor(r1.f465o);
                                                        textView4.setPadding(mainActivity2.j(24.0f), mainActivity2.j(8.0f), mainActivity2.j(24.0f), 0);
                                                        textView4.setTextSize(15.0f);
                                                        AlertDialog alertDialogShow2 = new AlertDialog.Builder(mainActivity2).setTitle(R.string.app_name).setView(textView4).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow2);
                                                        r1.d(alertDialogShow2);
                                                    }
                                                    return true;
                                                }
                                                j.d.e(mainActivity2, "a");
                                                float f7 = mainActivity2.getResources().getDisplayMetrics().density;
                                                LinearLayout linearLayout2 = new LinearLayout(mainActivity2);
                                                linearLayout2.setOrientation(1);
                                                int i25 = (int) (22.0f * f7);
                                                linearLayout2.setPadding(i25, i25, i25, (int) (8.0f * f7));
                                                TextView textView5 = new TextView(mainActivity2);
                                                textView5.setText(R.string.dev_title);
                                                textView5.setTextSize(20.0f);
                                                int i26 = r1.f453a;
                                                textView5.setTypeface(r1.C);
                                                textView5.setTextColor(r1.f464n);
                                                linearLayout2.addView(textView5);
                                                TextView textView6 = new TextView(mainActivity2);
                                                textView6.setText(R.string.dev_hint);
                                                textView6.setTextSize(12.0f);
                                                textView6.setTextColor(r1.f466p);
                                                textView6.setPadding(0, (int) (2.0f * f7), 0, (int) (4.0f * f7));
                                                linearLayout2.addView(textView6);
                                                LinearLayout linearLayout3 = new LinearLayout(mainActivity2);
                                                linearLayout3.setOrientation(1);
                                                TextView textView7 = new TextView(mainActivity2);
                                                textView7.setText(R.string.ch_collecting);
                                                textView7.setTextSize(13.0f);
                                                textView7.setTextColor(r1.f465o);
                                                int i27 = (int) (12.0f * f7);
                                                textView7.setPadding(0, i27, 0, i27);
                                                linearLayout3.addView(textView7);
                                                linearLayout2.addView(linearLayout3);
                                                j.l lVar2 = new j.l(0);
                                                lVar2.f678b = e.o.f629a;
                                                AlertDialog.Builder builder = new AlertDialog.Builder(mainActivity2);
                                                ScrollView scrollView2 = new ScrollView(mainActivity2);
                                                scrollView2.addView(linearLayout2);
                                                AlertDialog alertDialogCreate = builder.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.copy_all, (DialogInterface.OnClickListener) null).create();
                                                alertDialogCreate.show();
                                                r1.d(alertDialogCreate);
                                                alertDialogCreate.getButton(-3).setOnClickListener(new ViewOnClickListenerC0030p(lVar2, mainActivity2, i110));
                                                Context context = W0.f183a;
                                                W0.b(new C0032q(mainActivity2, W0.f191j, alertDialogCreate, lVar2, linearLayout3, f7), "getprop | grep -F -e '" + e.g.v(A.f0a, "]' -e '", null, null, new C0014h(i19), 30) + "]'; echo @; cat /proc/version 2>/dev/null; echo @; cat /proc/cpuinfo 2>/dev/null; echo @; grep -sH '' /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_max_freq /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_min_freq /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; echo @; getenforce 2>/dev/null; echo @; grep -sH '' /sys/class/power_supply/battery/charge_full /sys/class/power_supply/battery/charge_full_design /sys/class/power_supply/battery/cycle_count /sys/class/power_supply/bms/charge_full /sys/class/power_supply/bms/charge_full_design; echo @; grep -sH '' /sys/class/thermal/thermal_zone*/type /sys/class/thermal/thermal_zone*/temp; echo @; ls /sys/block 2>/dev/null; echo @; cat /sys/block/zram0/comp_algorithm /sys/block/zram0/disksize 2>/dev/null");
                                            }
                                            return true;
                                        }
                                    });
                                    popupMenu.show();
                                    return;
                                default:
                                    int i16 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                            }
                        }
                    });
                    TextView textView2 = this.f;
                    if (textView2 == null) {
                        j.d.g("modeChip");
                        throw null;
                    }
                    final int i11 = 7;
                    textView2.setOnClickListener(new View.OnClickListener(this) { // from class: b.a0

                        /* JADX INFO: renamed from: b, reason: collision with root package name */
                        public final /* synthetic */ MainActivity f210b;

                        {
                            this.f210b = this;
                        }

                        /* JADX WARN: Multi-variable type inference failed */
                        /* JADX WARN: Type inference fix 'apply assigned field type' failed
                        java.lang.UnsupportedOperationException: ArgType.getObject(), call class: class jadx.core.dex.instructions.args.ArgType$UnknownArg
                        	at jadx.core.dex.instructions.args.ArgType.getObject(ArgType.java:596)
                        	at jadx.core.dex.attributes.nodes.ClassTypeVarsAttr.getTypeVarsMapFor(ClassTypeVarsAttr.java:35)
                        	at jadx.core.dex.nodes.utils.TypeUtils.replaceClassGenerics(TypeUtils.java:177)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.insertExplicitUseCast(FixTypesVisitor.java:397)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.tryFieldTypeWithNewCasts(FixTypesVisitor.java:359)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.applyFieldType(FixTypesVisitor.java:309)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.visit(FixTypesVisitor.java:94)
                         */
                        @Override // android.view.View.OnClickListener
                        public final void onClick(View view2) {
                            Object[] objArr = 0;
                            final MainActivity mainActivity = this.f210b;
                            switch (i11) {
                                case 0:
                                    int i12 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                                case 1:
                                    int i13 = MainActivity.K;
                                    g.a aVar = p1.f430h;
                                    C0048y0 c0048y0 = mainActivity.f633a;
                                    if (c0048y0 != null) {
                                        mainActivity.r((p1) aVar.get((c0048y0.g().ordinal() + 1) % aVar.a()));
                                        return;
                                    } else {
                                        j.d.g("prefs");
                                        throw null;
                                    }
                                case 2:
                                    View view3 = mainActivity.f640i;
                                    if (view3 != null) {
                                        mainActivity.p(view3.getVisibility() != 0);
                                        return;
                                    } else {
                                        j.d.g("searchBox");
                                        throw null;
                                    }
                                case 3:
                                    int i14 = MainActivity.K;
                                    mainActivity.p(false);
                                    return;
                                case 4:
                                    mainActivity.D = !mainActivity.D;
                                    mainActivity.t();
                                    if (mainActivity.D) {
                                        return;
                                    }
                                    mainActivity.n(false);
                                    return;
                                case 5:
                                    int i15 = MainActivity.K;
                                    if (OverlayService.f649h != null) {
                                        j.d.e(mainActivity, "ctx");
                                        mainActivity.stopService(new Intent(mainActivity, (Class<?>) OverlayService.class));
                                    } else {
                                        mainActivity.q();
                                    }
                                    ImageButton imageButton3 = mainActivity.f639h;
                                    if (imageButton3 != null) {
                                        imageButton3.postDelayed(new RunnableC0009e0(objArr == true ? 1 : 0, mainActivity), 300L);
                                        return;
                                    } else {
                                        j.d.g("btnOverlay");
                                        throw null;
                                    }
                                case 6:
                                    int i16 = MainActivity.K;
                                    j.d.b(view2);
                                    mainActivity.getClass();
                                    PopupMenu popupMenu = new PopupMenu(mainActivity, view2, 8388613);
                                    popupMenu.getMenuInflater().inflate(R.menu.main, popupMenu.getMenu());
                                    Q q2 = RecordService.k;
                                    if (q2 != null) {
                                        MenuItem menuItemFindItem = popupMenu.getMenu().findItem(R.id.record_stop);
                                        menuItemFindItem.setVisible(true);
                                        menuItemFindItem.setTitle(mainActivity.getString(R.string.rec_stop_named, (String) q2.f159c));
                                    }
                                    popupMenu.setOnMenuItemClickListener(new PopupMenu.OnMenuItemClickListener() { // from class: b.h0
                                        @Override // android.widget.PopupMenu.OnMenuItemClickListener
                                        public final boolean onMenuItemClick(MenuItem menuItem) {
                                            int i17 = 5;
                                            int i18 = 20;
                                            int i19 = 10;
                                            int i110 = 4;
                                            int i111 = 0;
                                            int i112 = MainActivity.K;
                                            int itemId = menuItem.getItemId();
                                            final MainActivity mainActivity2 = mainActivity;
                                            if (itemId == R.id.root) {
                                                mainActivity2.o();
                                            } else {
                                                if (itemId != R.id.device) {
                                                    if (itemId == R.id.copy_summary) {
                                                        i1 i1Var = W0.f191j;
                                                        if (i1Var != null) {
                                                            String string2 = mainActivity2.getString(R.string.app_name);
                                                            j.d.d(string2, "getString(...)");
                                                            C0048y0 c0048y1 = mainActivity2.f633a;
                                                            if (c0048y1 == null) {
                                                                j.d.g("prefs");
                                                                throw null;
                                                            }
                                                            final boolean zC = c0048y1.c();
                                                            StringBuilder sb = new StringBuilder("DroidTop · ");
                                                            Locale locale = Locale.ROOT;
                                                            sb.append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", locale).format(new Date()));
                                                            sb.append(" · ");
                                                            sb.append(Build.MODEL);
                                                            sb.append('\n');
                                                            float f = i1Var.f309c;
                                                            String str = "—";
                                                            String strConcat = Float.isNaN(f) ? "—" : L.s(f).concat("%");
                                                            float f2 = i1Var.f316l;
                                                            if (!Float.isNaN(f2)) {
                                                                Object[] objArrCopyOf = Arrays.copyOf(new Object[]{Float.valueOf(f2)}, 1);
                                                                str = String.format(locale, "%.0f°C", Arrays.copyOf(objArrCopyOf, objArrCopyOf.length));
                                                            }
                                                            String str2 = str;
                                                            ArrayList arrayList = i1Var.f308b;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cpu, strConcat, str2, Integer.valueOf(arrayList.size())));
                                                            sb.append('\n');
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cores, e.g.v(arrayList, " ", null, null, new C0014h(i18), 30)));
                                                            sb.append('\n');
                                                            long j2 = i1Var.f310d;
                                                            long j3 = j2 - i1Var.f311e;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_mem, L.N(mainActivity2, j3), L.N(mainActivity2, j2), L.s((j3 * 100.0f) / d.f.d(j2, 1L))));
                                                            long j4 = i1Var.f312g;
                                                            if (j4 > 0) {
                                                                sb.append(" · ");
                                                                sb.append(L.Q(mainActivity2, R.string.sum_swap, L.N(mainActivity2, j4 - i1Var.f313h), L.N(mainActivity2, j4)));
                                                            }
                                                            sb.append('\n');
                                                            C c2 = i1Var.f318n;
                                                            if (c2 != null) {
                                                                float f3 = c2.f25a;
                                                                Float fValueOf = Float.valueOf(f3);
                                                                if (Float.isNaN(f3)) {
                                                                    fValueOf = null;
                                                                }
                                                                String strConcat2 = fValueOf != null ? L.s(fValueOf.floatValue()).concat("%") : null;
                                                                int i113 = c2.f26b;
                                                                Integer numValueOf = Integer.valueOf(i113);
                                                                if (i113 <= 0) {
                                                                    numValueOf = null;
                                                                }
                                                                String str3 = numValueOf != null ? numValueOf.intValue() + " MHz" : null;
                                                                float f4 = c2.f29e;
                                                                Float fValueOf2 = Float.valueOf(f4);
                                                                if (Float.isNaN(f4)) {
                                                                    fValueOf2 = null;
                                                                }
                                                                ArrayList arrayListP = e.h.p(c2.f28d, strConcat2, str3, fValueOf2 != null ? L.P(fValueOf2.floatValue()) : null);
                                                                sb.append("GPU: ");
                                                                sb.append(e.g.v(arrayListP, " · ", null, null, null, 62));
                                                                sb.append('\n');
                                                            }
                                                            C0008e c0008e = i1Var.f319o;
                                                            if (c0008e != null) {
                                                                Integer numValueOf2 = Integer.valueOf(c0008e.f245a);
                                                                float f5 = c0008e.f;
                                                                sb.append(L.Q(mainActivity2, R.string.sum_battery, numValueOf2, f5 < 10.0f ? L.f("%.2f W", Float.valueOf(f5)) : L.f("%.1f W", Float.valueOf(f5)), L.Q(mainActivity2, c0008e.f246b ? R.string.b_charging : R.string.b_discharging, new Object[0]), L.P(c0008e.f250g)));
                                                                sb.append('\n');
                                                            }
                                                            float[] fArr = i1Var.f314i;
                                                            if (fArr != null) {
                                                                sb.append(L.Q(mainActivity2, R.string.sum_load, L.f("%.2f", Float.valueOf(fArr[0])), L.f("%.2f", Float.valueOf(fArr[1])), L.f("%.2f", Float.valueOf(fArr[2]))));
                                                                sb.append(" · ");
                                                            }
                                                            ArrayList arrayList2 = i1Var.k;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_tasks, Integer.valueOf(arrayList2.size()), Integer.valueOf(i1Var.f321q)));
                                                            sb.append('\n');
                                                            List<C0050z0> listO = n.e.o(n.e.n(new n.i(new C0044w0((n.d) new C0025m0(arrayList2), true, new i.l() { // from class: b.m1
                                                                @Override // i.l
                                                                public final Object b(Object obj) {
                                                                    C0050z0 c0050z0 = (C0050z0) obj;
                                                                    j.d.e(c0050z0, "it");
                                                                    return Boolean.valueOf(zC || !c0050z0.a());
                                                                }
                                                            }), new C0049z(15), 0), 10));
                                                            if (!listO.isEmpty()) {
                                                                sb.append('\n');
                                                                sb.append(L.Q(mainActivity2, R.string.sum_top, Integer.valueOf(listO.size())));
                                                                sb.append('\n');
                                                                for (C0050z0 c0050z0 : listO) {
                                                                    sb.append(String.format(Locale.ROOT, "%7d  %6s%%  %6s  %s", Arrays.copyOf(new Object[]{Integer.valueOf(c0050z0.f544a), L.s(c0050z0.f558q), L.M(c0050z0.k), c0050z0.f555n}, 4)));
                                                                    sb.append('\n');
                                                                }
                                                            }
                                                            String string3 = sb.toString();
                                                            j.d.d(string3, "toString(...)");
                                                            String string4 = o.g.T(string3).toString();
                                                            j.d.e(string4, "text");
                                                            ((ClipboardManager) mainActivity2.getSystemService(ClipboardManager.class)).setPrimaryClip(ClipData.newPlainText(string2, string4));
                                                            if (Build.VERSION.SDK_INT < 33) {
                                                                Toast.makeText(mainActivity2, R.string.copied, 0).show();
                                                            }
                                                        }
                                                    } else if (itemId == R.id.record_stop) {
                                                        Q q3 = RecordService.k;
                                                        j.d.e(mainActivity2, "ctx");
                                                        mainActivity2.startService(new Intent(mainActivity2, (Class<?>) RecordService.class).setAction("stop"));
                                                    } else if (itemId == R.id.settings) {
                                                        C0048y0 c0048y2 = mainActivity2.f633a;
                                                        if (c0048y2 == null) {
                                                            j.d.g("prefs");
                                                            throw null;
                                                        }
                                                        float f6 = mainActivity2.getResources().getDisplayMetrics().density;
                                                        LinearLayout linearLayout = new LinearLayout(mainActivity2);
                                                        linearLayout.setOrientation(1);
                                                        int i20 = (int) (20 * f6);
                                                        int i21 = (int) (8 * f6);
                                                        linearLayout.setPadding(i20, i21, i20, i21);
                                                        j.l lVar = new j.l(0);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_appearance);
                                                        TextView textView3 = new TextView(mainActivity2);
                                                        textView3.setText(mainActivity2.getString(R.string.s_theme) + ": " + mainActivity2.getString(c0048y2.g().f431a));
                                                        textView3.setTextSize(16.0f);
                                                        int i22 = (int) (((float) 48) * f6);
                                                        textView3.setMinHeight(i22);
                                                        textView3.setGravity(16);
                                                        int i23 = r1.f453a;
                                                        textView3.setTextColor(r1.f464n);
                                                        textView3.setOnClickListener(new ViewOnClickListenerC0030p(lVar, mainActivity2, 1));
                                                        linearLayout.addView(textView3);
                                                        g.a aVar2 = c.f.f592e;
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_haptics, e.g.C(e.h.n(aVar2)), new e1(mainActivity2, e.h.o(Integer.valueOf(R.string.hap_off), Integer.valueOf(R.string.hap_light), Integer.valueOf(R.string.hap_medium), Integer.valueOf(R.string.hap_strong)), 1), new C0014h(15), new C0026n(i17, aVar2));
                                                        L.E(linearLayout, mainActivity2, f6, R.string.s_list);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_interval, e.h.o(1000, 2000, 3000, 5000, 10000), new C0010f(mainActivity2, i19), new Y0(c0048y2, 11), new Y0(c0048y2, 12));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_font, e.h.o(8, 10, 11, 12, 13, 14, 16, 18, 20, 24), new C0014h(17), new Y0(c0048y2, 14), new Y0(c0048y2, 15));
                                                        final i.l y0 = new Y0(c0048y2, 6);
                                                        Switch r8 = new Switch(mainActivity2);
                                                        r8.setText(R.string.view_table);
                                                        r8.setTextSize(16.0f);
                                                        r8.setTextColor(r1.f464n);
                                                        r8.setMinHeight(i22);
                                                        r8.setChecked(c0048y2.e());
                                                        r8.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y0.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r8);
                                                        final i.l y1 = new Y0(c0048y2, 13);
                                                        Switch r9 = new Switch(mainActivity2);
                                                        r9.setText(R.string.s_kernel);
                                                        r9.setTextSize(16.0f);
                                                        r9.setTextColor(r1.f464n);
                                                        r9.setMinHeight(i22);
                                                        r9.setChecked(c0048y2.c());
                                                        r9.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y1.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r9);
                                                        final i.l y2 = new Y0(c0048y2, 16);
                                                        Switch r10 = new Switch(mainActivity2);
                                                        r10.setText(R.string.s_labels);
                                                        r10.setTextSize(16.0f);
                                                        r10.setTextColor(r1.f464n);
                                                        r10.setMinHeight(i22);
                                                        j.f[] fVarArr = C0048y0.x;
                                                        r10.setChecked(c0048y2.f.b(fVarArr[4]).booleanValue());
                                                        r10.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y2.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r10);
                                                        L.E(linearLayout, mainActivity2, f6, R.string.overlay);
                                                        final List listO2 = e.h.o(Integer.valueOf(R.string.p_cpu), Integer.valueOf(R.string.p_temp), Integer.valueOf(R.string.p_cores), Integer.valueOf(R.string.p_ram), Integer.valueOf(R.string.p_gpu), Integer.valueOf(R.string.p_bat));
                                                        final List listO3 = e.h.o(1, 2, 4, 8, 16, 32);
                                                        final Y0 y3 = new Y0(c0048y2, 17);
                                                        final Y0 y4 = new Y0(c0048y2, 18);
                                                        final TextView textView4 = new TextView(mainActivity2);
                                                        textView4.setTextSize(16.0f);
                                                        textView4.setMinHeight(i22);
                                                        textView4.setGravity(16);
                                                        textView4.setTextColor(r1.f464n);
                                                        L.B(listO3, textView4, mainActivity2, y3, listO2);
                                                        textView4.setOnClickListener(new View.OnClickListener() { // from class: b.a1
                                                            @Override // android.view.View.OnClickListener
                                                            public final void onClick(View view4) {
                                                                final Y0 y5;
                                                                final List list = listO3;
                                                                int size = list.size();
                                                                boolean[] zArr = new boolean[size];
                                                                int i24 = 0;
                                                                while (true) {
                                                                    y5 = y3;
                                                                    if (i24 >= size) {
                                                                        break;
                                                                    }
                                                                    zArr[i24] = (((Number) y5.a()).intValue() & ((Number) list.get(i24)).intValue()) != 0;
                                                                    i24++;
                                                                }
                                                                final MainActivity mainActivity3 = mainActivity2;
                                                                AlertDialog.Builder title = new AlertDialog.Builder(mainActivity3).setTitle(R.string.s_overlay_parts);
                                                                final List list2 = listO2;
                                                                ArrayList arrayList3 = new ArrayList(e.i.r(list2, 10));
                                                                Iterator it = list2.iterator();
                                                                while (it.hasNext()) {
                                                                    arrayList3.add(mainActivity3.getString(((Number) it.next()).intValue()));
                                                                }
                                                                CharSequence[] charSequenceArr = (CharSequence[]) arrayList3.toArray(new String[0]);
                                                                final Y0 y6 = y4;
                                                                final TextView textView5 = textView4;
                                                                AlertDialog alertDialogShow = title.setMultiChoiceItems(charSequenceArr, zArr, new DialogInterface.OnMultiChoiceClickListener() { // from class: b.c1
                                                                    @Override // android.content.DialogInterface.OnMultiChoiceClickListener
                                                                    public final void onClick(DialogInterface dialogInterface, int i25, boolean z) {
                                                                        int iIntValue;
                                                                        Y0 y7 = y5;
                                                                        List list3 = list;
                                                                        if (z) {
                                                                            iIntValue = ((Number) list3.get(i25)).intValue() | ((Number) y7.a()).intValue();
                                                                        } else {
                                                                            iIntValue = (~((Number) list3.get(i25)).intValue()) & ((Number) y7.a()).intValue();
                                                                        }
                                                                        y6.b(Integer.valueOf(iIntValue));
                                                                        TextView textView6 = textView5;
                                                                        List list4 = list2;
                                                                        MainActivity mainActivity4 = mainActivity3;
                                                                        L.B(list3, textView6, mainActivity4, y7, list4);
                                                                        mainActivity4.d();
                                                                        Context context = W0.f183a;
                                                                        W0.e();
                                                                    }
                                                                }).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                                int i25 = r1.f453a;
                                                                j.d.b(alertDialogShow);
                                                                r1.d(alertDialogShow);
                                                            }
                                                        });
                                                        linearLayout.addView(textView4);
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top, e.h.o(0, 1, 3, 5, 8, 10), new C0014h(18), new Y0(c0048y2, 19), new Y0(c0048y2, 20));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_top_by, e.h.o(0, 1), new C0010f(mainActivity2, 8), new Y0(c0048y2, 0), new Y0(c0048y2, 1));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_size, e.h.o(70, 85, 100, 115, 130, 150), new C0014h(14), new Y0(c0048y2, 2), new Y0(c0048y2, 3));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_width, e.h.o(150, 184, 230), new C0010f(mainActivity2, 9), new Y0(c0048y2, 4), new Y0(c0048y2, 5));
                                                        L.x(mainActivity2, linearLayout, f6, R.string.s_overlay_alpha, e.h.o(100, 85, 70, 50, 30), new C0014h(16), new Y0(c0048y2, 7), new Y0(c0048y2, 8));
                                                        final i.l y5 = new Y0(c0048y2, 9);
                                                        Switch r2 = new Switch(mainActivity2);
                                                        r2.setText(R.string.s_overlay_lock);
                                                        r2.setTextSize(16.0f);
                                                        r2.setTextColor(r1.f464n);
                                                        r2.setMinHeight(i22);
                                                        r2.setChecked(c0048y2.u.b(fVarArr[19]).booleanValue());
                                                        r2.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y5.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r2);
                                                        final i.l y6 = new Y0(c0048y2, 10);
                                                        Switch r3 = new Switch(mainActivity2);
                                                        r3.setText(R.string.s_overlay_through);
                                                        r3.setTextSize(16.0f);
                                                        r3.setTextColor(r1.f464n);
                                                        r3.setMinHeight(i22);
                                                        r3.setChecked(c0048y2.f540p.b(fVarArr[14]).booleanValue());
                                                        r3.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y6.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout.addView(r3);
                                                        AlertDialog.Builder title = new AlertDialog.Builder(mainActivity2).setTitle(R.string.settings);
                                                        ScrollView scrollView = new ScrollView(mainActivity2);
                                                        scrollView.addView(linearLayout);
                                                        AlertDialog alertDialogShow = title.setView(scrollView).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow);
                                                        r1.d(alertDialogShow);
                                                        lVar.f678b = alertDialogShow;
                                                    } else if (itemId == R.id.about) {
                                                        String str4 = mainActivity2.getPackageManager().getPackageInfo(mainActivity2.getPackageName(), 0).versionName;
                                                        TextView textView5 = new TextView(mainActivity2);
                                                        textView5.setText(Html.fromHtml(mainActivity2.getString(R.string.about_text, str4), 0));
                                                        textView5.setMovementMethod(LinkMovementMethod.getInstance());
                                                        int i24 = r1.f453a;
                                                        textView5.setLinkTextColor(r1.f453a);
                                                        textView5.setTextColor(r1.f465o);
                                                        textView5.setPadding(mainActivity2.j(24.0f), mainActivity2.j(8.0f), mainActivity2.j(24.0f), 0);
                                                        textView5.setTextSize(15.0f);
                                                        AlertDialog alertDialogShow2 = new AlertDialog.Builder(mainActivity2).setTitle(R.string.app_name).setView(textView5).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow2);
                                                        r1.d(alertDialogShow2);
                                                    }
                                                    return true;
                                                }
                                                j.d.e(mainActivity2, "a");
                                                float f7 = mainActivity2.getResources().getDisplayMetrics().density;
                                                LinearLayout linearLayout2 = new LinearLayout(mainActivity2);
                                                linearLayout2.setOrientation(1);
                                                int i25 = (int) (22.0f * f7);
                                                linearLayout2.setPadding(i25, i25, i25, (int) (8.0f * f7));
                                                TextView textView6 = new TextView(mainActivity2);
                                                textView6.setText(R.string.dev_title);
                                                textView6.setTextSize(20.0f);
                                                int i26 = r1.f453a;
                                                textView6.setTypeface(r1.C);
                                                textView6.setTextColor(r1.f464n);
                                                linearLayout2.addView(textView6);
                                                TextView textView7 = new TextView(mainActivity2);
                                                textView7.setText(R.string.dev_hint);
                                                textView7.setTextSize(12.0f);
                                                textView7.setTextColor(r1.f466p);
                                                textView7.setPadding(0, (int) (2.0f * f7), 0, (int) (4.0f * f7));
                                                linearLayout2.addView(textView7);
                                                LinearLayout linearLayout3 = new LinearLayout(mainActivity2);
                                                linearLayout3.setOrientation(1);
                                                TextView textView8 = new TextView(mainActivity2);
                                                textView8.setText(R.string.ch_collecting);
                                                textView8.setTextSize(13.0f);
                                                textView8.setTextColor(r1.f465o);
                                                int i27 = (int) (12.0f * f7);
                                                textView8.setPadding(0, i27, 0, i27);
                                                linearLayout3.addView(textView8);
                                                linearLayout2.addView(linearLayout3);
                                                j.l lVar2 = new j.l(0);
                                                lVar2.f678b = e.o.f629a;
                                                AlertDialog.Builder builder = new AlertDialog.Builder(mainActivity2);
                                                ScrollView scrollView2 = new ScrollView(mainActivity2);
                                                scrollView2.addView(linearLayout2);
                                                AlertDialog alertDialogCreate = builder.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.copy_all, (DialogInterface.OnClickListener) null).create();
                                                alertDialogCreate.show();
                                                r1.d(alertDialogCreate);
                                                alertDialogCreate.getButton(-3).setOnClickListener(new ViewOnClickListenerC0030p(lVar2, mainActivity2, i111));
                                                Context context = W0.f183a;
                                                W0.b(new C0032q(mainActivity2, W0.f191j, alertDialogCreate, lVar2, linearLayout3, f7), "getprop | grep -F -e '" + e.g.v(A.f0a, "]' -e '", null, null, new C0014h(i110), 30) + "]'; echo @; cat /proc/version 2>/dev/null; echo @; cat /proc/cpuinfo 2>/dev/null; echo @; grep -sH '' /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_max_freq /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_min_freq /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; echo @; getenforce 2>/dev/null; echo @; grep -sH '' /sys/class/power_supply/battery/charge_full /sys/class/power_supply/battery/charge_full_design /sys/class/power_supply/battery/cycle_count /sys/class/power_supply/bms/charge_full /sys/class/power_supply/bms/charge_full_design; echo @; grep -sH '' /sys/class/thermal/thermal_zone*/type /sys/class/thermal/thermal_zone*/temp; echo @; ls /sys/block 2>/dev/null; echo @; cat /sys/block/zram0/comp_algorithm /sys/block/zram0/disksize 2>/dev/null");
                                            }
                                            return true;
                                        }
                                    });
                                    popupMenu.show();
                                    return;
                                default:
                                    int i17 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                            }
                        }
                    });
                    Iterator it = h.o(new d.e(Integer.valueOf(R.id.btnSearch), Integer.valueOf(R.string.search), Integer.valueOf(R.string.h_search)), new d.e(Integer.valueOf(R.id.btnPause), Integer.valueOf(R.string.pause), Integer.valueOf(R.string.h_pause)), new d.e(Integer.valueOf(R.id.btnOverlay), Integer.valueOf(R.string.overlay), Integer.valueOf(R.string.h_overlay)), new d.e(Integer.valueOf(R.id.btnMore), Integer.valueOf(R.string.settings), Integer.valueOf(R.string.h_more)), new d.e(Integer.valueOf(R.id.modeChip), Integer.valueOf(R.string.h_mode_t), Integer.valueOf(R.string.h_mode))).iterator();
                    while (true) {
                        boolean zHasNext = it.hasNext();
                        eVar = e.f583a;
                        if (!zHasNext) {
                            break;
                        }
                        d.e eVar2 = (d.e) it.next();
                        int iIntValue = ((Number) eVar2.f612a).intValue();
                        int iIntValue2 = ((Number) eVar2.f613b).intValue();
                        int iIntValue3 = eVar2.f614c.intValue();
                        View viewFindViewById2 = findViewById(iIntValue);
                        f fVar = g.f594a;
                        j.d.b(viewFindViewById2);
                        g.c(viewFindViewById2, eVar);
                        String string2 = viewFindViewById2.getContext().getString(iIntValue2);
                        j.d.d(string2, "getString(...)");
                        String string3 = viewFindViewById2.getContext().getString(iIntValue3);
                        j.d.d(string3, "getString(...)");
                        viewFindViewById2.setOnLongClickListener(new ViewOnLongClickListenerC0037t(string2, string3, i4));
                    }
                    f fVar2 = g.f594a;
                    View viewFindViewById3 = findViewById(R.id.title);
                    j.d.d(viewFindViewById3, "findViewById(...)");
                    g.c(viewFindViewById3, e.f584b);
                    View viewFindViewById4 = findViewById(R.id.btnSearchClose);
                    j.d.d(viewFindViewById4, "findViewById(...)");
                    g.c(viewFindViewById4, eVar);
                    EditText editText3 = this.f641j;
                    if (editText3 == null) {
                        j.d.g("searchField");
                        throw null;
                    }
                    editText3.addTextChangedListener(new C0027n0(this));
                    LinearLayout linearLayout = new LinearLayout(this);
                    linearLayout.setOrientation(1);
                    linearLayout.setPadding(j(12.0f), 0, j(12.0f), j(4.0f));
                    this.f637e = linearLayout;
                    TextView textView3 = new TextView(this);
                    int i12 = r1.f453a;
                    textView3.setBackground(new B(this, 24.0f, r1.z, 8));
                    textView3.setPadding(j(18.0f), j(14.0f), j(18.0f), j(14.0f));
                    textView3.setTextColor(r1.A);
                    textView3.setTextSize(13.5f);
                    textView3.setLineSpacing(0.0f, 1.15f);
                    textView3.setForeground(r1.n(this, 24.0f, 0.0f, 0.0f));
                    final int i13 = 0;
                    textView3.setOnClickListener(new View.OnClickListener(this) { // from class: b.a0

                        /* JADX INFO: renamed from: b, reason: collision with root package name */
                        public final /* synthetic */ MainActivity f210b;

                        {
                            this.f210b = this;
                        }

                        /* JADX WARN: Multi-variable type inference failed */
                        /* JADX WARN: Type inference fix 'apply assigned field type' failed
                        java.lang.UnsupportedOperationException: ArgType.getObject(), call class: class jadx.core.dex.instructions.args.ArgType$UnknownArg
                        	at jadx.core.dex.instructions.args.ArgType.getObject(ArgType.java:596)
                        	at jadx.core.dex.attributes.nodes.ClassTypeVarsAttr.getTypeVarsMapFor(ClassTypeVarsAttr.java:35)
                        	at jadx.core.dex.nodes.utils.TypeUtils.replaceClassGenerics(TypeUtils.java:177)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.insertExplicitUseCast(FixTypesVisitor.java:397)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.tryFieldTypeWithNewCasts(FixTypesVisitor.java:359)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.applyFieldType(FixTypesVisitor.java:309)
                        	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.visit(FixTypesVisitor.java:94)
                         */
                        @Override // android.view.View.OnClickListener
                        public final void onClick(View view2) {
                            Object[] objArr = 0;
                            final MainActivity mainActivity = this.f210b;
                            switch (i13) {
                                case 0:
                                    int i14 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                                case 1:
                                    int i15 = MainActivity.K;
                                    g.a aVar = p1.f430h;
                                    C0048y0 c0048y0 = mainActivity.f633a;
                                    if (c0048y0 != null) {
                                        mainActivity.r((p1) aVar.get((c0048y0.g().ordinal() + 1) % aVar.a()));
                                        return;
                                    } else {
                                        j.d.g("prefs");
                                        throw null;
                                    }
                                case 2:
                                    View view3 = mainActivity.f640i;
                                    if (view3 != null) {
                                        mainActivity.p(view3.getVisibility() != 0);
                                        return;
                                    } else {
                                        j.d.g("searchBox");
                                        throw null;
                                    }
                                case 3:
                                    int i16 = MainActivity.K;
                                    mainActivity.p(false);
                                    return;
                                case 4:
                                    mainActivity.D = !mainActivity.D;
                                    mainActivity.t();
                                    if (mainActivity.D) {
                                        return;
                                    }
                                    mainActivity.n(false);
                                    return;
                                case 5:
                                    int i17 = MainActivity.K;
                                    if (OverlayService.f649h != null) {
                                        j.d.e(mainActivity, "ctx");
                                        mainActivity.stopService(new Intent(mainActivity, (Class<?>) OverlayService.class));
                                    } else {
                                        mainActivity.q();
                                    }
                                    ImageButton imageButton3 = mainActivity.f639h;
                                    if (imageButton3 != null) {
                                        imageButton3.postDelayed(new RunnableC0009e0(objArr == true ? 1 : 0, mainActivity), 300L);
                                        return;
                                    } else {
                                        j.d.g("btnOverlay");
                                        throw null;
                                    }
                                case 6:
                                    int i18 = MainActivity.K;
                                    j.d.b(view2);
                                    mainActivity.getClass();
                                    PopupMenu popupMenu = new PopupMenu(mainActivity, view2, 8388613);
                                    popupMenu.getMenuInflater().inflate(R.menu.main, popupMenu.getMenu());
                                    Q q2 = RecordService.k;
                                    if (q2 != null) {
                                        MenuItem menuItemFindItem = popupMenu.getMenu().findItem(R.id.record_stop);
                                        menuItemFindItem.setVisible(true);
                                        menuItemFindItem.setTitle(mainActivity.getString(R.string.rec_stop_named, (String) q2.f159c));
                                    }
                                    popupMenu.setOnMenuItemClickListener(new PopupMenu.OnMenuItemClickListener() { // from class: b.h0
                                        @Override // android.widget.PopupMenu.OnMenuItemClickListener
                                        public final boolean onMenuItemClick(MenuItem menuItem) {
                                            int i19 = 5;
                                            int i110 = 20;
                                            int i111 = 10;
                                            int i112 = 4;
                                            int i113 = 0;
                                            int i114 = MainActivity.K;
                                            int itemId = menuItem.getItemId();
                                            final MainActivity mainActivity2 = mainActivity;
                                            if (itemId == R.id.root) {
                                                mainActivity2.o();
                                            } else {
                                                if (itemId != R.id.device) {
                                                    if (itemId == R.id.copy_summary) {
                                                        i1 i1Var = W0.f191j;
                                                        if (i1Var != null) {
                                                            String string4 = mainActivity2.getString(R.string.app_name);
                                                            j.d.d(string4, "getString(...)");
                                                            C0048y0 c0048y1 = mainActivity2.f633a;
                                                            if (c0048y1 == null) {
                                                                j.d.g("prefs");
                                                                throw null;
                                                            }
                                                            final boolean zC = c0048y1.c();
                                                            StringBuilder sb = new StringBuilder("DroidTop · ");
                                                            Locale locale = Locale.ROOT;
                                                            sb.append(new SimpleDateFormat("yyyy-MM-dd HH:mm:ss", locale).format(new Date()));
                                                            sb.append(" · ");
                                                            sb.append(Build.MODEL);
                                                            sb.append('\n');
                                                            float f = i1Var.f309c;
                                                            String str = "—";
                                                            String strConcat = Float.isNaN(f) ? "—" : L.s(f).concat("%");
                                                            float f2 = i1Var.f316l;
                                                            if (!Float.isNaN(f2)) {
                                                                Object[] objArrCopyOf = Arrays.copyOf(new Object[]{Float.valueOf(f2)}, 1);
                                                                str = String.format(locale, "%.0f°C", Arrays.copyOf(objArrCopyOf, objArrCopyOf.length));
                                                            }
                                                            String str2 = str;
                                                            ArrayList arrayList = i1Var.f308b;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cpu, strConcat, str2, Integer.valueOf(arrayList.size())));
                                                            sb.append('\n');
                                                            sb.append(L.Q(mainActivity2, R.string.sum_cores, e.g.v(arrayList, " ", null, null, new C0014h(i110), 30)));
                                                            sb.append('\n');
                                                            long j2 = i1Var.f310d;
                                                            long j3 = j2 - i1Var.f311e;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_mem, L.N(mainActivity2, j3), L.N(mainActivity2, j2), L.s((j3 * 100.0f) / d.f.d(j2, 1L))));
                                                            long j4 = i1Var.f312g;
                                                            if (j4 > 0) {
                                                                sb.append(" · ");
                                                                sb.append(L.Q(mainActivity2, R.string.sum_swap, L.N(mainActivity2, j4 - i1Var.f313h), L.N(mainActivity2, j4)));
                                                            }
                                                            sb.append('\n');
                                                            C c2 = i1Var.f318n;
                                                            if (c2 != null) {
                                                                float f3 = c2.f25a;
                                                                Float fValueOf = Float.valueOf(f3);
                                                                if (Float.isNaN(f3)) {
                                                                    fValueOf = null;
                                                                }
                                                                String strConcat2 = fValueOf != null ? L.s(fValueOf.floatValue()).concat("%") : null;
                                                                int i115 = c2.f26b;
                                                                Integer numValueOf = Integer.valueOf(i115);
                                                                if (i115 <= 0) {
                                                                    numValueOf = null;
                                                                }
                                                                String str3 = numValueOf != null ? numValueOf.intValue() + " MHz" : null;
                                                                float f4 = c2.f29e;
                                                                Float fValueOf2 = Float.valueOf(f4);
                                                                if (Float.isNaN(f4)) {
                                                                    fValueOf2 = null;
                                                                }
                                                                ArrayList arrayListP = e.h.p(c2.f28d, strConcat2, str3, fValueOf2 != null ? L.P(fValueOf2.floatValue()) : null);
                                                                sb.append("GPU: ");
                                                                sb.append(e.g.v(arrayListP, " · ", null, null, null, 62));
                                                                sb.append('\n');
                                                            }
                                                            C0008e c0008e = i1Var.f319o;
                                                            if (c0008e != null) {
                                                                Integer numValueOf2 = Integer.valueOf(c0008e.f245a);
                                                                float f5 = c0008e.f;
                                                                sb.append(L.Q(mainActivity2, R.string.sum_battery, numValueOf2, f5 < 10.0f ? L.f("%.2f W", Float.valueOf(f5)) : L.f("%.1f W", Float.valueOf(f5)), L.Q(mainActivity2, c0008e.f246b ? R.string.b_charging : R.string.b_discharging, new Object[0]), L.P(c0008e.f250g)));
                                                                sb.append('\n');
                                                            }
                                                            float[] fArr = i1Var.f314i;
                                                            if (fArr != null) {
                                                                sb.append(L.Q(mainActivity2, R.string.sum_load, L.f("%.2f", Float.valueOf(fArr[0])), L.f("%.2f", Float.valueOf(fArr[1])), L.f("%.2f", Float.valueOf(fArr[2]))));
                                                                sb.append(" · ");
                                                            }
                                                            ArrayList arrayList2 = i1Var.k;
                                                            sb.append(L.Q(mainActivity2, R.string.sum_tasks, Integer.valueOf(arrayList2.size()), Integer.valueOf(i1Var.f321q)));
                                                            sb.append('\n');
                                                            List<C0050z0> listO = n.e.o(n.e.n(new n.i(new C0044w0((n.d) new C0025m0(arrayList2), true, new i.l() { // from class: b.m1
                                                                @Override // i.l
                                                                public final Object b(Object obj) {
                                                                    C0050z0 c0050z0 = (C0050z0) obj;
                                                                    j.d.e(c0050z0, "it");
                                                                    return Boolean.valueOf(zC || !c0050z0.a());
                                                                }
                                                            }), new C0049z(15), 0), 10));
                                                            if (!listO.isEmpty()) {
                                                                sb.append('\n');
                                                                sb.append(L.Q(mainActivity2, R.string.sum_top, Integer.valueOf(listO.size())));
                                                                sb.append('\n');
                                                                for (C0050z0 c0050z0 : listO) {
                                                                    sb.append(String.format(Locale.ROOT, "%7d  %6s%%  %6s  %s", Arrays.copyOf(new Object[]{Integer.valueOf(c0050z0.f544a), L.s(c0050z0.f558q), L.M(c0050z0.k), c0050z0.f555n}, 4)));
                                                                    sb.append('\n');
                                                                }
                                                            }
                                                            String string5 = sb.toString();
                                                            j.d.d(string5, "toString(...)");
                                                            String string6 = o.g.T(string5).toString();
                                                            j.d.e(string6, "text");
                                                            ((ClipboardManager) mainActivity2.getSystemService(ClipboardManager.class)).setPrimaryClip(ClipData.newPlainText(string4, string6));
                                                            if (Build.VERSION.SDK_INT < 33) {
                                                                Toast.makeText(mainActivity2, R.string.copied, 0).show();
                                                            }
                                                        }
                                                    } else if (itemId == R.id.record_stop) {
                                                        Q q3 = RecordService.k;
                                                        j.d.e(mainActivity2, "ctx");
                                                        mainActivity2.startService(new Intent(mainActivity2, (Class<?>) RecordService.class).setAction("stop"));
                                                    } else if (itemId == R.id.settings) {
                                                        C0048y0 c0048y2 = mainActivity2.f633a;
                                                        if (c0048y2 == null) {
                                                            j.d.g("prefs");
                                                            throw null;
                                                        }
                                                        float f6 = mainActivity2.getResources().getDisplayMetrics().density;
                                                        LinearLayout linearLayout2 = new LinearLayout(mainActivity2);
                                                        linearLayout2.setOrientation(1);
                                                        int i20 = (int) (20 * f6);
                                                        int i21 = (int) (8 * f6);
                                                        linearLayout2.setPadding(i20, i21, i20, i21);
                                                        j.l lVar = new j.l(0);
                                                        L.E(linearLayout2, mainActivity2, f6, R.string.s_appearance);
                                                        TextView textView4 = new TextView(mainActivity2);
                                                        textView4.setText(mainActivity2.getString(R.string.s_theme) + ": " + mainActivity2.getString(c0048y2.g().f431a));
                                                        textView4.setTextSize(16.0f);
                                                        int i22 = (int) (((float) 48) * f6);
                                                        textView4.setMinHeight(i22);
                                                        textView4.setGravity(16);
                                                        int i23 = r1.f453a;
                                                        textView4.setTextColor(r1.f464n);
                                                        textView4.setOnClickListener(new ViewOnClickListenerC0030p(lVar, mainActivity2, 1));
                                                        linearLayout2.addView(textView4);
                                                        g.a aVar2 = c.f.f592e;
                                                        L.x(mainActivity2, linearLayout2, f6, R.string.s_haptics, e.g.C(e.h.n(aVar2)), new e1(mainActivity2, e.h.o(Integer.valueOf(R.string.hap_off), Integer.valueOf(R.string.hap_light), Integer.valueOf(R.string.hap_medium), Integer.valueOf(R.string.hap_strong)), 1), new C0014h(15), new C0026n(i19, aVar2));
                                                        L.E(linearLayout2, mainActivity2, f6, R.string.s_list);
                                                        L.x(mainActivity2, linearLayout2, f6, R.string.s_interval, e.h.o(1000, 2000, 3000, 5000, 10000), new C0010f(mainActivity2, i111), new Y0(c0048y2, 11), new Y0(c0048y2, 12));
                                                        L.x(mainActivity2, linearLayout2, f6, R.string.s_font, e.h.o(8, 10, 11, 12, 13, 14, 16, 18, 20, 24), new C0014h(17), new Y0(c0048y2, 14), new Y0(c0048y2, 15));
                                                        final i.l y0 = new Y0(c0048y2, 6);
                                                        Switch r8 = new Switch(mainActivity2);
                                                        r8.setText(R.string.view_table);
                                                        r8.setTextSize(16.0f);
                                                        r8.setTextColor(r1.f464n);
                                                        r8.setMinHeight(i22);
                                                        r8.setChecked(c0048y2.e());
                                                        r8.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y0.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout2.addView(r8);
                                                        final i.l y1 = new Y0(c0048y2, 13);
                                                        Switch r9 = new Switch(mainActivity2);
                                                        r9.setText(R.string.s_kernel);
                                                        r9.setTextSize(16.0f);
                                                        r9.setTextColor(r1.f464n);
                                                        r9.setMinHeight(i22);
                                                        r9.setChecked(c0048y2.c());
                                                        r9.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y1.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout2.addView(r9);
                                                        final i.l y2 = new Y0(c0048y2, 16);
                                                        Switch r10 = new Switch(mainActivity2);
                                                        r10.setText(R.string.s_labels);
                                                        r10.setTextSize(16.0f);
                                                        r10.setTextColor(r1.f464n);
                                                        r10.setMinHeight(i22);
                                                        j.f[] fVarArr = C0048y0.x;
                                                        r10.setChecked(c0048y2.f.b(fVarArr[4]).booleanValue());
                                                        r10.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y2.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout2.addView(r10);
                                                        L.E(linearLayout2, mainActivity2, f6, R.string.overlay);
                                                        final List listO2 = e.h.o(Integer.valueOf(R.string.p_cpu), Integer.valueOf(R.string.p_temp), Integer.valueOf(R.string.p_cores), Integer.valueOf(R.string.p_ram), Integer.valueOf(R.string.p_gpu), Integer.valueOf(R.string.p_bat));
                                                        final List listO3 = e.h.o(1, 2, 4, 8, 16, 32);
                                                        final Y0 y3 = new Y0(c0048y2, 17);
                                                        final Y0 y4 = new Y0(c0048y2, 18);
                                                        final TextView textView5 = new TextView(mainActivity2);
                                                        textView5.setTextSize(16.0f);
                                                        textView5.setMinHeight(i22);
                                                        textView5.setGravity(16);
                                                        textView5.setTextColor(r1.f464n);
                                                        L.B(listO3, textView5, mainActivity2, y3, listO2);
                                                        textView5.setOnClickListener(new View.OnClickListener() { // from class: b.a1
                                                            @Override // android.view.View.OnClickListener
                                                            public final void onClick(View view4) {
                                                                final Y0 y5;
                                                                final List list = listO3;
                                                                int size = list.size();
                                                                boolean[] zArr = new boolean[size];
                                                                int i24 = 0;
                                                                while (true) {
                                                                    y5 = y3;
                                                                    if (i24 >= size) {
                                                                        break;
                                                                    }
                                                                    zArr[i24] = (((Number) y5.a()).intValue() & ((Number) list.get(i24)).intValue()) != 0;
                                                                    i24++;
                                                                }
                                                                final MainActivity mainActivity3 = mainActivity2;
                                                                AlertDialog.Builder title = new AlertDialog.Builder(mainActivity3).setTitle(R.string.s_overlay_parts);
                                                                final List list2 = listO2;
                                                                ArrayList arrayList3 = new ArrayList(e.i.r(list2, 10));
                                                                Iterator it2 = list2.iterator();
                                                                while (it2.hasNext()) {
                                                                    arrayList3.add(mainActivity3.getString(((Number) it2.next()).intValue()));
                                                                }
                                                                CharSequence[] charSequenceArr = (CharSequence[]) arrayList3.toArray(new String[0]);
                                                                final Y0 y6 = y4;
                                                                final TextView textView6 = textView5;
                                                                AlertDialog alertDialogShow = title.setMultiChoiceItems(charSequenceArr, zArr, new DialogInterface.OnMultiChoiceClickListener() { // from class: b.c1
                                                                    @Override // android.content.DialogInterface.OnMultiChoiceClickListener
                                                                    public final void onClick(DialogInterface dialogInterface, int i25, boolean z) {
                                                                        int iIntValue4;
                                                                        Y0 y7 = y5;
                                                                        List list3 = list;
                                                                        if (z) {
                                                                            iIntValue4 = ((Number) list3.get(i25)).intValue() | ((Number) y7.a()).intValue();
                                                                        } else {
                                                                            iIntValue4 = (~((Number) list3.get(i25)).intValue()) & ((Number) y7.a()).intValue();
                                                                        }
                                                                        y6.b(Integer.valueOf(iIntValue4));
                                                                        TextView textView7 = textView6;
                                                                        List list4 = list2;
                                                                        MainActivity mainActivity4 = mainActivity3;
                                                                        L.B(list3, textView7, mainActivity4, y7, list4);
                                                                        mainActivity4.d();
                                                                        Context context = W0.f183a;
                                                                        W0.e();
                                                                    }
                                                                }).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                                int i25 = r1.f453a;
                                                                j.d.b(alertDialogShow);
                                                                r1.d(alertDialogShow);
                                                            }
                                                        });
                                                        linearLayout2.addView(textView5);
                                                        L.x(mainActivity2, linearLayout2, f6, R.string.s_overlay_top, e.h.o(0, 1, 3, 5, 8, 10), new C0014h(18), new Y0(c0048y2, 19), new Y0(c0048y2, 20));
                                                        L.x(mainActivity2, linearLayout2, f6, R.string.s_overlay_top_by, e.h.o(0, 1), new C0010f(mainActivity2, 8), new Y0(c0048y2, 0), new Y0(c0048y2, 1));
                                                        L.x(mainActivity2, linearLayout2, f6, R.string.s_overlay_size, e.h.o(70, 85, 100, 115, 130, 150), new C0014h(14), new Y0(c0048y2, 2), new Y0(c0048y2, 3));
                                                        L.x(mainActivity2, linearLayout2, f6, R.string.s_overlay_width, e.h.o(150, 184, 230), new C0010f(mainActivity2, 9), new Y0(c0048y2, 4), new Y0(c0048y2, 5));
                                                        L.x(mainActivity2, linearLayout2, f6, R.string.s_overlay_alpha, e.h.o(100, 85, 70, 50, 30), new C0014h(16), new Y0(c0048y2, 7), new Y0(c0048y2, 8));
                                                        final i.l y5 = new Y0(c0048y2, 9);
                                                        Switch r2 = new Switch(mainActivity2);
                                                        r2.setText(R.string.s_overlay_lock);
                                                        r2.setTextSize(16.0f);
                                                        r2.setTextColor(r1.f464n);
                                                        r2.setMinHeight(i22);
                                                        r2.setChecked(c0048y2.u.b(fVarArr[19]).booleanValue());
                                                        r2.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y5.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout2.addView(r2);
                                                        final i.l y6 = new Y0(c0048y2, 10);
                                                        Switch r3 = new Switch(mainActivity2);
                                                        r3.setText(R.string.s_overlay_through);
                                                        r3.setTextSize(16.0f);
                                                        r3.setTextColor(r1.f464n);
                                                        r3.setMinHeight(i22);
                                                        r3.setChecked(c0048y2.f540p.b(fVarArr[14]).booleanValue());
                                                        r3.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() { // from class: b.Z0
                                                            @Override // android.widget.CompoundButton.OnCheckedChangeListener
                                                            public final void onCheckedChanged(CompoundButton compoundButton, boolean z) {
                                                                y6.b(Boolean.valueOf(z));
                                                                mainActivity2.d();
                                                                W0.e();
                                                            }
                                                        });
                                                        linearLayout2.addView(r3);
                                                        AlertDialog.Builder title = new AlertDialog.Builder(mainActivity2).setTitle(R.string.settings);
                                                        ScrollView scrollView = new ScrollView(mainActivity2);
                                                        scrollView.addView(linearLayout2);
                                                        AlertDialog alertDialogShow = title.setView(scrollView).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow);
                                                        r1.d(alertDialogShow);
                                                        lVar.f678b = alertDialogShow;
                                                    } else if (itemId == R.id.about) {
                                                        String str4 = mainActivity2.getPackageManager().getPackageInfo(mainActivity2.getPackageName(), 0).versionName;
                                                        TextView textView6 = new TextView(mainActivity2);
                                                        textView6.setText(Html.fromHtml(mainActivity2.getString(R.string.about_text, str4), 0));
                                                        textView6.setMovementMethod(LinkMovementMethod.getInstance());
                                                        int i24 = r1.f453a;
                                                        textView6.setLinkTextColor(r1.f453a);
                                                        textView6.setTextColor(r1.f465o);
                                                        textView6.setPadding(mainActivity2.j(24.0f), mainActivity2.j(8.0f), mainActivity2.j(24.0f), 0);
                                                        textView6.setTextSize(15.0f);
                                                        AlertDialog alertDialogShow2 = new AlertDialog.Builder(mainActivity2).setTitle(R.string.app_name).setView(textView6).setPositiveButton(android.R.string.ok, (DialogInterface.OnClickListener) null).show();
                                                        j.d.b(alertDialogShow2);
                                                        r1.d(alertDialogShow2);
                                                    }
                                                    return true;
                                                }
                                                j.d.e(mainActivity2, "a");
                                                float f7 = mainActivity2.getResources().getDisplayMetrics().density;
                                                LinearLayout linearLayout3 = new LinearLayout(mainActivity2);
                                                linearLayout3.setOrientation(1);
                                                int i25 = (int) (22.0f * f7);
                                                linearLayout3.setPadding(i25, i25, i25, (int) (8.0f * f7));
                                                TextView textView7 = new TextView(mainActivity2);
                                                textView7.setText(R.string.dev_title);
                                                textView7.setTextSize(20.0f);
                                                int i26 = r1.f453a;
                                                textView7.setTypeface(r1.C);
                                                textView7.setTextColor(r1.f464n);
                                                linearLayout3.addView(textView7);
                                                TextView textView8 = new TextView(mainActivity2);
                                                textView8.setText(R.string.dev_hint);
                                                textView8.setTextSize(12.0f);
                                                textView8.setTextColor(r1.f466p);
                                                textView8.setPadding(0, (int) (2.0f * f7), 0, (int) (4.0f * f7));
                                                linearLayout3.addView(textView8);
                                                LinearLayout linearLayout4 = new LinearLayout(mainActivity2);
                                                linearLayout4.setOrientation(1);
                                                TextView textView9 = new TextView(mainActivity2);
                                                textView9.setText(R.string.ch_collecting);
                                                textView9.setTextSize(13.0f);
                                                textView9.setTextColor(r1.f465o);
                                                int i27 = (int) (12.0f * f7);
                                                textView9.setPadding(0, i27, 0, i27);
                                                linearLayout4.addView(textView9);
                                                linearLayout3.addView(linearLayout4);
                                                j.l lVar2 = new j.l(0);
                                                lVar2.f678b = e.o.f629a;
                                                AlertDialog.Builder builder = new AlertDialog.Builder(mainActivity2);
                                                ScrollView scrollView2 = new ScrollView(mainActivity2);
                                                scrollView2.addView(linearLayout3);
                                                AlertDialog alertDialogCreate = builder.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.copy_all, (DialogInterface.OnClickListener) null).create();
                                                alertDialogCreate.show();
                                                r1.d(alertDialogCreate);
                                                alertDialogCreate.getButton(-3).setOnClickListener(new ViewOnClickListenerC0030p(lVar2, mainActivity2, i113));
                                                Context context = W0.f183a;
                                                W0.b(new C0032q(mainActivity2, W0.f191j, alertDialogCreate, lVar2, linearLayout4, f7), "getprop | grep -F -e '" + e.g.v(A.f0a, "]' -e '", null, null, new C0014h(i112), 30) + "]'; echo @; cat /proc/version 2>/dev/null; echo @; cat /proc/cpuinfo 2>/dev/null; echo @; grep -sH '' /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_max_freq /sys/devices/system/cpu/cpu*/cpufreq/cpuinfo_min_freq /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; echo @; getenforce 2>/dev/null; echo @; grep -sH '' /sys/class/power_supply/battery/charge_full /sys/class/power_supply/battery/charge_full_design /sys/class/power_supply/battery/cycle_count /sys/class/power_supply/bms/charge_full /sys/class/power_supply/bms/charge_full_design; echo @; grep -sH '' /sys/class/thermal/thermal_zone*/type /sys/class/thermal/thermal_zone*/temp; echo @; ls /sys/block 2>/dev/null; echo @; cat /sys/block/zram0/comp_algorithm /sys/block/zram0/disksize 2>/dev/null");
                                            }
                                            return true;
                                        }
                                    });
                                    popupMenu.show();
                                    return;
                                default:
                                    int i19 = MainActivity.K;
                                    mainActivity.o();
                                    return;
                            }
                        }
                    });
                    f(linearLayout, this, textView3, 10.0f);
                    this.f647q = textView3;
                    C0028o c0028o = new C0028o(this);
                    f(linearLayout, this, c0028o, 10.0f);
                    this.f648r = c0028o;
                    C0031p0 c0031p0 = new C0031p0(this);
                    f(linearLayout, this, c0031p0, 10.0f);
                    this.s = c0031p0;
                    D d2 = new D(this);
                    d2.setVisibility(8);
                    f(linearLayout, this, d2, 10.0f);
                    this.u = d2;
                    C0012g c0012g = new C0012g(this);
                    f(linearLayout, this, c0012g, 10.0f);
                    this.t = c0012g;
                    C0020k c0020k = new C0020k(this);
                    f(linearLayout, this, c0020k, 18.0f);
                    this.v = c0020k;
                    C0033q0 c0033q0 = new C0033q0(this);
                    c0033q0.setBackground(new B(this, 24.0f, 0, 12));
                    c0033q0.setPadding(j(12.0f), j(12.0f), j(12.0f), j(12.0f));
                    f(linearLayout, this, c0033q0, 10.0f);
                    this.w = c0033q0;
                    TextView textView4 = new TextView(this);
                    textView4.setTextColor(r1.f464n);
                    textView4.setTextSize(20.0f);
                    textView4.setTypeface(r1.C);
                    textView4.setPadding(j(8.0f), 0, 0, 0);
                    f(linearLayout, this, textView4, 10.0f);
                    this.x = textView4;
                    l1 l1Var = new l1(this);
                    l1Var.setOnSort(new C0010f(this, i2));
                    l1Var.setOnTree(new C0010f(this, 4));
                    this.z = l1Var;
                    HorizontalScrollView horizontalScrollView = new HorizontalScrollView(this);
                    horizontalScrollView.setHorizontalScrollBarEnabled(false);
                    horizontalScrollView.setClipToPadding(false);
                    horizontalScrollView.setPadding(j(12.0f), 0, j(12.0f), 0);
                    l1 l1Var2 = this.z;
                    if (l1Var2 == null) {
                        j.d.g("sortBar");
                        throw null;
                    }
                    horizontalScrollView.addView(l1Var2);
                    f(linearLayout, this, horizontalScrollView, 8.0f);
                    this.y = horizontalScrollView;
                    ViewGroup.LayoutParams layoutParams = horizontalScrollView.getLayoutParams();
                    j.d.c(layoutParams, "null cannot be cast to non-null type android.widget.LinearLayout.LayoutParams");
                    LinearLayout.LayoutParams layoutParams2 = (LinearLayout.LayoutParams) layoutParams;
                    layoutParams2.leftMargin = -j(12.0f);
                    layoutParams2.rightMargin = -j(12.0f);
                    F f = new F(this, null);
                    f.f64b = k1.f345g;
                    n1 n1Var2 = this.f634b;
                    if (n1Var2 == null) {
                        j.d.g("table");
                        throw null;
                    }
                    f.setTable(n1Var2);
                    f.setOnSort(new C0010f(this, 5));
                    this.A = f;
                    f(linearLayout, this, f, 0.0f);
                    ListView listView = this.f635c;
                    if (listView == null) {
                        j.d.g("list");
                        throw null;
                    }
                    listView.addHeaderView(linearLayout, null, false);
                    findViewById(R.id.root).setOnApplyWindowInsetsListener(new View.OnApplyWindowInsetsListener() { // from class: b.b0
                        @Override // android.view.View.OnApplyWindowInsetsListener
                        public final WindowInsets onApplyWindowInsets(View view2, WindowInsets windowInsets) {
                            int i14 = MainActivity.K;
                            j.d.e(view2, "<unused var>");
                            j.d.e(windowInsets, "ins");
                            int i15 = Build.VERSION.SDK_INT;
                            MainActivity mainActivity = this.f218a;
                            if (i15 >= 30) {
                                Insets insets = windowInsets.getInsets(WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout());
                                j.d.d(insets, "getInsets(...)");
                                mainActivity.G = insets.top;
                                mainActivity.H = insets.bottom;
                                View view3 = mainActivity.f636d;
                                if (view3 == null) {
                                    j.d.g("topBar");
                                    throw null;
                                }
                                view3.setPadding(insets.left + mainActivity.j(12.0f), mainActivity.j(8.0f) + insets.top, insets.right + mainActivity.j(12.0f), 0);
                                ListView listView2 = mainActivity.f635c;
                                if (listView2 == null) {
                                    j.d.g("list");
                                    throw null;
                                }
                                int i16 = insets.left;
                                ListView listView3 = mainActivity.f635c;
                                if (listView3 == null) {
                                    j.d.g("list");
                                    throw null;
                                }
                                int paddingTop = listView3.getPaddingTop();
                                int i17 = insets.right;
                                ListView listView4 = mainActivity.f635c;
                                if (listView4 == null) {
                                    j.d.g("list");
                                    throw null;
                                }
                                listView2.setPadding(i16, paddingTop, i17, listView4.getPaddingBottom());
                            } else {
                                mainActivity.G = windowInsets.getSystemWindowInsetTop();
                                mainActivity.H = windowInsets.getSystemWindowInsetBottom();
                                View view4 = mainActivity.f636d;
                                if (view4 == null) {
                                    j.d.g("topBar");
                                    throw null;
                                }
                                view4.setPadding(mainActivity.j(12.0f), mainActivity.j(8.0f) + mainActivity.G, mainActivity.j(12.0f), 0);
                            }
                            mainActivity.u();
                            return windowInsets;
                        }
                    });
                    View view2 = this.f636d;
                    if (view2 == null) {
                        j.d.g("topBar");
                        throw null;
                    }
                    view2.addOnLayoutChangeListener(new View.OnLayoutChangeListener(this) { // from class: b.Z

                        /* JADX INFO: renamed from: b, reason: collision with root package name */
                        public final /* synthetic */ MainActivity f202b;

                        {
                            this.f202b = this;
                        }

                        @Override // android.view.View.OnLayoutChangeListener
                        public final void onLayoutChange(View view3, int i14, int i15, int i16, int i17, int i18, int i19, int i20, int i21) {
                            MainActivity mainActivity = this.f202b;
                            switch (i4) {
                                case 0:
                                    n1 n1Var3 = mainActivity.f634b;
                                    if (n1Var3 == null) {
                                        j.d.g("table");
                                        throw null;
                                    }
                                    if (n1Var3.c(view3.getWidth() - mainActivity.j(24.0f))) {
                                        F f2 = mainActivity.A;
                                        if (f2 == null) {
                                            j.d.g("header");
                                            throw null;
                                        }
                                        f2.invalidate();
                                        ListView listView2 = mainActivity.f635c;
                                        if (listView2 != null) {
                                            listView2.invalidateViews();
                                            return;
                                        } else {
                                            j.d.g("list");
                                            throw null;
                                        }
                                    }
                                    return;
                                default:
                                    int i22 = MainActivity.K;
                                    mainActivity.u();
                                    return;
                            }
                        }
                    });
                    ListView listView2 = this.f635c;
                    if (listView2 == null) {
                        j.d.g("list");
                        throw null;
                    }
                    listView2.setAdapter((ListAdapter) this.B);
                    int i14 = b.s;
                    ListView listView3 = this.f635c;
                    if (listView3 == null) {
                        j.d.g("list");
                        throw null;
                    }
                    b bVarB = i.b(listView3, 0.0f, r1.q(r1.f456d, 0.55f), r1.q(r1.f456d, 0.35f));
                    j.d.b(bVarB);
                    this.f642l = bVarB;
                    bVarB.setAlwaysTop(true);
                    b bVar = this.f642l;
                    if (bVar == null) {
                        j.d.g("edges");
                        throw null;
                    }
                    bVar.setAlwaysBottom(true);
                    View view3 = this.k;
                    if (view3 == null) {
                        j.d.g("topScrim");
                        throw null;
                    }
                    view3.setVisibility(8);
                    ListView listView4 = this.f635c;
                    if (listView4 == null) {
                        j.d.g("list");
                        throw null;
                    }
                    listView4.setOnItemClickListener(new AdapterView.OnItemClickListener() { // from class: b.Y
                        @Override // android.widget.AdapterView.OnItemClickListener
                        public final void onItemClick(AdapterView adapterView, View view4, int i15, long j2) {
                            int i16 = MainActivity.K;
                            Object itemAtPosition = adapterView.getItemAtPosition(i15);
                            P0 p0 = itemAtPosition instanceof P0 ? (P0) itemAtPosition : null;
                            if (p0 == null) {
                                return;
                            }
                            MainActivity mainActivity = this.f198a;
                            boolean[] zArr = p0.f154c;
                            C0050z0 c0050z0 = p0.f152a;
                            if (zArr != null && p0.f155d > 0 && (view4 instanceof B0)) {
                                B0 b0 = (B0) view4;
                                if (b0.getLastDownX() < b0.getIconRight()) {
                                    int i17 = c0050z0.f544a;
                                    HashSet hashSet = mainActivity.f645o;
                                    if (!hashSet.remove(Integer.valueOf(i17))) {
                                        hashSet.add(Integer.valueOf(i17));
                                    }
                                    mainActivity.n(false);
                                    return;
                                }
                            }
                            c.f fVar3 = c.g.f594a;
                            c.g.d(c.e.f583a);
                            mainActivity.m(c0050z0);
                        }
                    });
                    ListView listView5 = this.f635c;
                    if (listView5 == null) {
                        j.d.g("list");
                        throw null;
                    }
                    final int i15 = 0;
                    listView5.addOnLayoutChangeListener(new View.OnLayoutChangeListener(this) { // from class: b.Z

                        /* JADX INFO: renamed from: b, reason: collision with root package name */
                        public final /* synthetic */ MainActivity f202b;

                        {
                            this.f202b = this;
                        }

                        @Override // android.view.View.OnLayoutChangeListener
                        public final void onLayoutChange(View view4, int i16, int i17, int i18, int i19, int i110, int i111, int i20, int i21) {
                            MainActivity mainActivity = this.f202b;
                            switch (i15) {
                                case 0:
                                    n1 n1Var3 = mainActivity.f634b;
                                    if (n1Var3 == null) {
                                        j.d.g("table");
                                        throw null;
                                    }
                                    if (n1Var3.c(view4.getWidth() - mainActivity.j(24.0f))) {
                                        F f2 = mainActivity.A;
                                        if (f2 == null) {
                                            j.d.g("header");
                                            throw null;
                                        }
                                        f2.invalidate();
                                        ListView listView6 = mainActivity.f635c;
                                        if (listView6 != null) {
                                            listView6.invalidateViews();
                                            return;
                                        } else {
                                            j.d.g("list");
                                            throw null;
                                        }
                                    }
                                    return;
                                default:
                                    int i22 = MainActivity.K;
                                    mainActivity.u();
                                    return;
                            }
                        }
                    });
                    d();
                    this.f643m = null;
                    this.f644n = -1;
                    t();
                    n(true);
                }

                public final void i(k1 k1Var) {
                    C0048y0 c0048y0 = this.f633a;
                    if (c0048y0 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    if (c0048y0.f() == k1Var) {
                        C0048y0 c0048y1 = this.f633a;
                        if (c0048y1 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        c0048y1.f534i.c(C0048y0.x[7], !c0048y1.d());
                    } else {
                        C0048y0 c0048y2 = this.f633a;
                        if (c0048y2 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        String strName = k1Var.name();
                        j.d.e(strName, "<set-?>");
                        j.f[] fVarArr = C0048y0.x;
                        c0048y2.f533h.b(fVarArr[6], strName);
                        C0048y0 c0048y3 = this.f633a;
                        if (c0048y3 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        c0048y3.f534i.c(fVarArr[7], k1Var.f351b);
                    }
                    s();
                    n(false);
                }

                public final int j(float f) {
                    int i2 = r1.f453a;
                    return (int) r1.b(this, f);
                }

                public final void k(final AlertDialog alertDialog, final LinearLayout linearLayout) {
                    linearLayout.removeAllViews();
                    ColorStateList colorStateListValueOf = ColorStateList.valueOf(r1.f453a);
                    j.d.d(colorStateListValueOf, "valueOf(...)");
                    TextView textView = new TextView(this);
                    textView.setText(R.string.s_theme);
                    textView.setTextSize(20.0f);
                    textView.setTypeface(r1.C);
                    textView.setTextColor(r1.f464n);
                    textView.setPadding(j(4.0f), 0, 0, j(8.0f));
                    linearLayout.addView(textView);
                    RadioGroup radioGroup = new RadioGroup(this);
                    g.a aVar = p1.f430h;
                    aVar.getClass();
                    e.b bVar = new e.b(aVar);
                    while (bVar.hasNext()) {
                        final p1 p1Var = (p1) bVar.next();
                        RadioButton radioButton = new RadioButton(this);
                        radioButton.setId(View.generateViewId());
                        radioButton.setText(p1Var.f431a);
                        radioButton.setTextSize(16.0f);
                        radioButton.setTextColor(r1.f464n);
                        radioButton.setButtonTintList(colorStateListValueOf);
                        radioButton.setMinHeight(j(48.0f));
                        C0048y0 c0048y0 = this.f633a;
                        if (c0048y0 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        radioButton.setChecked(p1Var == c0048y0.g());
                        final int i2 = 0;
                        radioButton.setOnClickListener(new View.OnClickListener() { // from class: b.k0
                            @Override // android.view.View.OnClickListener
                            public final void onClick(View view) {
                                LinearLayout linearLayout2 = linearLayout;
                                AlertDialog alertDialog2 = alertDialog;
                                MainActivity mainActivity = this;
                                c.e eVar = c.e.f584b;
                                Object obj = p1Var;
                                int i3 = 1;
                                switch (i2) {
                                    case 0:
                                        C0048y0 c0048y1 = mainActivity.f633a;
                                        if (c0048y1 == null) {
                                            j.d.g("prefs");
                                            throw null;
                                        }
                                        p1 p1Var2 = (p1) obj;
                                        if (p1Var2 == c0048y1.g()) {
                                            return;
                                        }
                                        c.f fVar = c.g.f594a;
                                        c.g.d(eVar);
                                        mainActivity.e(new C0007d0(mainActivity, p1Var2, i3));
                                        MainActivity.l(mainActivity, alertDialog2, linearLayout2);
                                        return;
                                    default:
                                        int i4 = MainActivity.K;
                                        Switch r3 = (Switch) obj;
                                        r3.setChecked(!r3.isChecked());
                                        c.f fVar2 = c.g.f594a;
                                        c.g.d(eVar);
                                        mainActivity.e(new C0017i0(mainActivity, r3, i3));
                                        MainActivity.l(mainActivity, alertDialog2, linearLayout2);
                                        return;
                                }
                            }
                        });
                        radioGroup.addView(radioButton);
                    }
                    linearLayout.addView(radioGroup);
                    View view = new View(this);
                    int i3 = r1.f453a;
                    view.setBackgroundColor(r1.e(34));
                    LinearLayout.LayoutParams layoutParams = new LinearLayout.LayoutParams(-1, j(1.0f));
                    layoutParams.topMargin = j(8.0f);
                    layoutParams.bottomMargin = j(4.0f);
                    linearLayout.addView(view, layoutParams);
                    LinearLayout linearLayout2 = new LinearLayout(this);
                    linearLayout2.setGravity(16);
                    linearLayout2.setMinimumHeight(j(52.0f));
                    linearLayout2.setBackground(r1.n(this, 16.0f, 0.0f, 0.0f));
                    TextView textView2 = new TextView(this);
                    textView2.setText(R.string.translucency);
                    textView2.setTextSize(16.0f);
                    textView2.setTextColor(r1.f464n);
                    linearLayout2.addView(textView2, new LinearLayout.LayoutParams(0, -2, 1.0f));
                    final Switch r2 = new Switch(this);
                    C0048y0 c0048y1 = this.f633a;
                    if (c0048y1 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    r2.setChecked(c0048y1.k.b(C0048y0.x[9]).booleanValue());
                    r2.setClickable(false);
                    r2.setThumbTintList(new ColorStateList(new int[][]{new int[]{android.R.attr.state_checked}, new int[0]}, new int[]{r1.f453a, r1.f466p}));
                    r2.setTrackTintList(new ColorStateList(new int[][]{new int[]{android.R.attr.state_checked}, new int[0]}, new int[]{r1.q(r1.f453a, 0.5f), r1.e(51)}));
                    linearLayout2.addView(r2);
                    final int i4 = 1;
                    linearLayout2.setOnClickListener(new View.OnClickListener() { // from class: b.k0
                        @Override // android.view.View.OnClickListener
                        public final void onClick(View view2) {
                            LinearLayout linearLayout3 = linearLayout;
                            AlertDialog alertDialog2 = alertDialog;
                            MainActivity mainActivity = this;
                            c.e eVar = c.e.f584b;
                            Object obj = r2;
                            int i5 = 1;
                            switch (i4) {
                                case 0:
                                    C0048y0 c0048y2 = mainActivity.f633a;
                                    if (c0048y2 == null) {
                                        j.d.g("prefs");
                                        throw null;
                                    }
                                    p1 p1Var2 = (p1) obj;
                                    if (p1Var2 == c0048y2.g()) {
                                        return;
                                    }
                                    c.f fVar = c.g.f594a;
                                    c.g.d(eVar);
                                    mainActivity.e(new C0007d0(mainActivity, p1Var2, i5));
                                    MainActivity.l(mainActivity, alertDialog2, linearLayout3);
                                    return;
                                default:
                                    int i6 = MainActivity.K;
                                    Switch r3 = (Switch) obj;
                                    r3.setChecked(!r3.isChecked());
                                    c.f fVar2 = c.g.f594a;
                                    c.g.d(eVar);
                                    mainActivity.e(new C0017i0(mainActivity, r3, i5));
                                    MainActivity.l(mainActivity, alertDialog2, linearLayout3);
                                    return;
                            }
                        }
                    });
                    LinearLayout.LayoutParams layoutParams2 = new LinearLayout.LayoutParams(-1, -2);
                    layoutParams2.bottomMargin = j(6.0f);
                    linearLayout.addView(linearLayout2, layoutParams2);
                }

                /* JADX WARN: Multi-variable type inference failed. Error: jadx.core.utils.exceptions.JadxRuntimeException: TypeSearchVarInfo not found in map for var: r2v18 ??
                	at jadx.core.dex.visitors.typeinference.TypeSearchState.getVarInfo(TypeSearchState.java:34)
                	at jadx.core.dex.visitors.typeinference.TypeSearch.lambda$resolveIndependentVariables$1(TypeSearch.java:173)
                	at java.base/java.util.stream.MatchOps$1MatchSink.accept(MatchOps.java:90)
                	at java.base/java.util.ArrayList$ArrayListSpliterator.tryAdvance(ArrayList.java:1685)
                	at java.base/java.util.stream.ReferencePipeline$7$1.accept(ReferencePipeline.java:280)
                	at java.base/java.util.ArrayList$ArrayListSpliterator.tryAdvance(ArrayList.java:1685)
                	at java.base/java.util.stream.ReferencePipeline.forEachWithCancel(ReferencePipeline.java:129)
                	at java.base/java.util.stream.AbstractPipeline.copyIntoWithCancel(AbstractPipeline.java:527)
                	at java.base/java.util.stream.AbstractPipeline.copyInto(AbstractPipeline.java:513)
                	at java.base/java.util.stream.AbstractPipeline.wrapAndCopyInto(AbstractPipeline.java:499)
                	at java.base/java.util.stream.MatchOps$MatchOp.evaluateSequential(MatchOps.java:230)
                	at java.base/java.util.stream.MatchOps$MatchOp.evaluateSequential(MatchOps.java:196)
                	at java.base/java.util.stream.AbstractPipeline.evaluate(AbstractPipeline.java:234)
                	at java.base/java.util.stream.ReferencePipeline.allMatch(ReferencePipeline.java:637)
                	at jadx.core.dex.visitors.typeinference.TypeSearch.resolveIndependentVariables(TypeSearch.java:173)
                	at java.base/java.util.ArrayList.forEach(ArrayList.java:1596)
                	at jadx.core.dex.visitors.typeinference.TypeSearch.run(TypeSearch.java:63)
                	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.runMultiVariableSearch(FixTypesVisitor.java:119)
                	at jadx.core.dex.visitors.typeinference.FixTypesVisitor.visit(FixTypesVisitor.java:94)
                 */
                /* JADX WARN: Type inference failed for: r0v25, types: [android.app.AlertDialog$Builder] */
                /* JADX WARN: Type inference failed for: r0v31, types: [java.lang.Object, java.util.Map] */
                /* JADX WARN: Type inference failed for: r0v34, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v36, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v38, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v45, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v49, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v51, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v54, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v6, types: [android.view.View, android.view.ViewGroup, android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v60, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v61, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v63, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v66, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r0v70, types: [android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r14v10 */
                /* JADX WARN: Type inference failed for: r14v11, types: [android.view.View, android.view.ViewGroup] */
                /* JADX WARN: Type inference failed for: r14v12, types: [android.view.ViewGroup, android.widget.LinearLayout] */
                /* JADX WARN: Type inference failed for: r14v13 */
                /* JADX WARN: Type inference failed for: r14v14 */
                /* JADX WARN: Type inference failed for: r1v42, types: [android.view.View, android.widget.ScrollView] */
                /* JADX WARN: Type inference failed for: r4v0, types: [android.view.View, android.view.ViewGroup, android.widget.LinearLayout] */
                public final void m(final C0050z0 c0050z0) {
                    View view;
                    String string;
                    Object obj;
                    int i2;
                    int i3;
                    ?? r14;
                    j.d.e(c0050z0, "p");
                    i1 i1Var = this.C;
                    if (i1Var != null) {
                        float f = getResources().getDisplayMetrics().density;
                        ?? linearLayout = new LinearLayout(this);
                        linearLayout.setOrientation(1);
                        int i4 = (int) (22.0f * f);
                        int i5 = (int) (8.0f * f);
                        linearLayout.setPadding(i4, i4, i4, i5);
                        ?? linearLayout2 = new LinearLayout(this);
                        linearLayout2.setGravity(16);
                        ConcurrentHashMap concurrentHashMap = AbstractC0002b.f216a;
                        String str = c0050z0.f556o;
                        Bitmap bitmap = str != null ? (Bitmap) AbstractC0002b.f216a.get(str) : null;
                        if (bitmap != null) {
                            ImageView imageView = new ImageView(this);
                            imageView.setImageBitmap(bitmap);
                            view = imageView;
                        } else {
                            TextView textView = new TextView(this);
                            String upperCase = o.g.R(o.g.U(c0050z0.f555n, '[', '/', '.', '@'), 1).toUpperCase(Locale.ROOT);
                            j.d.d(upperCase, "toUpperCase(...)");
                            textView.setText(upperCase);
                            textView.setGravity(17);
                            textView.setTextSize(20.0f);
                            int i6 = r1.f453a;
                            textView.setTypeface(r1.C);
                            textView.setTextColor(r1.f464n);
                            textView.setBackground(r1.l(this, r1.e(46), 0, 12));
                            view = textView;
                        }
                        int i7 = (int) (48.0f * f);
                        linearLayout2.addView(view, new LinearLayout.LayoutParams(i7, i7));
                        LinearLayout linearLayout3 = new LinearLayout(this);
                        linearLayout3.setOrientation(1);
                        linearLayout3.setPadding((int) (14.0f * f), 0, 0, 0);
                        TextView textView2 = new TextView(this);
                        textView2.setText(c0050z0.f555n);
                        textView2.setTextSize(20.0f);
                        textView2.setTypeface(r1.C);
                        textView2.setTextColor(r1.f464n);
                        textView2.setMaxLines(2);
                        textView2.setEllipsize(TextUtils.TruncateAt.END);
                        linearLayout3.addView(textView2);
                        TextView textView3 = new TextView(this);
                        boolean zEquals = c0050z0.f555n.equals(c0050z0.f554m);
                        char c2 = c0050z0.f547d;
                        int i8 = c0050z0.f544a;
                        if (zEquals) {
                            Integer numValueOf = Integer.valueOf(i8);
                            String str2 = c0050z0.f553l;
                            if (str2.length() == 0) {
                                str2 = "?";
                            }
                            string = getString(R.string.row_sub, numValueOf, str2, getString(L.O(c2)));
                            j.d.d(string, "getString(...)");
                        } else {
                            string = c0050z0.f554m;
                        }
                        textView3.setText(string);
                        textView3.setTextSize(13.0f);
                        textView3.setTextColor(r1.f465o);
                        textView3.setMaxLines(2);
                        textView3.setEllipsize(TextUtils.TruncateAt.MIDDLE);
                        linearLayout3.addView(textView3);
                        linearLayout2.addView(linearLayout3, new LinearLayout.LayoutParams(0, -2, 1.0f));
                        linearLayout.addView(linearLayout2);
                        final TextView textViewI = L.I(this);
                        final TextView textViewI2 = L.I(this);
                        final TextView textViewI3 = L.I(this);
                        final TextView textViewI4 = L.I(this);
                        L.A(textViewI, textViewI2, textViewI3, textViewI4, c0050z0, i1Var);
                        LinearLayout linearLayout4 = new LinearLayout(this);
                        linearLayout4.setOrientation(1);
                        int i9 = (int) (18.0f * f);
                        int i10 = (int) (6.0f * f);
                        linearLayout4.setPadding(0, i9, 0, i10);
                        linearLayout4.addView(L.D(this, f, L.H(this, f, R.string.sort_cpu, textViewI), L.H(this, f, R.string.sort_mem, textViewI2)));
                        LinearLayout linearLayoutH = L.H(this, f, R.string.sort_thr, textViewI3);
                        linearLayoutH.setForeground(r1.n(this, 18.0f, 0.0f, 0.0f));
                        linearLayoutH.setOnClickListener(new ViewOnClickListenerC0030p(this, c0050z0));
                        LinearLayout linearLayoutD = L.D(this, f, linearLayoutH, L.H(this, f, R.string.sort_time, textViewI4));
                        LinearLayout.LayoutParams layoutParams = new LinearLayout.LayoutParams(-1, -2);
                        layoutParams.topMargin = i5;
                        linearLayout4.addView(linearLayoutD, layoutParams);
                        linearLayout.addView(linearLayout4);
                        String string2 = getString(R.string.ch_proc_cpu);
                        j.d.d(string2, "getString(...)");
                        C0018j c0018j = new C0018j(this, string2);
                        c0018j.getChart().f = true;
                        c0018j.getChart().f292e = 5.0f;
                        String string3 = getString(R.string.ch_proc_mem);
                        j.d.d(string3, "getString(...)");
                        C0018j c0018j2 = new C0018j(this, string3);
                        c0018j2.getChart().f = true;
                        c0018j2.getChart().f292e = 1.0f;
                        c0018j2.getChart().f293g = r1.f455c;
                        C0016i chart = c0018j2.getChart();
                        C0010f c0010f = new C0010f(this, 7);
                        chart.getClass();
                        chart.f294h = c0010f;
                        L.z(c0050z0, c0018j, c0018j2);
                        LinearLayout.LayoutParams layoutParams2 = new LinearLayout.LayoutParams(-1, -2);
                        layoutParams2.topMargin = i5;
                        linearLayout.addView(c0018j, layoutParams2);
                        linearLayout.addView(c0018j2);
                        l lVar = new l(0);
                        lVar.f678b = new F0();
                        M0 m0 = new M0(c0050z0, lVar, c0018j, c0018j2);
                        l lVar2 = new l(0);
                        ArrayList arrayList = i1Var.k;
                        Iterator it = arrayList.iterator();
                        while (true) {
                            if (!it.hasNext()) {
                                obj = null;
                                break;
                            }
                            Object next = it.next();
                            Iterator it2 = it;
                            int i11 = ((C0050z0) next).f544a;
                            obj = next;
                            int i12 = c0050z0.f545b;
                            if (i11 == i12 && i12 != i8) {
                                break;
                            } else {
                                it = it2;
                            }
                        }
                        C0050z0 c0050z1 = (C0050z0) obj;
                        if (c0050z1 != null) {
                            String string4 = getString(R.string.d_parent);
                            j.d.d(string4, "getString(...)");
                            L.F(linearLayout, this, f, string4);
                            i2 = i10;
                            L.C(linearLayout, this, f, lVar2, c0050z1, true);
                        } else {
                            i2 = i10;
                        }
                        ArrayList arrayList2 = new ArrayList();
                        for (Object obj2 : arrayList) {
                            C0050z0 c0050z2 = (C0050z0) obj2;
                            if (c0050z2.f545b == i8 && c0050z2.f544a != i8) {
                                arrayList2.add(obj2);
                            }
                        }
                        List listY = e.g.y(arrayList2, new C0049z(6));
                        if (listY.isEmpty()) {
                            i3 = i8;
                            r14 = r2;
                        } else {
                            String string5 = getString(R.string.d_children, Integer.valueOf(listY.size()));
                            j.d.d(string5, "getString(...)");
                            ?? r15 = linearLayout;
                            L.F(r15, this, f, string5);
                            int i13 = 30;
                            Iterator it3 = e.g.z(listY, 30).iterator();
                            while (it3.hasNext()) {
                                L.C(r15, this, f, lVar2, (C0050z0) it3.next(), false);
                                i13 = i13;
                                listY = listY;
                                i8 = i8;
                            }
                            List list = listY;
                            i3 = i8;
                            int i14 = i13;
                            r14 = r15;
                            if (list.size() > i14) {
                                TextView textView4 = new TextView(this);
                                textView4.setText(getString(R.string.d_more, Integer.valueOf(list.size() - i14)));
                                textView4.setTextSize(12.0f);
                                textView4.setTextColor(r1.f466p);
                                textView4.setPadding((int) (4.0f * f), i2, 0, 0);
                                r15.addView(textView4);
                                r14 = r15;
                            }
                        }
                        final TextView textView5 = new TextView(this);
                        textView5.setTextSize(13.0f);
                        int i15 = r1.f453a;
                        textView5.setTextColor(r1.f465o);
                        textView5.setLineSpacing(0.0f, 1.2f);
                        textView5.setTextIsSelectable(true);
                        textView5.setText(L.b(this, c0050z0, i1Var));
                        int i16 = (int) (4.0f * f);
                        int i17 = (int) (10.0f * f);
                        textView5.setPadding(i16, i17, i16, i17);
                        r14.addView(textView5);
                        final int i18 = 0;
                        final l lVar3 = new l(0);
                        lVar3.f678b = "";
                        lVar.f678b = new i.p() { // from class: b.G0
                            @Override // i.p
                            public final Object a(Object obj3, Object obj4) {
                                C0050z0 c0050z3 = (C0050z0) obj3;
                                i1 i1Var2 = (i1) obj4;
                                j.d.e(c0050z3, "q");
                                j.d.e(i1Var2, "snap");
                                L.A(textViewI, textViewI2, textViewI3, textViewI4, c0050z3, i1Var2);
                                String str3 = L.b(this.f69a, c0050z3, i1Var2) + lVar3.f678b;
                                TextView textView6 = textView5;
                                if (!textView6.hasSelection() && !j.d.a(textView6.getText().toString(), str3)) {
                                    textView6.setText(str3);
                                }
                                return d.g.f617c;
                            }
                        };
                        ?? builder = new AlertDialog.Builder(this);
                        ?? scrollView = new ScrollView(this);
                        scrollView.addView(r14);
                        P0 p0 = null;
                        final AlertDialog alertDialogCreate = builder.setView(scrollView).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).create();
                        lVar2.f678b = alertDialogCreate;
                        Context context = W0.f183a;
                        W0.a(m0);
                        final int i19 = 1;
                        alertDialogCreate.setOnDismissListener(new M(m0, i19));
                        P0 p1 = (P0) this.f646p.get(Integer.valueOf(i3));
                        if (p1 != null && p1.f154c != null && p1.f155d > 0) {
                            p0 = p1;
                        }
                        if (p0 != null) {
                            L.w(r14, this, alertDialogCreate, f, p0.f ? R.string.act_expand : R.string.act_collapse, false, false, new a(this) { // from class: b.H0

                                /* JADX INFO: renamed from: b, reason: collision with root package name */
                                public final /* synthetic */ MainActivity f82b;

                                {
                                    this.f82b = this;
                                }

                                @Override // i.a
                                public final Object a() {
                                    C0050z0 c0050z3 = c0050z0;
                                    MainActivity mainActivity = this.f82b;
                                    switch (i18) {
                                        case 0:
                                            int i20 = c0050z3.f544a;
                                            HashSet hashSet = mainActivity.f645o;
                                            if (!hashSet.remove(Integer.valueOf(i20))) {
                                                hashSet.add(Integer.valueOf(i20));
                                            }
                                            mainActivity.n(false);
                                            break;
                                        case 1:
                                            L.K(mainActivity, c0050z3);
                                            break;
                                        case 2:
                                            final MainActivity mainActivity2 = this.f82b;
                                            j.d.e(mainActivity2, "a");
                                            final C0050z0 c0050z4 = c0050z0;
                                            j.d.e(c0050z4, "p");
                                            final float f2 = mainActivity2.getResources().getDisplayMetrics().density;
                                            final Q qI = L.i(mainActivity2, c0050z4);
                                            ((TextView) qI.f159c).setText(mainActivity2.getString(R.string.f_title_short));
                                            AlertDialog.Builder builder2 = new AlertDialog.Builder(mainActivity2);
                                            ScrollView scrollView2 = new ScrollView(mainActivity2);
                                            scrollView2.addView((LinearLayout) qI.f157a);
                                            final AlertDialog alertDialogCreate2 = builder2.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.refresh, (DialogInterface.OnClickListener) null).setPositiveButton(R.string.copy, (DialogInterface.OnClickListener) null).create();
                                            final j.l lVar4 = new j.l(0);
                                            lVar4.f678b = e.o.f629a;
                                            d.b[] bVarArr = {new d.b(J.f91a, Integer.valueOf(R.string.f_files)), new d.b(J.f93c, Integer.valueOf(R.string.f_sockets)), new d.b(J.f94d, Integer.valueOf(R.string.f_pipes)), new d.b(J.f92b, Integer.valueOf(R.string.f_devices)), new d.b(J.f95e, Integer.valueOf(R.string.f_other))};
                                            final LinkedHashMap linkedHashMap = new LinkedHashMap(e.r.o(5));
                                            for (int i21 = 0; i21 < 5; i21++) {
                                                d.b bVar = bVarArr[i21];
                                                linkedHashMap.put(bVar.f606a, bVar.f607b);
                                            }
                                            String string6 = mainActivity2.getString(R.string.ch_collecting);
                                            j.d.d(string6, "getString(...)");
                                            ((LinearLayout) qI.f158b).addView(L.p(mainActivity2, string6));
                                            alertDialogCreate2.show();
                                            int i22 = r1.f453a;
                                            r1.d(alertDialogCreate2);
                                            alertDialogCreate2.getButton(-3).setOnClickListener(new View.OnClickListener() { // from class: b.O
                                                @Override // android.view.View.OnClickListener
                                                public final void onClick(View view2) {
                                                    L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                                }
                                            });
                                            int i23 = 1;
                                            alertDialogCreate2.getButton(-1).setOnClickListener(new ViewOnClickListenerC0039u(new N(lVar4, i23), mainActivity2, c0050z4, i23));
                                            L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                            break;
                                        case 3:
                                            mainActivity.getClass();
                                            j.d.e(c0050z3, "p");
                                            if (Build.VERSION.SDK_INT >= 33 && mainActivity.checkSelfPermission("android.permission.POST_NOTIFICATIONS") != 0) {
                                                mainActivity.requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"}, 1);
                                            }
                                            Q q2 = RecordService.k;
                                            Intent intentPutExtra = new Intent(mainActivity, (Class<?>) RecordService.class).putExtra("pkg", c0050z3.f556o).putExtra("name", c0050z3.f554m);
                                            String str3 = c0050z3.f557p;
                                            if (str3 == null) {
                                                str3 = c0050z3.f555n;
                                            }
                                            mainActivity.startForegroundService(intentPutExtra.putExtra("label", str3));
                                            String str4 = c0050z3.f557p;
                                            if (str4 == null) {
                                                str4 = c0050z3.f555n;
                                            }
                                            Toast.makeText(mainActivity, mainActivity.getString(R.string.rec_started, str4), 1).show();
                                            break;
                                        case 4:
                                            L.L(mainActivity, c0050z3, "TERM");
                                            break;
                                        case 5:
                                            L.L(mainActivity, c0050z3, "KILL");
                                            break;
                                        case 6:
                                            L.L(mainActivity, c0050z3, "CONT");
                                            break;
                                        default:
                                            L.L(mainActivity, c0050z3, "STOP");
                                            break;
                                    }
                                    return d.g.f617c;
                                }
                            }, 96);
                        }
                        L.w(r14, this, alertDialogCreate, r8, R.string.act_threads, false, true, new a(this) { // from class: b.H0

                            /* JADX INFO: renamed from: b, reason: collision with root package name */
                            public final /* synthetic */ MainActivity f82b;

                            {
                                this.f82b = this;
                            }

                            @Override // i.a
                            public final Object a() {
                                C0050z0 c0050z3 = c0050z0;
                                MainActivity mainActivity = this.f82b;
                                switch (i19) {
                                    case 0:
                                        int i20 = c0050z3.f544a;
                                        HashSet hashSet = mainActivity.f645o;
                                        if (!hashSet.remove(Integer.valueOf(i20))) {
                                            hashSet.add(Integer.valueOf(i20));
                                        }
                                        mainActivity.n(false);
                                        break;
                                    case 1:
                                        L.K(mainActivity, c0050z3);
                                        break;
                                    case 2:
                                        final MainActivity mainActivity2 = this.f82b;
                                        j.d.e(mainActivity2, "a");
                                        final C0050z0 c0050z4 = c0050z0;
                                        j.d.e(c0050z4, "p");
                                        final float f2 = mainActivity2.getResources().getDisplayMetrics().density;
                                        final Q qI = L.i(mainActivity2, c0050z4);
                                        ((TextView) qI.f159c).setText(mainActivity2.getString(R.string.f_title_short));
                                        AlertDialog.Builder builder2 = new AlertDialog.Builder(mainActivity2);
                                        ScrollView scrollView2 = new ScrollView(mainActivity2);
                                        scrollView2.addView((LinearLayout) qI.f157a);
                                        final AlertDialog alertDialogCreate2 = builder2.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.refresh, (DialogInterface.OnClickListener) null).setPositiveButton(R.string.copy, (DialogInterface.OnClickListener) null).create();
                                        final j.l lVar4 = new j.l(0);
                                        lVar4.f678b = e.o.f629a;
                                        d.b[] bVarArr = {new d.b(J.f91a, Integer.valueOf(R.string.f_files)), new d.b(J.f93c, Integer.valueOf(R.string.f_sockets)), new d.b(J.f94d, Integer.valueOf(R.string.f_pipes)), new d.b(J.f92b, Integer.valueOf(R.string.f_devices)), new d.b(J.f95e, Integer.valueOf(R.string.f_other))};
                                        final LinkedHashMap linkedHashMap = new LinkedHashMap(e.r.o(5));
                                        for (int i21 = 0; i21 < 5; i21++) {
                                            d.b bVar = bVarArr[i21];
                                            linkedHashMap.put(bVar.f606a, bVar.f607b);
                                        }
                                        String string6 = mainActivity2.getString(R.string.ch_collecting);
                                        j.d.d(string6, "getString(...)");
                                        ((LinearLayout) qI.f158b).addView(L.p(mainActivity2, string6));
                                        alertDialogCreate2.show();
                                        int i22 = r1.f453a;
                                        r1.d(alertDialogCreate2);
                                        alertDialogCreate2.getButton(-3).setOnClickListener(new View.OnClickListener() { // from class: b.O
                                            @Override // android.view.View.OnClickListener
                                            public final void onClick(View view2) {
                                                L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                            }
                                        });
                                        int i23 = 1;
                                        alertDialogCreate2.getButton(-1).setOnClickListener(new ViewOnClickListenerC0039u(new N(lVar4, i23), mainActivity2, c0050z4, i23));
                                        L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                        break;
                                    case 3:
                                        mainActivity.getClass();
                                        j.d.e(c0050z3, "p");
                                        if (Build.VERSION.SDK_INT >= 33 && mainActivity.checkSelfPermission("android.permission.POST_NOTIFICATIONS") != 0) {
                                            mainActivity.requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"}, 1);
                                        }
                                        Q q2 = RecordService.k;
                                        Intent intentPutExtra = new Intent(mainActivity, (Class<?>) RecordService.class).putExtra("pkg", c0050z3.f556o).putExtra("name", c0050z3.f554m);
                                        String str3 = c0050z3.f557p;
                                        if (str3 == null) {
                                            str3 = c0050z3.f555n;
                                        }
                                        mainActivity.startForegroundService(intentPutExtra.putExtra("label", str3));
                                        String str4 = c0050z3.f557p;
                                        if (str4 == null) {
                                            str4 = c0050z3.f555n;
                                        }
                                        Toast.makeText(mainActivity, mainActivity.getString(R.string.rec_started, str4), 1).show();
                                        break;
                                    case 4:
                                        L.L(mainActivity, c0050z3, "TERM");
                                        break;
                                    case 5:
                                        L.L(mainActivity, c0050z3, "KILL");
                                        break;
                                    case 6:
                                        L.L(mainActivity, c0050z3, "CONT");
                                        break;
                                    default:
                                        L.L(mainActivity, c0050z3, "STOP");
                                        break;
                                }
                                return d.g.f617c;
                            }
                        }, 32);
                        final int i20 = 2;
                        L.w(r14, this, alertDialogCreate, r8, R.string.act_files, false, true, new a(this) { // from class: b.H0

                            /* JADX INFO: renamed from: b, reason: collision with root package name */
                            public final /* synthetic */ MainActivity f82b;

                            {
                                this.f82b = this;
                            }

                            @Override // i.a
                            public final Object a() {
                                C0050z0 c0050z3 = c0050z0;
                                MainActivity mainActivity = this.f82b;
                                switch (i20) {
                                    case 0:
                                        int i21 = c0050z3.f544a;
                                        HashSet hashSet = mainActivity.f645o;
                                        if (!hashSet.remove(Integer.valueOf(i21))) {
                                            hashSet.add(Integer.valueOf(i21));
                                        }
                                        mainActivity.n(false);
                                        break;
                                    case 1:
                                        L.K(mainActivity, c0050z3);
                                        break;
                                    case 2:
                                        final MainActivity mainActivity2 = this.f82b;
                                        j.d.e(mainActivity2, "a");
                                        final C0050z0 c0050z4 = c0050z0;
                                        j.d.e(c0050z4, "p");
                                        final float f2 = mainActivity2.getResources().getDisplayMetrics().density;
                                        final Q qI = L.i(mainActivity2, c0050z4);
                                        ((TextView) qI.f159c).setText(mainActivity2.getString(R.string.f_title_short));
                                        AlertDialog.Builder builder2 = new AlertDialog.Builder(mainActivity2);
                                        ScrollView scrollView2 = new ScrollView(mainActivity2);
                                        scrollView2.addView((LinearLayout) qI.f157a);
                                        final AlertDialog alertDialogCreate2 = builder2.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.refresh, (DialogInterface.OnClickListener) null).setPositiveButton(R.string.copy, (DialogInterface.OnClickListener) null).create();
                                        final j.l lVar4 = new j.l(0);
                                        lVar4.f678b = e.o.f629a;
                                        d.b[] bVarArr = {new d.b(J.f91a, Integer.valueOf(R.string.f_files)), new d.b(J.f93c, Integer.valueOf(R.string.f_sockets)), new d.b(J.f94d, Integer.valueOf(R.string.f_pipes)), new d.b(J.f92b, Integer.valueOf(R.string.f_devices)), new d.b(J.f95e, Integer.valueOf(R.string.f_other))};
                                        final LinkedHashMap linkedHashMap = new LinkedHashMap(e.r.o(5));
                                        for (int i22 = 0; i22 < 5; i22++) {
                                            d.b bVar = bVarArr[i22];
                                            linkedHashMap.put(bVar.f606a, bVar.f607b);
                                        }
                                        String string6 = mainActivity2.getString(R.string.ch_collecting);
                                        j.d.d(string6, "getString(...)");
                                        ((LinearLayout) qI.f158b).addView(L.p(mainActivity2, string6));
                                        alertDialogCreate2.show();
                                        int i23 = r1.f453a;
                                        r1.d(alertDialogCreate2);
                                        alertDialogCreate2.getButton(-3).setOnClickListener(new View.OnClickListener() { // from class: b.O
                                            @Override // android.view.View.OnClickListener
                                            public final void onClick(View view2) {
                                                L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                            }
                                        });
                                        int i24 = 1;
                                        alertDialogCreate2.getButton(-1).setOnClickListener(new ViewOnClickListenerC0039u(new N(lVar4, i24), mainActivity2, c0050z4, i24));
                                        L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                        break;
                                    case 3:
                                        mainActivity.getClass();
                                        j.d.e(c0050z3, "p");
                                        if (Build.VERSION.SDK_INT >= 33 && mainActivity.checkSelfPermission("android.permission.POST_NOTIFICATIONS") != 0) {
                                            mainActivity.requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"}, 1);
                                        }
                                        Q q2 = RecordService.k;
                                        Intent intentPutExtra = new Intent(mainActivity, (Class<?>) RecordService.class).putExtra("pkg", c0050z3.f556o).putExtra("name", c0050z3.f554m);
                                        String str3 = c0050z3.f557p;
                                        if (str3 == null) {
                                            str3 = c0050z3.f555n;
                                        }
                                        mainActivity.startForegroundService(intentPutExtra.putExtra("label", str3));
                                        String str4 = c0050z3.f557p;
                                        if (str4 == null) {
                                            str4 = c0050z3.f555n;
                                        }
                                        Toast.makeText(mainActivity, mainActivity.getString(R.string.rec_started, str4), 1).show();
                                        break;
                                    case 4:
                                        L.L(mainActivity, c0050z3, "TERM");
                                        break;
                                    case 5:
                                        L.L(mainActivity, c0050z3, "KILL");
                                        break;
                                    case 6:
                                        L.L(mainActivity, c0050z3, "CONT");
                                        break;
                                    default:
                                        L.L(mainActivity, c0050z3, "STOP");
                                        break;
                                }
                                return d.g.f617c;
                            }
                        }, 32);
                        L.w(r14, this, alertDialogCreate, r8, R.string.act_copy, false, true, new E(c0050z0, this, textView5, 3), 32);
                        Q q2 = RecordService.k;
                        if (q2 != null) {
                            String str3 = (String) q2.f157a;
                            if (str3 != null ? j.d.a(c0050z0.f556o, str3) : j.d.a(c0050z0.f554m, (String) q2.f158b)) {
                                L.w(r14, this, alertDialogCreate, r8, R.string.act_record_stop, true, false, new C0010f(this, 6), 64);
                            }
                        } else if (i1Var.a()) {
                            final int i21 = 3;
                            L.w(r14, this, alertDialogCreate, f, R.string.act_record, false, false, new a(this) { // from class: b.H0

                                /* JADX INFO: renamed from: b, reason: collision with root package name */
                                public final /* synthetic */ MainActivity f82b;

                                {
                                    this.f82b = this;
                                }

                                @Override // i.a
                                public final Object a() {
                                    C0050z0 c0050z3 = c0050z0;
                                    MainActivity mainActivity = this.f82b;
                                    switch (i21) {
                                        case 0:
                                            int i22 = c0050z3.f544a;
                                            HashSet hashSet = mainActivity.f645o;
                                            if (!hashSet.remove(Integer.valueOf(i22))) {
                                                hashSet.add(Integer.valueOf(i22));
                                            }
                                            mainActivity.n(false);
                                            break;
                                        case 1:
                                            L.K(mainActivity, c0050z3);
                                            break;
                                        case 2:
                                            final MainActivity mainActivity2 = this.f82b;
                                            j.d.e(mainActivity2, "a");
                                            final C0050z0 c0050z4 = c0050z0;
                                            j.d.e(c0050z4, "p");
                                            final float f2 = mainActivity2.getResources().getDisplayMetrics().density;
                                            final Q qI = L.i(mainActivity2, c0050z4);
                                            ((TextView) qI.f159c).setText(mainActivity2.getString(R.string.f_title_short));
                                            AlertDialog.Builder builder2 = new AlertDialog.Builder(mainActivity2);
                                            ScrollView scrollView2 = new ScrollView(mainActivity2);
                                            scrollView2.addView((LinearLayout) qI.f157a);
                                            final AlertDialog alertDialogCreate2 = builder2.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.refresh, (DialogInterface.OnClickListener) null).setPositiveButton(R.string.copy, (DialogInterface.OnClickListener) null).create();
                                            final j.l lVar4 = new j.l(0);
                                            lVar4.f678b = e.o.f629a;
                                            d.b[] bVarArr = {new d.b(J.f91a, Integer.valueOf(R.string.f_files)), new d.b(J.f93c, Integer.valueOf(R.string.f_sockets)), new d.b(J.f94d, Integer.valueOf(R.string.f_pipes)), new d.b(J.f92b, Integer.valueOf(R.string.f_devices)), new d.b(J.f95e, Integer.valueOf(R.string.f_other))};
                                            final LinkedHashMap linkedHashMap = new LinkedHashMap(e.r.o(5));
                                            for (int i23 = 0; i23 < 5; i23++) {
                                                d.b bVar = bVarArr[i23];
                                                linkedHashMap.put(bVar.f606a, bVar.f607b);
                                            }
                                            String string6 = mainActivity2.getString(R.string.ch_collecting);
                                            j.d.d(string6, "getString(...)");
                                            ((LinearLayout) qI.f158b).addView(L.p(mainActivity2, string6));
                                            alertDialogCreate2.show();
                                            int i24 = r1.f453a;
                                            r1.d(alertDialogCreate2);
                                            alertDialogCreate2.getButton(-3).setOnClickListener(new View.OnClickListener() { // from class: b.O
                                                @Override // android.view.View.OnClickListener
                                                public final void onClick(View view2) {
                                                    L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                                }
                                            });
                                            int i25 = 1;
                                            alertDialogCreate2.getButton(-1).setOnClickListener(new ViewOnClickListenerC0039u(new N(lVar4, i25), mainActivity2, c0050z4, i25));
                                            L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                            break;
                                        case 3:
                                            mainActivity.getClass();
                                            j.d.e(c0050z3, "p");
                                            if (Build.VERSION.SDK_INT >= 33 && mainActivity.checkSelfPermission("android.permission.POST_NOTIFICATIONS") != 0) {
                                                mainActivity.requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"}, 1);
                                            }
                                            Q q3 = RecordService.k;
                                            Intent intentPutExtra = new Intent(mainActivity, (Class<?>) RecordService.class).putExtra("pkg", c0050z3.f556o).putExtra("name", c0050z3.f554m);
                                            String str4 = c0050z3.f557p;
                                            if (str4 == null) {
                                                str4 = c0050z3.f555n;
                                            }
                                            mainActivity.startForegroundService(intentPutExtra.putExtra("label", str4));
                                            String str5 = c0050z3.f557p;
                                            if (str5 == null) {
                                                str5 = c0050z3.f555n;
                                            }
                                            Toast.makeText(mainActivity, mainActivity.getString(R.string.rec_started, str5), 1).show();
                                            break;
                                        case 4:
                                            L.L(mainActivity, c0050z3, "TERM");
                                            break;
                                        case 5:
                                            L.L(mainActivity, c0050z3, "KILL");
                                            break;
                                        case 6:
                                            L.L(mainActivity, c0050z3, "CONT");
                                            break;
                                        default:
                                            L.L(mainActivity, c0050z3, "STOP");
                                            break;
                                    }
                                    return d.g.f617c;
                                }
                            }, 96);
                        }
                        final int i22 = 4;
                        L.w(r14, this, alertDialogCreate, r8, R.string.act_term, false, false, new a(this) { // from class: b.H0

                            /* JADX INFO: renamed from: b, reason: collision with root package name */
                            public final /* synthetic */ MainActivity f82b;

                            {
                                this.f82b = this;
                            }

                            @Override // i.a
                            public final Object a() {
                                C0050z0 c0050z3 = c0050z0;
                                MainActivity mainActivity = this.f82b;
                                switch (i22) {
                                    case 0:
                                        int i23 = c0050z3.f544a;
                                        HashSet hashSet = mainActivity.f645o;
                                        if (!hashSet.remove(Integer.valueOf(i23))) {
                                            hashSet.add(Integer.valueOf(i23));
                                        }
                                        mainActivity.n(false);
                                        break;
                                    case 1:
                                        L.K(mainActivity, c0050z3);
                                        break;
                                    case 2:
                                        final MainActivity mainActivity2 = this.f82b;
                                        j.d.e(mainActivity2, "a");
                                        final C0050z0 c0050z4 = c0050z0;
                                        j.d.e(c0050z4, "p");
                                        final float f2 = mainActivity2.getResources().getDisplayMetrics().density;
                                        final Q qI = L.i(mainActivity2, c0050z4);
                                        ((TextView) qI.f159c).setText(mainActivity2.getString(R.string.f_title_short));
                                        AlertDialog.Builder builder2 = new AlertDialog.Builder(mainActivity2);
                                        ScrollView scrollView2 = new ScrollView(mainActivity2);
                                        scrollView2.addView((LinearLayout) qI.f157a);
                                        final AlertDialog alertDialogCreate2 = builder2.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.refresh, (DialogInterface.OnClickListener) null).setPositiveButton(R.string.copy, (DialogInterface.OnClickListener) null).create();
                                        final j.l lVar4 = new j.l(0);
                                        lVar4.f678b = e.o.f629a;
                                        d.b[] bVarArr = {new d.b(J.f91a, Integer.valueOf(R.string.f_files)), new d.b(J.f93c, Integer.valueOf(R.string.f_sockets)), new d.b(J.f94d, Integer.valueOf(R.string.f_pipes)), new d.b(J.f92b, Integer.valueOf(R.string.f_devices)), new d.b(J.f95e, Integer.valueOf(R.string.f_other))};
                                        final LinkedHashMap linkedHashMap = new LinkedHashMap(e.r.o(5));
                                        for (int i24 = 0; i24 < 5; i24++) {
                                            d.b bVar = bVarArr[i24];
                                            linkedHashMap.put(bVar.f606a, bVar.f607b);
                                        }
                                        String string6 = mainActivity2.getString(R.string.ch_collecting);
                                        j.d.d(string6, "getString(...)");
                                        ((LinearLayout) qI.f158b).addView(L.p(mainActivity2, string6));
                                        alertDialogCreate2.show();
                                        int i25 = r1.f453a;
                                        r1.d(alertDialogCreate2);
                                        alertDialogCreate2.getButton(-3).setOnClickListener(new View.OnClickListener() { // from class: b.O
                                            @Override // android.view.View.OnClickListener
                                            public final void onClick(View view2) {
                                                L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                            }
                                        });
                                        int i26 = 1;
                                        alertDialogCreate2.getButton(-1).setOnClickListener(new ViewOnClickListenerC0039u(new N(lVar4, i26), mainActivity2, c0050z4, i26));
                                        L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                        break;
                                    case 3:
                                        mainActivity.getClass();
                                        j.d.e(c0050z3, "p");
                                        if (Build.VERSION.SDK_INT >= 33 && mainActivity.checkSelfPermission("android.permission.POST_NOTIFICATIONS") != 0) {
                                            mainActivity.requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"}, 1);
                                        }
                                        Q q3 = RecordService.k;
                                        Intent intentPutExtra = new Intent(mainActivity, (Class<?>) RecordService.class).putExtra("pkg", c0050z3.f556o).putExtra("name", c0050z3.f554m);
                                        String str4 = c0050z3.f557p;
                                        if (str4 == null) {
                                            str4 = c0050z3.f555n;
                                        }
                                        mainActivity.startForegroundService(intentPutExtra.putExtra("label", str4));
                                        String str5 = c0050z3.f557p;
                                        if (str5 == null) {
                                            str5 = c0050z3.f555n;
                                        }
                                        Toast.makeText(mainActivity, mainActivity.getString(R.string.rec_started, str5), 1).show();
                                        break;
                                    case 4:
                                        L.L(mainActivity, c0050z3, "TERM");
                                        break;
                                    case 5:
                                        L.L(mainActivity, c0050z3, "KILL");
                                        break;
                                    case 6:
                                        L.L(mainActivity, c0050z3, "CONT");
                                        break;
                                    default:
                                        L.L(mainActivity, c0050z3, "STOP");
                                        break;
                                }
                                return d.g.f617c;
                            }
                        }, 96);
                        final int i23 = 5;
                        L.w(r14, this, alertDialogCreate, r8, R.string.act_kill, true, false, new a(this) { // from class: b.H0

                            /* JADX INFO: renamed from: b, reason: collision with root package name */
                            public final /* synthetic */ MainActivity f82b;

                            {
                                this.f82b = this;
                            }

                            @Override // i.a
                            public final Object a() {
                                C0050z0 c0050z3 = c0050z0;
                                MainActivity mainActivity = this.f82b;
                                switch (i23) {
                                    case 0:
                                        int i24 = c0050z3.f544a;
                                        HashSet hashSet = mainActivity.f645o;
                                        if (!hashSet.remove(Integer.valueOf(i24))) {
                                            hashSet.add(Integer.valueOf(i24));
                                        }
                                        mainActivity.n(false);
                                        break;
                                    case 1:
                                        L.K(mainActivity, c0050z3);
                                        break;
                                    case 2:
                                        final MainActivity mainActivity2 = this.f82b;
                                        j.d.e(mainActivity2, "a");
                                        final C0050z0 c0050z4 = c0050z0;
                                        j.d.e(c0050z4, "p");
                                        final float f2 = mainActivity2.getResources().getDisplayMetrics().density;
                                        final Q qI = L.i(mainActivity2, c0050z4);
                                        ((TextView) qI.f159c).setText(mainActivity2.getString(R.string.f_title_short));
                                        AlertDialog.Builder builder2 = new AlertDialog.Builder(mainActivity2);
                                        ScrollView scrollView2 = new ScrollView(mainActivity2);
                                        scrollView2.addView((LinearLayout) qI.f157a);
                                        final AlertDialog alertDialogCreate2 = builder2.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.refresh, (DialogInterface.OnClickListener) null).setPositiveButton(R.string.copy, (DialogInterface.OnClickListener) null).create();
                                        final j.l lVar4 = new j.l(0);
                                        lVar4.f678b = e.o.f629a;
                                        d.b[] bVarArr = {new d.b(J.f91a, Integer.valueOf(R.string.f_files)), new d.b(J.f93c, Integer.valueOf(R.string.f_sockets)), new d.b(J.f94d, Integer.valueOf(R.string.f_pipes)), new d.b(J.f92b, Integer.valueOf(R.string.f_devices)), new d.b(J.f95e, Integer.valueOf(R.string.f_other))};
                                        final LinkedHashMap linkedHashMap = new LinkedHashMap(e.r.o(5));
                                        for (int i25 = 0; i25 < 5; i25++) {
                                            d.b bVar = bVarArr[i25];
                                            linkedHashMap.put(bVar.f606a, bVar.f607b);
                                        }
                                        String string6 = mainActivity2.getString(R.string.ch_collecting);
                                        j.d.d(string6, "getString(...)");
                                        ((LinearLayout) qI.f158b).addView(L.p(mainActivity2, string6));
                                        alertDialogCreate2.show();
                                        int i26 = r1.f453a;
                                        r1.d(alertDialogCreate2);
                                        alertDialogCreate2.getButton(-3).setOnClickListener(new View.OnClickListener() { // from class: b.O
                                            @Override // android.view.View.OnClickListener
                                            public final void onClick(View view2) {
                                                L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                            }
                                        });
                                        int i27 = 1;
                                        alertDialogCreate2.getButton(-1).setOnClickListener(new ViewOnClickListenerC0039u(new N(lVar4, i27), mainActivity2, c0050z4, i27));
                                        L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                        break;
                                    case 3:
                                        mainActivity.getClass();
                                        j.d.e(c0050z3, "p");
                                        if (Build.VERSION.SDK_INT >= 33 && mainActivity.checkSelfPermission("android.permission.POST_NOTIFICATIONS") != 0) {
                                            mainActivity.requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"}, 1);
                                        }
                                        Q q3 = RecordService.k;
                                        Intent intentPutExtra = new Intent(mainActivity, (Class<?>) RecordService.class).putExtra("pkg", c0050z3.f556o).putExtra("name", c0050z3.f554m);
                                        String str4 = c0050z3.f557p;
                                        if (str4 == null) {
                                            str4 = c0050z3.f555n;
                                        }
                                        mainActivity.startForegroundService(intentPutExtra.putExtra("label", str4));
                                        String str5 = c0050z3.f557p;
                                        if (str5 == null) {
                                            str5 = c0050z3.f555n;
                                        }
                                        Toast.makeText(mainActivity, mainActivity.getString(R.string.rec_started, str5), 1).show();
                                        break;
                                    case 4:
                                        L.L(mainActivity, c0050z3, "TERM");
                                        break;
                                    case 5:
                                        L.L(mainActivity, c0050z3, "KILL");
                                        break;
                                    case 6:
                                        L.L(mainActivity, c0050z3, "CONT");
                                        break;
                                    default:
                                        L.L(mainActivity, c0050z3, "STOP");
                                        break;
                                }
                                return d.g.f617c;
                            }
                        }, 64);
                        if (c2 == 'T') {
                            final int i24 = 6;
                            L.w(r14, this, alertDialogCreate, r8, R.string.act_cont, false, false, new a(this) { // from class: b.H0

                                /* JADX INFO: renamed from: b, reason: collision with root package name */
                                public final /* synthetic */ MainActivity f82b;

                                {
                                    this.f82b = this;
                                }

                                @Override // i.a
                                public final Object a() {
                                    C0050z0 c0050z3 = c0050z0;
                                    MainActivity mainActivity = this.f82b;
                                    switch (i24) {
                                        case 0:
                                            int i25 = c0050z3.f544a;
                                            HashSet hashSet = mainActivity.f645o;
                                            if (!hashSet.remove(Integer.valueOf(i25))) {
                                                hashSet.add(Integer.valueOf(i25));
                                            }
                                            mainActivity.n(false);
                                            break;
                                        case 1:
                                            L.K(mainActivity, c0050z3);
                                            break;
                                        case 2:
                                            final MainActivity mainActivity2 = this.f82b;
                                            j.d.e(mainActivity2, "a");
                                            final C0050z0 c0050z4 = c0050z0;
                                            j.d.e(c0050z4, "p");
                                            final float f2 = mainActivity2.getResources().getDisplayMetrics().density;
                                            final Q qI = L.i(mainActivity2, c0050z4);
                                            ((TextView) qI.f159c).setText(mainActivity2.getString(R.string.f_title_short));
                                            AlertDialog.Builder builder2 = new AlertDialog.Builder(mainActivity2);
                                            ScrollView scrollView2 = new ScrollView(mainActivity2);
                                            scrollView2.addView((LinearLayout) qI.f157a);
                                            final AlertDialog alertDialogCreate2 = builder2.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.refresh, (DialogInterface.OnClickListener) null).setPositiveButton(R.string.copy, (DialogInterface.OnClickListener) null).create();
                                            final j.l lVar4 = new j.l(0);
                                            lVar4.f678b = e.o.f629a;
                                            d.b[] bVarArr = {new d.b(J.f91a, Integer.valueOf(R.string.f_files)), new d.b(J.f93c, Integer.valueOf(R.string.f_sockets)), new d.b(J.f94d, Integer.valueOf(R.string.f_pipes)), new d.b(J.f92b, Integer.valueOf(R.string.f_devices)), new d.b(J.f95e, Integer.valueOf(R.string.f_other))};
                                            final LinkedHashMap linkedHashMap = new LinkedHashMap(e.r.o(5));
                                            for (int i26 = 0; i26 < 5; i26++) {
                                                d.b bVar = bVarArr[i26];
                                                linkedHashMap.put(bVar.f606a, bVar.f607b);
                                            }
                                            String string6 = mainActivity2.getString(R.string.ch_collecting);
                                            j.d.d(string6, "getString(...)");
                                            ((LinearLayout) qI.f158b).addView(L.p(mainActivity2, string6));
                                            alertDialogCreate2.show();
                                            int i27 = r1.f453a;
                                            r1.d(alertDialogCreate2);
                                            alertDialogCreate2.getButton(-3).setOnClickListener(new View.OnClickListener() { // from class: b.O
                                                @Override // android.view.View.OnClickListener
                                                public final void onClick(View view2) {
                                                    L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                                }
                                            });
                                            int i28 = 1;
                                            alertDialogCreate2.getButton(-1).setOnClickListener(new ViewOnClickListenerC0039u(new N(lVar4, i28), mainActivity2, c0050z4, i28));
                                            L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                            break;
                                        case 3:
                                            mainActivity.getClass();
                                            j.d.e(c0050z3, "p");
                                            if (Build.VERSION.SDK_INT >= 33 && mainActivity.checkSelfPermission("android.permission.POST_NOTIFICATIONS") != 0) {
                                                mainActivity.requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"}, 1);
                                            }
                                            Q q3 = RecordService.k;
                                            Intent intentPutExtra = new Intent(mainActivity, (Class<?>) RecordService.class).putExtra("pkg", c0050z3.f556o).putExtra("name", c0050z3.f554m);
                                            String str4 = c0050z3.f557p;
                                            if (str4 == null) {
                                                str4 = c0050z3.f555n;
                                            }
                                            mainActivity.startForegroundService(intentPutExtra.putExtra("label", str4));
                                            String str5 = c0050z3.f557p;
                                            if (str5 == null) {
                                                str5 = c0050z3.f555n;
                                            }
                                            Toast.makeText(mainActivity, mainActivity.getString(R.string.rec_started, str5), 1).show();
                                            break;
                                        case 4:
                                            L.L(mainActivity, c0050z3, "TERM");
                                            break;
                                        case 5:
                                            L.L(mainActivity, c0050z3, "KILL");
                                            break;
                                        case 6:
                                            L.L(mainActivity, c0050z3, "CONT");
                                            break;
                                        default:
                                            L.L(mainActivity, c0050z3, "STOP");
                                            break;
                                    }
                                    return d.g.f617c;
                                }
                            }, 96);
                        } else {
                            final int i25 = 7;
                            L.w(r14, this, alertDialogCreate, r8, R.string.act_stop, false, false, new a(this) { // from class: b.H0

                                /* JADX INFO: renamed from: b, reason: collision with root package name */
                                public final /* synthetic */ MainActivity f82b;

                                {
                                    this.f82b = this;
                                }

                                @Override // i.a
                                public final Object a() {
                                    C0050z0 c0050z3 = c0050z0;
                                    MainActivity mainActivity = this.f82b;
                                    switch (i25) {
                                        case 0:
                                            int i26 = c0050z3.f544a;
                                            HashSet hashSet = mainActivity.f645o;
                                            if (!hashSet.remove(Integer.valueOf(i26))) {
                                                hashSet.add(Integer.valueOf(i26));
                                            }
                                            mainActivity.n(false);
                                            break;
                                        case 1:
                                            L.K(mainActivity, c0050z3);
                                            break;
                                        case 2:
                                            final MainActivity mainActivity2 = this.f82b;
                                            j.d.e(mainActivity2, "a");
                                            final C0050z0 c0050z4 = c0050z0;
                                            j.d.e(c0050z4, "p");
                                            final float f2 = mainActivity2.getResources().getDisplayMetrics().density;
                                            final Q qI = L.i(mainActivity2, c0050z4);
                                            ((TextView) qI.f159c).setText(mainActivity2.getString(R.string.f_title_short));
                                            AlertDialog.Builder builder2 = new AlertDialog.Builder(mainActivity2);
                                            ScrollView scrollView2 = new ScrollView(mainActivity2);
                                            scrollView2.addView((LinearLayout) qI.f157a);
                                            final AlertDialog alertDialogCreate2 = builder2.setView(scrollView2).setNegativeButton(R.string.close, (DialogInterface.OnClickListener) null).setNeutralButton(R.string.refresh, (DialogInterface.OnClickListener) null).setPositiveButton(R.string.copy, (DialogInterface.OnClickListener) null).create();
                                            final j.l lVar4 = new j.l(0);
                                            lVar4.f678b = e.o.f629a;
                                            d.b[] bVarArr = {new d.b(J.f91a, Integer.valueOf(R.string.f_files)), new d.b(J.f93c, Integer.valueOf(R.string.f_sockets)), new d.b(J.f94d, Integer.valueOf(R.string.f_pipes)), new d.b(J.f92b, Integer.valueOf(R.string.f_devices)), new d.b(J.f95e, Integer.valueOf(R.string.f_other))};
                                            final LinkedHashMap linkedHashMap = new LinkedHashMap(e.r.o(5));
                                            for (int i27 = 0; i27 < 5; i27++) {
                                                d.b bVar = bVarArr[i27];
                                                linkedHashMap.put(bVar.f606a, bVar.f607b);
                                            }
                                            String string6 = mainActivity2.getString(R.string.ch_collecting);
                                            j.d.d(string6, "getString(...)");
                                            ((LinearLayout) qI.f158b).addView(L.p(mainActivity2, string6));
                                            alertDialogCreate2.show();
                                            int i28 = r1.f453a;
                                            r1.d(alertDialogCreate2);
                                            alertDialogCreate2.getButton(-3).setOnClickListener(new View.OnClickListener() { // from class: b.O
                                                @Override // android.view.View.OnClickListener
                                                public final void onClick(View view2) {
                                                    L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                                }
                                            });
                                            int i29 = 1;
                                            alertDialogCreate2.getButton(-1).setOnClickListener(new ViewOnClickListenerC0039u(new N(lVar4, i29), mainActivity2, c0050z4, i29));
                                            L.J(c0050z4, alertDialogCreate2, lVar4, qI, mainActivity2, linkedHashMap, f2);
                                            break;
                                        case 3:
                                            mainActivity.getClass();
                                            j.d.e(c0050z3, "p");
                                            if (Build.VERSION.SDK_INT >= 33 && mainActivity.checkSelfPermission("android.permission.POST_NOTIFICATIONS") != 0) {
                                                mainActivity.requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"}, 1);
                                            }
                                            Q q3 = RecordService.k;
                                            Intent intentPutExtra = new Intent(mainActivity, (Class<?>) RecordService.class).putExtra("pkg", c0050z3.f556o).putExtra("name", c0050z3.f554m);
                                            String str4 = c0050z3.f557p;
                                            if (str4 == null) {
                                                str4 = c0050z3.f555n;
                                            }
                                            mainActivity.startForegroundService(intentPutExtra.putExtra("label", str4));
                                            String str5 = c0050z3.f557p;
                                            if (str5 == null) {
                                                str5 = c0050z3.f555n;
                                            }
                                            Toast.makeText(mainActivity, mainActivity.getString(R.string.rec_started, str5), 1).show();
                                            break;
                                        case 4:
                                            L.L(mainActivity, c0050z3, "TERM");
                                            break;
                                        case 5:
                                            L.L(mainActivity, c0050z3, "KILL");
                                            break;
                                        case 6:
                                            L.L(mainActivity, c0050z3, "CONT");
                                            break;
                                        default:
                                            L.L(mainActivity, c0050z3, "STOP");
                                            break;
                                    }
                                    return d.g.f617c;
                                }
                            }, 96);
                        }
                        String str4 = c0050z0.f556o;
                        if (str4 != null) {
                            if (i1Var.a()) {
                                L.w(r14, this, alertDialogCreate, r8, R.string.act_force_stop, true, false, new J0(this, str4, c0050z0, i19), 64);
                            }
                            L.w(r14, this, alertDialogCreate, r8, R.string.act_app_info, false, false, new K0(this, str4), 96);
                        }
                        alertDialogCreate.show();
                        r1.d(alertDialogCreate);
                        String str5 = "/proc/" + i3;
                        W0.b(new i.l() { // from class: b.L0
                            @Override // i.l
                            public final Object b(Object obj3) {
                                String str6 = (String) obj3;
                                if (str6 != null && alertDialogCreate.isShowing()) {
                                    List listL = o.g.L(str6, new String[]{"\n@\n"});
                                    ArrayList arrayList3 = new ArrayList(e.i.r(listL, 10));
                                    Iterator it4 = listL.iterator();
                                    while (it4.hasNext()) {
                                        arrayList3.add(o.g.S((String) it4.next()).toString());
                                    }
                                    StringBuilder sb = new StringBuilder();
                                    String str7 = (String) e.g.u(arrayList3, 0);
                                    MainActivity mainActivity = this;
                                    if (str7 != null) {
                                        if (str7.length() <= 0) {
                                            str7 = null;
                                        }
                                        if (str7 != null) {
                                            sb.append("\n");
                                            sb.append(mainActivity.getString(R.string.d_cmdline, str7));
                                        }
                                    }
                                    String str8 = (String) e.g.u(arrayList3, 1);
                                    if (str8 != null) {
                                        for (String str9 : n.e.o(o.g.D(str8))) {
                                            String strQ = o.g.Q(str9, ':');
                                            String string6 = o.g.S(o.g.N(str9, ':', str9)).toString();
                                            Pattern patternCompile = Pattern.compile("\\s+");
                                            j.d.d(patternCompile, "compile(...)");
                                            j.d.e(string6, "input");
                                            String strReplaceAll = patternCompile.matcher(string6).replaceAll(" ");
                                            j.d.d(strReplaceAll, "replaceAll(...)");
                                            Long lQ = o.n.q(o.g.Q(strReplaceAll, ' '));
                                            String strN = (lQ == null || !strReplaceAll.endsWith("kB")) ? strReplaceAll : L.N(mainActivity, lQ.longValue() * ((long) 1024));
                                            int iHashCode = strQ.hashCode();
                                            if (iHashCode != -1729606390) {
                                                if (iHashCode != 85040) {
                                                    if (iHashCode == 82741991 && strQ.equals("VmHWM")) {
                                                        sb.append("\n");
                                                        sb.append(mainActivity.getString(R.string.d_peak, strN));
                                                    }
                                                } else if (strQ.equals("Uid")) {
                                                    sb.append("\nUID: ");
                                                    sb.append(o.g.Q(strReplaceAll, ' '));
                                                }
                                            } else if (strQ.equals("VmSwap")) {
                                                sb.append("\n");
                                                sb.append(mainActivity.getString(R.string.d_swap, strN));
                                            }
                                        }
                                    }
                                    String str10 = (String) e.g.u(arrayList3, 2);
                                    if (str10 != null) {
                                        String str11 = str10.length() > 0 ? str10 : null;
                                        if (str11 != null) {
                                            sb.append("\noom_score_adj: ");
                                            sb.append(str11);
                                        }
                                    }
                                    lVar3.f678b = sb.toString();
                                    textView5.append(sb);
                                }
                                return d.g.f617c;
                            }
                        }, "tr '\\000' ' ' < " + str5 + "/cmdline; echo; echo @; grep -E '^(Uid|VmHWM|VmSwap):' " + str5 + "/status; echo @; cat " + str5 + "/oom_score_adj");
                    }
                }

                /* JADX WARN: Code duplicated, block: B:103:0x017e  */
                /* JADX WARN: Type inference failed for: r1v17, types: [java.lang.Iterable, java.lang.Object] */
                /* JADX WARN: Type inference failed for: r1v20, types: [java.lang.Iterable, java.lang.Object] */
                /* JADX WARN: Type inference failed for: r3v11, types: [java.lang.Iterable, java.lang.Object] */
                /* JADX WARN: Type inference failed for: r4v10, types: [java.lang.Object, java.util.List] */
                public final void n(boolean z) {
                    i1 i1Var;
                    int i2;
                    Long lValueOf;
                    float fLongValue;
                    boolean z2;
                    float f;
                    ArrayList arrayList;
                    float f2;
                    Long l2;
                    Long l3;
                    int i3;
                    int i4 = 2;
                    int i5 = 0;
                    int i6 = 1;
                    int i7 = r1.f453a;
                    if ((r1.H.size() <= 0 || z) && (i1Var = this.C) != null) {
                        EnumC0000a enumC0000a = this.f643m;
                        EnumC0000a enumC0000a2 = i1Var.f307a;
                        if (enumC0000a != enumC0000a2) {
                            this.f643m = enumC0000a2;
                            TextView textView = this.f;
                            if (textView == null) {
                                j.d.g("modeChip");
                                throw null;
                            }
                            int iOrdinal = enumC0000a2.ordinal();
                            if (iOrdinal == 0) {
                                i3 = R.string.mode_user;
                            } else if (iOrdinal == 1) {
                                i3 = R.string.mode_shizuku;
                            } else {
                                if (iOrdinal != 2) {
                                    throw new d.a();
                                }
                                i3 = R.string.mode_root;
                            }
                            textView.setText(i3);
                            int i8 = i1Var.a() ? r1.t : r1.f468r;
                            TextView textView2 = this.f;
                            if (textView2 == null) {
                                j.d.g("modeChip");
                                throw null;
                            }
                            textView2.setTextColor(i8);
                            TextView textView3 = this.f;
                            if (textView3 == null) {
                                j.d.g("modeChip");
                                throw null;
                            }
                            textView3.setBackground(r1.l(this, r1.q(i8, 0.16f), r1.q(i8, 0.35f), 8));
                            TextView textView4 = this.f647q;
                            if (textView4 == null) {
                                j.d.g("hint");
                                throw null;
                            }
                            textView4.setVisibility(i1Var.a() ? 8 : 0);
                        }
                        C0048y0 c0048y0 = this.f633a;
                        if (c0048y0 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        int iOrdinal2 = c0048y0.a().ordinal();
                        if (iOrdinal2 == 0) {
                            i2 = R.string.hint_no_root;
                        } else if (iOrdinal2 == 1) {
                            i2 = R.string.hint_shizuku_denied;
                        } else {
                            if (iOrdinal2 != 2) {
                                throw new d.a();
                            }
                            i2 = R.string.hint_root_denied;
                        }
                        if (this.f644n != i2) {
                            this.f644n = i2;
                            TextView textView5 = this.f647q;
                            if (textView5 == null) {
                                j.d.g("hint");
                                throw null;
                            }
                            textView5.setText(i2);
                        }
                        C0048y0 c0048y1 = this.f633a;
                        if (c0048y1 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        boolean zE = c0048y1.e();
                        ArrayList arrayList2 = i1Var.k;
                        float f3 = 100.0f;
                        if (zE) {
                            C0033q0 c0033q0 = this.w;
                            if (c0033q0 == null) {
                                j.d.g("meters");
                                throw null;
                            }
                            c0033q0.setSnapshot(i1Var);
                            arrayList2 = arrayList2;
                        } else {
                            C0028o c0028o = this.f648r;
                            if (c0028o == null) {
                                j.d.g("cpuCard");
                                throw null;
                            }
                            c0028o.f405n = i1Var;
                            ArrayList arrayList3 = i1Var.f308b;
                            float[] fArr = new float[arrayList3.size() + 1];
                            float f4 = i1Var.f309c;
                            if (Float.isNaN(f4)) {
                                Iterator it = arrayList3.iterator();
                                if (it.hasNext()) {
                                    lValueOf = Long.valueOf(((C0024m) it.next()).f378b);
                                    while (it.hasNext()) {
                                        Long lValueOf2 = Long.valueOf(((C0024m) it.next()).f378b);
                                        if (lValueOf.compareTo(lValueOf2) < 0) {
                                            lValueOf = lValueOf2;
                                        }
                                    }
                                } else {
                                    lValueOf = null;
                                }
                                fLongValue = lValueOf != null ? lValueOf.longValue() : 0L;
                            } else {
                                arrayList2 = arrayList2;
                                fLongValue = f4;
                            }
                            fArr[0] = fLongValue;
                            int i9 = 0;
                            for (Object obj : arrayList3) {
                                int i10 = i9 + 1;
                                if (i9 < 0) {
                                    h.q();
                                    throw null;
                                }
                                C0024m c0024m = (C0024m) obj;
                                if (Float.isNaN(c0024m.f377a)) {
                                    long j2 = c0024m.f379c;
                                    if (j2 > 0) {
                                        long j3 = c0024m.f378b;
                                        if (j3 > 0) {
                                            f = j3 / j2;
                                        } else {
                                            f = 0.0f;
                                        }
                                    } else {
                                        f = 0.0f;
                                    }
                                } else {
                                    f = c0024m.f377a / f3;
                                }
                                fArr[i10] = f;
                                i9 = i10;
                                f3 = 100.0f;
                            }
                            c0028o.f403l.a(fArr);
                            float[] fArrB = H.f75a.b();
                            C0016i c0016i = c0028o.f406o;
                            c0016i.f291d = fArrB;
                            c0016i.A = true;
                            c0016i.f293g = r1.f453a;
                            c0016i.f294h = Float.isNaN(f4) ? new C0026n(i5, c0028o) : new C0014h(i4);
                            C0031p0 c0031p0 = this.s;
                            if (c0031p0 == null) {
                                j.d.g("memCard");
                                throw null;
                            }
                            c0031p0.d(i1Var);
                            D d2 = this.u;
                            if (d2 == null) {
                                j.d.g("gpuCard");
                                throw null;
                            }
                            C c2 = i1Var.f318n;
                            d2.f43m = c2;
                            d2.setVisibility(c2 == null ? 8 : 0);
                            if (c2 != null) {
                                boolean zIsNaN = Float.isNaN(c2.f25a);
                                boolean z3 = !zIsNaN;
                                if (z3 != d2.f44n) {
                                    d2.f44n = z3;
                                    d2.requestLayout();
                                }
                                d2.f41j.a(new float[]{c2.a()});
                                float[] fArrB2 = H.f78d.b();
                                C0016i c0016i2 = d2.k;
                                c0016i2.f291d = fArrB2;
                                c0016i2.A = true;
                                c0016i2.f294h = !zIsNaN ? new C0014h(7) : new C0026n(i6, d2);
                            }
                            C0012g c0012g = this.t;
                            if (c0012g == null) {
                                j.d.g("batteryCard");
                                throw null;
                            }
                            c0012g.f275l = i1Var.f319o;
                            float[] fArrB3 = H.f77c.b();
                            C0016i c0016i3 = c0012g.f274j;
                            c0016i3.f291d = fArrB3;
                            c0016i3.A = true;
                            C0008e c0008e = c0012g.f275l;
                            c0016i3.f293g = (c0008e == null || !c0008e.f246b) ? r1.f468r : r1.t;
                            c0012g.invalidate();
                            C0020k c0020k = this.v;
                            if (c0020k == null) {
                                j.d.g("chips");
                                throw null;
                            }
                            Context context = c0020k.getContext();
                            ArrayList arrayList4 = new ArrayList();
                            arrayList4.add(new d.e(context.getString(R.string.i_tasks), String.valueOf(arrayList2.size()), Integer.valueOf(r1.f464n)));
                            arrayList4.add(new d.e(context.getString(R.string.i_threads), String.valueOf(i1Var.f321q), Integer.valueOf(r1.f464n)));
                            if (i1Var.a()) {
                                arrayList4.add(new d.e(context.getString(R.string.i_running), String.valueOf(i1Var.f322r), Integer.valueOf(r1.t)));
                            }
                            float[] fArr2 = i1Var.f314i;
                            if (fArr2 != null) {
                                arrayList4.add(new d.e(context.getString(R.string.i_load), e.f.p(fArr2, " · ", new C0014h(i6)), Integer.valueOf(r1.f464n)));
                            }
                            long j4 = (long) i1Var.f315j;
                            long j5 = j4 / ((long) 86400);
                            String string = context.getString(R.string.i_uptime);
                            String str = j5 > 0 ? context.getString(R.string.m_days, Long.valueOf(j5)) + " " : "";
                            long j6 = 60;
                            Object[] objArr = {Long.valueOf((j4 / ((long) 3600)) % ((long) 24)), Long.valueOf((j4 / j6) % j6), Long.valueOf(j4 % j6)};
                            Locale locale = Locale.ROOT;
                            Object[] objArrCopyOf = Arrays.copyOf(objArr, 3);
                            arrayList4.add(new d.e(string, str + String.format(locale, "%02d:%02d:%02d", Arrays.copyOf(objArrCopyOf, objArrCopyOf.length)), Integer.valueOf(r1.f464n)));
                            if (arrayList4.size() == c0020k.f336h.size()) {
                                ?? r3 = c0020k.f336h;
                                j.d.e(r3, "other");
                                Iterator it2 = arrayList4.iterator();
                                Iterator it3 = r3.iterator();
                                ArrayList arrayList5 = new ArrayList(Math.min(e.i.r(arrayList4, 10), e.i.r(r3, 10)));
                                while (it2.hasNext() && it3.hasNext()) {
                                    arrayList5.add(new d.b(it2.next(), it3.next()));
                                }
                                if (!arrayList5.isEmpty()) {
                                    Iterator it4 = arrayList5.iterator();
                                    while (true) {
                                        if (it4.hasNext()) {
                                            d.b bVar = (d.b) it4.next();
                                            if (((String) ((d.e) bVar.f606a).f613b).length() != ((String) ((d.e) bVar.f607b).f613b).length()) {
                                                z2 = true;
                                            }
                                        }
                                    }
                                }
                                z2 = false;
                            } else {
                                z2 = true;
                            }
                            c0020k.f336h = arrayList4;
                            if (z2) {
                                c0020k.requestLayout();
                            }
                            c0020k.invalidate();
                        }
                        String lowerCase = o.g.S(this.E).toString().toLowerCase(Locale.ROOT);
                        j.d.d(lowerCase, "toLowerCase(...)");
                        C0048y0 c0048y2 = this.f633a;
                        if (c0048y2 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        boolean zC = c0048y2.c();
                        ArrayList<C0050z0> arrayList6 = new ArrayList();
                        for (Object obj2 : arrayList2) {
                            C0050z0 c0050z0 = (C0050z0) obj2;
                            if (zC || !c0050z0.a()) {
                                if (lowerCase.length() != 0) {
                                    String str2 = c0050z0.f555n;
                                    Locale locale2 = Locale.ROOT;
                                    String lowerCase2 = str2.toLowerCase(locale2);
                                    j.d.d(lowerCase2, "toLowerCase(...)");
                                    if (!o.g.v(lowerCase2, lowerCase)) {
                                        String lowerCase3 = c0050z0.f554m.toLowerCase(locale2);
                                        j.d.d(lowerCase3, "toLowerCase(...)");
                                        if (!o.g.v(lowerCase3, lowerCase)) {
                                            String lowerCase4 = c0050z0.f553l.toLowerCase(locale2);
                                            j.d.d(lowerCase4, "toLowerCase(...)");
                                            if (o.g.v(lowerCase4, lowerCase) || j.d.a(String.valueOf(c0050z0.f544a), lowerCase)) {
                                            }
                                        }
                                    }
                                }
                                arrayList6.add(obj2);
                            }
                        }
                        C0048y0 c0048y3 = this.f633a;
                        if (c0048y3 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        k1 k1VarF = c0048y3.f();
                        C0048y0 c0048y4 = this.f633a;
                        if (c0048y4 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        boolean zD = c0048y4.d();
                        Comparator comparatorReversed = k1VarF.f350a;
                        if (!zD) {
                            comparatorReversed = comparatorReversed.reversed();
                        }
                        j.d.b(comparatorReversed);
                        j1 j1Var = new j1(comparatorReversed, i5);
                        C0048y0 c0048y5 = this.f633a;
                        if (c0048y5 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        if (c0048y5.f537m.b(C0048y0.x[11]).booleanValue() && lowerCase.length() == 0) {
                            HashSet hashSet = this.f645o;
                            j.d.e(hashSet, "collapsed");
                            HashMap map = new HashMap(arrayList6.size() * 2);
                            for (C0050z0 c0050z1 : arrayList6) {
                                map.put(Integer.valueOf(c0050z1.f544a), c0050z1);
                            }
                            HashMap map2 = new HashMap();
                            ArrayList arrayList7 = new ArrayList();
                            for (C0050z0 c0050z2 : arrayList6) {
                                int i11 = c0050z2.f545b;
                                if (i11 == c0050z2.f544a || !map.containsKey(Integer.valueOf(i11))) {
                                    arrayList7.add(c0050z2);
                                } else {
                                    Integer numValueOf = Integer.valueOf(c0050z2.f545b);
                                    Object arrayList8 = map2.get(numValueOf);
                                    if (arrayList8 == null) {
                                        arrayList8 = new ArrayList();
                                        map2.put(numValueOf, arrayList8);
                                    }
                                    ((List) arrayList8).add(c0050z2);
                                }
                            }
                            Collection<List> collectionValues = map2.values();
                            j.d.d(collectionValues, "<get-values>(...)");
                            for (List list : collectionValues) {
                                j.d.b(list);
                                e.l.s(list, j1Var);
                            }
                            e.l.s(arrayList7, j1Var);
                            HashMap map3 = new HashMap();
                            arrayList = new ArrayList(arrayList6.size());
                            boolean[] zArr = new boolean[62];
                            Iterator it5 = arrayList7.iterator();
                            while (it5.hasNext()) {
                                L.d(map2, hashSet, arrayList, zArr, map3, (C0050z0) it5.next(), 0);
                            }
                        } else {
                            List listY = e.g.y(arrayList6, j1Var);
                            arrayList = new ArrayList(e.i.r(listY, 10));
                            Iterator it6 = listY.iterator();
                            while (it6.hasNext()) {
                                arrayList.add(new P0((C0050z0) it6.next(), 0, null, 0, 0, false));
                            }
                        }
                        int iO = r.o(e.i.r(arrayList, 10));
                        if (iO < 16) {
                            iO = 16;
                        }
                        LinkedHashMap linkedHashMap = new LinkedHashMap(iO);
                        for (Object obj3 : arrayList) {
                            linkedHashMap.put(Integer.valueOf(((P0) obj3).f152a.f544a), obj3);
                        }
                        this.f646p = linkedHashMap;
                        String str3 = getString(R.string.procs_title) + "  ·  " + arrayList6.size();
                        TextView textView6 = this.x;
                        if (textView6 == null) {
                            j.d.g("procsTitle");
                            throw null;
                        }
                        if (!j.d.a(textView6.getText().toString(), str3)) {
                            TextView textView7 = this.x;
                            if (textView7 == null) {
                                j.d.g("procsTitle");
                                throw null;
                            }
                            textView7.setText(str3);
                        }
                        C0023l0 c0023l0 = this.B;
                        c0023l0.getClass();
                        c0023l0.f362a = arrayList;
                        c0023l0.f363b = i1Var.f317m;
                        C0048y0 c0048y6 = c0023l0.f366e.f633a;
                        if (c0048y6 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        int iOrdinal3 = c0048y6.f().ordinal();
                        EnumC0034r0 enumC0034r0 = iOrdinal3 != 5 ? iOrdinal3 != 6 ? EnumC0034r0.f449a : EnumC0034r0.f451c : EnumC0034r0.f450b;
                        c0023l0.f364c = enumC0034r0;
                        int iOrdinal4 = enumC0034r0.ordinal();
                        if (iOrdinal4 != 0) {
                            long jLongValue = 1;
                            if (iOrdinal4 == 1) {
                                Iterator it7 = c0023l0.f362a.iterator();
                                if (it7.hasNext()) {
                                    Long lValueOf3 = Long.valueOf(((P0) it7.next()).f152a.k);
                                    loop8: while (true) {
                                        l2 = lValueOf3;
                                        do {
                                            if (!it7.hasNext()) {
                                                break loop8;
                                            } else {
                                                lValueOf3 = Long.valueOf(((P0) it7.next()).f152a.k);
                                            }
                                        } while (l2.compareTo(lValueOf3) >= 0);
                                    }
                                } else {
                                    l2 = null;
                                }
                                if (l2 != null) {
                                    jLongValue = l2.longValue();
                                }
                            } else {
                                if (iOrdinal4 != 2) {
                                    throw new d.a();
                                }
                                Iterator it8 = c0023l0.f362a.iterator();
                                if (it8.hasNext()) {
                                    Long lValueOf4 = Long.valueOf(((P0) it8.next()).f152a.f548e);
                                    loop6: while (true) {
                                        l3 = lValueOf4;
                                        do {
                                            if (!it8.hasNext()) {
                                                break loop6;
                                            } else {
                                                lValueOf4 = Long.valueOf(((P0) it8.next()).f152a.f548e);
                                            }
                                        } while (l3.compareTo(lValueOf4) >= 0);
                                    }
                                } else {
                                    l3 = null;
                                }
                                if (l3 != null) {
                                    jLongValue = l3.longValue();
                                }
                            }
                            f2 = jLongValue;
                        } else {
                            f2 = 100.0f;
                        }
                        c0023l0.f365d = d.f.c(f2, 1.0f);
                        c0023l0.notifyDataSetChanged();
                    }
                }

                public final void o() {
                    Drawable b2;
                    LinearLayout linearLayout = new LinearLayout(this);
                    int i2 = 1;
                    linearLayout.setOrientation(1);
                    linearLayout.setPadding(j(20.0f), j(8.0f), j(20.0f), 0);
                    AlertDialog.Builder title = new AlertDialog.Builder(this).setTitle(R.string.access_title);
                    ScrollView scrollView = new ScrollView(this);
                    scrollView.addView(linearLayout);
                    AlertDialog alertDialogCreate = title.setView(scrollView).setNegativeButton(android.R.string.cancel, (DialogInterface.OnClickListener) null).create();
                    C0048y0 c0048y0 = this.f633a;
                    if (c0048y0 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    EnumC0000a enumC0000aA = c0048y0.a();
                    for (d.e eVar : h.o(new d.e(EnumC0000a.f205a, Integer.valueOf(R.string.access_user), Integer.valueOf(R.string.access_user_desc)), new d.e(EnumC0000a.f206b, Integer.valueOf(R.string.access_shizuku), Integer.valueOf(R.string.access_shizuku_desc)), new d.e(EnumC0000a.f207c, Integer.valueOf(R.string.access_root), Integer.valueOf(R.string.access_root_desc)))) {
                        EnumC0000a enumC0000a = (EnumC0000a) eVar.f612a;
                        int iIntValue = ((Number) eVar.f613b).intValue();
                        int iIntValue2 = eVar.f614c.intValue();
                        int i3 = enumC0000a == enumC0000aA ? i2 : 0;
                        LinearLayout linearLayout2 = new LinearLayout(this);
                        linearLayout2.setOrientation(i2);
                        linearLayout2.setPadding(j(18.0f), j(12.0f), j(18.0f), j(14.0f));
                        if (i3 != 0) {
                            int i4 = r1.f453a;
                            b2 = r1.k(this, r1.q(r1.f453a, 0.16f), r1.f453a, 20.0f);
                        } else {
                            b2 = new B(this, 20.0f, 0, 12);
                        }
                        linearLayout2.setBackground(b2);
                        linearLayout2.setForeground(r1.n(this, 20.0f, 0.0f, 0.0f));
                        TextView textView = new TextView(this);
                        textView.setText(iIntValue);
                        textView.setTextSize(16.0f);
                        textView.setTypeface(r1.C);
                        textView.setTextColor(i3 != 0 ? r1.f453a : r1.f464n);
                        linearLayout2.addView(textView);
                        TextView textView2 = new TextView(this);
                        textView2.setText(iIntValue2);
                        textView2.setTextSize(13.0f);
                        textView2.setTextColor(r1.f465o);
                        textView2.setLineSpacing(0.0f, 1.1f);
                        linearLayout2.addView(textView2);
                        linearLayout2.setOnClickListener(new ViewOnClickListenerC0039u(alertDialogCreate, this, enumC0000a, 2));
                        LinearLayout.LayoutParams layoutParams = new LinearLayout.LayoutParams(-1, -2);
                        layoutParams.bottomMargin = j(8.0f);
                        linearLayout.addView(linearLayout2, layoutParams);
                        i2 = 1;
                    }
                    alertDialogCreate.show();
                    int i5 = r1.f453a;
                    r1.d(alertDialogCreate);
                }

                @Override // android.app.Activity
                public final void onCreate(Bundle bundle) {
                    Vibrator defaultVibrator;
                    Object cVar;
                    Object cVar2;
                    C0048y0 c0048y0 = new C0048y0(this);
                    this.f633a = c0048y0;
                    int i2 = r1.f453a;
                    if (!r1.f(this, c0048y0.g())) {
                        C0048y0 c0048y1 = this.f633a;
                        if (c0048y1 == null) {
                            j.d.g("prefs");
                            throw null;
                        }
                        r1.a(this, c0048y1.g());
                    }
                    setTheme(r1.f457e ? R.style.AppTheme_Light : R.style.AppTheme);
                    super.onCreate(bundle);
                    r1.H.clear();
                    Context context = W0.f183a;
                    W0.c(this);
                    f fVar = g.f594a;
                    SharedPreferences sharedPreferences = getSharedPreferences("prefs", 0);
                    j.d.d(sharedPreferences, "getSharedPreferences(...)");
                    Context applicationContext = getApplicationContext();
                    g.f595b = sharedPreferences;
                    if (Build.VERSION.SDK_INT >= 31) {
                        VibratorManager vibratorManagerC = AbstractC0041v.c(applicationContext.getSystemService(AbstractC0041v.d()));
                        defaultVibrator = vibratorManagerC != null ? vibratorManagerC.getDefaultVibrator() : null;
                    } else {
                        defaultVibrator = (Vibrator) applicationContext.getSystemService(Vibrator.class);
                    }
                    g.f596c = defaultVibrator;
                    try {
                        String string = sharedPreferences.getString("haptics", null);
                        j.d.b(string);
                        cVar = f.valueOf(string);
                    } catch (Throwable th) {
                        cVar = new c(th);
                    }
                    if (cVar instanceof c) {
                        cVar = g.f594a;
                    }
                    g.f597d = (f) cVar;
                    try {
                        String string2 = sharedPreferences.getString("haptics_engine", null);
                        j.d.b(string2);
                        cVar2 = c.d.valueOf(string2);
                    } catch (Throwable th2) {
                        cVar2 = new c(th2);
                    }
                    Object obj = c.d.f578a;
                    if (cVar2 instanceof c) {
                        cVar2 = obj;
                    }
                    g.f598e = (c.d) cVar2;
                    i.f604a = new C0014h(12);
                    h();
                }

                @Override // android.app.Activity
                public final void onResume() {
                    super.onResume();
                    if (this.F) {
                        this.F = false;
                        if (Settings.canDrawOverlays(this)) {
                            q();
                        }
                    }
                    t();
                }

                @Override // android.app.Activity
                public final void onStart() {
                    super.onStart();
                    r1.I = new C0010f(this, 1);
                    Context context = W0.f183a;
                    W0.a(this);
                }

                @Override // android.app.Activity
                public final void onStop() {
                    Context context = W0.f183a;
                    W0.f(this);
                    r1.I = null;
                    super.onStop();
                }

                public final void p(boolean z) {
                    InputMethodManager inputMethodManager = (InputMethodManager) getSystemService(InputMethodManager.class);
                    View view = this.f640i;
                    if (view == null) {
                        j.d.g("searchBox");
                        throw null;
                    }
                    view.setVisibility(z ? 0 : 8);
                    if (z) {
                        EditText editText = this.f641j;
                        if (editText == null) {
                            j.d.g("searchField");
                            throw null;
                        }
                        editText.requestFocus();
                        EditText editText2 = this.f641j;
                        if (editText2 != null) {
                            inputMethodManager.showSoftInput(editText2, 0);
                            return;
                        } else {
                            j.d.g("searchField");
                            throw null;
                        }
                    }
                    EditText editText3 = this.f641j;
                    if (editText3 == null) {
                        j.d.g("searchField");
                        throw null;
                    }
                    editText3.setText("");
                    EditText editText4 = this.f641j;
                    if (editText4 != null) {
                        inputMethodManager.hideSoftInputFromWindow(editText4.getWindowToken(), 0);
                    } else {
                        j.d.g("searchField");
                        throw null;
                    }
                }

                public final void q() {
                    int i2 = 0;
                    if (!Settings.canDrawOverlays(this)) {
                        AlertDialog alertDialogShow = new AlertDialog.Builder(this).setTitle(R.string.overlay).setMessage(R.string.overlay_permission).setPositiveButton(R.string.grant, new X(i2, this)).setNegativeButton(android.R.string.cancel, (DialogInterface.OnClickListener) null).show();
                        int i3 = r1.f453a;
                        j.d.b(alertDialogShow);
                        r1.d(alertDialogShow);
                        return;
                    }
                    if (Build.VERSION.SDK_INT >= 33 && checkSelfPermission("android.permission.POST_NOTIFICATIONS") != 0) {
                        requestPermissions(new String[]{"android.permission.POST_NOTIFICATIONS"}, 1);
                    }
                    OverlayService overlayService = OverlayService.f649h;
                    startForegroundService(new Intent(this, (Class<?>) OverlayService.class));
                    Toast.makeText(this, R.string.overlay_started, 0).show();
                }

                public final void r(p1 p1Var) {
                    Toast.makeText(getApplicationContext(), getString(R.string.th_toast, getString(p1Var.f431a)), 0).show();
                    C0048y0 c0048y0 = this.f633a;
                    if (c0048y0 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    if (p1Var != c0048y0.g()) {
                        e(new C0007d0(this, p1Var, 0));
                    }
                }

                public final void s() {
                    F f = this.A;
                    if (f == null) {
                        j.d.g("header");
                        throw null;
                    }
                    C0048y0 c0048y0 = this.f633a;
                    if (c0048y0 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    f.setSort(c0048y0.f());
                    F f2 = this.A;
                    if (f2 == null) {
                        j.d.g("header");
                        throw null;
                    }
                    C0048y0 c0048y1 = this.f633a;
                    if (c0048y1 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    f2.setAsc(c0048y1.d());
                    F f3 = this.A;
                    if (f3 == null) {
                        j.d.g("header");
                        throw null;
                    }
                    f3.invalidate();
                    l1 l1Var = this.z;
                    if (l1Var == null) {
                        j.d.g("sortBar");
                        throw null;
                    }
                    C0048y0 c0048y2 = this.f633a;
                    if (c0048y2 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    l1Var.setSort(c0048y2.f());
                    l1 l1Var2 = this.z;
                    if (l1Var2 == null) {
                        j.d.g("sortBar");
                        throw null;
                    }
                    C0048y0 c0048y3 = this.f633a;
                    if (c0048y3 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    l1Var2.setAsc(c0048y3.d());
                    l1 l1Var3 = this.z;
                    if (l1Var3 == null) {
                        j.d.g("sortBar");
                        throw null;
                    }
                    C0048y0 c0048y4 = this.f633a;
                    if (c0048y4 == null) {
                        j.d.g("prefs");
                        throw null;
                    }
                    l1Var3.setTree(c0048y4.f537m.b(C0048y0.x[11]).booleanValue());
                    l1 l1Var4 = this.z;
                    if (l1Var4 == null) {
                        j.d.g("sortBar");
                        throw null;
                    }
                    l1Var4.requestLayout();
                    l1Var4.invalidate();
                }

                public final void t() {
                    Drawable drawableL;
                    ImageButton imageButton = this.f638g;
                    if (imageButton == null) {
                        j.d.g("btnPause");
                        throw null;
                    }
                    imageButton.setImageResource(this.D ? R.drawable.ic_play : R.drawable.ic_pause);
                    ImageButton imageButton2 = this.f638g;
                    if (imageButton2 == null) {
                        j.d.g("btnPause");
                        throw null;
                    }
                    imageButton2.setContentDescription(getString(this.D ? R.string.resume : R.string.pause));
                    boolean z = OverlayService.f649h != null;
                    ImageButton imageButton3 = this.f639h;
                    if (imageButton3 == null) {
                        j.d.g("btnOverlay");
                        throw null;
                    }
                    imageButton3.setImageTintList(ColorStateList.valueOf(z ? r1.f467q : r1.f464n));
                    ImageButton imageButton4 = this.f639h;
                    if (imageButton4 == null) {
                        j.d.g("btnOverlay");
                        throw null;
                    }
                    if (z) {
                        drawableL = r1.l(this, r1.f453a, 0, 12);
                    } else {
                        TypedArray typedArrayObtainStyledAttributes = obtainStyledAttributes(new int[]{android.R.attr.selectableItemBackgroundBorderless});
                        j.d.d(typedArrayObtainStyledAttributes, "obtainStyledAttributes(...)");
                        Drawable drawable = typedArrayObtainStyledAttributes.getDrawable(0);
                        typedArrayObtainStyledAttributes.recycle();
                        drawableL = drawable;
                    }
                    imageButton4.setBackground(drawableL);
                }

                public final void u() {
                    b bVar = this.f642l;
                    if (bVar == null) {
                        j.d.g("edges");
                        throw null;
                    }
                    View view = this.f636d;
                    if (view == null) {
                        j.d.g("topBar");
                        throw null;
                    }
                    bVar.setTopBand(j(40.0f) + view.getHeight());
                    b bVar2 = this.f642l;
                    if (bVar2 == null) {
                        j.d.g("edges");
                        throw null;
                    }
                    bVar2.setTopRamp(j(56.0f));
                    b bVar3 = this.f642l;
                    if (bVar3 == null) {
                        j.d.g("edges");
                        throw null;
                    }
                    bVar3.setBottomBand(j(48.0f) + this.H);
                    b bVar4 = this.f642l;
                    if (bVar4 == null) {
                        j.d.g("edges");
                        throw null;
                    }
                    bVar4.invalidate();
                    View view2 = this.f636d;
                    if (view2 == null) {
                        j.d.g("topBar");
                        throw null;
                    }
                    final int iJ = j(28.0f) + view2.getHeight();
                    View view3 = this.k;
                    if (view3 == null) {
                        j.d.g("topScrim");
                        throw null;
                    }
                    if (view3.getLayoutParams().height != iJ) {
                        View view4 = this.k;
                        if (view4 == null) {
                            j.d.g("topScrim");
                            throw null;
                        }
                        view4.post(new Runnable() { // from class: b.f0
                            @Override // java.lang.Runnable
                            public final void run() {
                                View view5 = this.f259a.k;
                                if (view5 == null) {
                                    j.d.g("topScrim");
                                    throw null;
                                }
                                ViewGroup.LayoutParams layoutParams = view5.getLayoutParams();
                                layoutParams.height = iJ;
                                view5.setLayoutParams(layoutParams);
                            }
                        });
                    }
                    View view5 = this.f636d;
                    if (view5 == null) {
                        j.d.g("topBar");
                        throw null;
                    }
                    int iJ2 = j(10.0f) + view5.getHeight();
                    int iJ3 = j(16.0f) + this.H;
                    LinearLayout linearLayout = this.f637e;
                    if (linearLayout == null) {
                        j.d.g("headerBox");
                        throw null;
                    }
                    if (linearLayout.getPaddingTop() == iJ2) {
                        ListView listView = this.f635c;
                        if (listView == null) {
                            j.d.g("list");
                            throw null;
                        }
                        if (listView.getPaddingBottom() == iJ3) {
                            return;
                        }
                    }
                    ListView listView2 = this.f635c;
                    if (listView2 != null) {
                        listView2.post(new RunnableC0013g0(this, iJ2, iJ3, 0));
                    } else {
                        j.d.g("list");
                        throw null;
                    }
                }
            }
