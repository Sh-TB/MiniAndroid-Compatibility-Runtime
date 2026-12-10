.class public final Lio/github/xtratter/droidtop/MainActivity;
.super Landroid/app/Activity;
.source "SourceFile"

# interfaces
.implements Lb/T0;


# static fields
.field public static final synthetic K:I


# instance fields
.field public A:Lb/F;

.field public final B:Lb/l0;

.field public C:Lb/i1;

.field public D:Z

.field public E:Ljava/lang/String;

.field public F:Z

.field public G:I

.field public H:I

.field public I:Z

.field public final J:Ld/d;

.field public a:Lb/y0;

.field public b:Lb/n1;

.field public c:Landroid/widget/ListView;

.field public d:Landroid/view/View;

.field public e:Landroid/widget/LinearLayout;

.field public f:Landroid/widget/TextView;

.field public g:Landroid/widget/ImageButton;

.field public h:Landroid/widget/ImageButton;

.field public i:Landroid/view/View;

.field public j:Landroid/widget/EditText;

.field public k:Landroid/view/View;

.field public l:Lc/b;

.field public m:Lb/a;

.field public n:I

.field public final o:Ljava/util/HashSet;

.field public p:Ljava/lang/Object;

.field public q:Landroid/widget/TextView;

.field public r:Lb/o;

.field public s:Lb/p0;

.field public t:Lb/g;

.field public u:Lb/D;

.field public v:Lb/k;

.field public w:Lb/q0;

.field public x:Landroid/widget/TextView;

.field public y:Landroid/widget/HorizontalScrollView;

.field public z:Lb/l1;


# direct methods
.method public constructor <init>()V
    .registers 3

    #@0
    invoke-direct {p0}, Landroid/app/Activity;-><init>()V

    #@3
    const/4 v0, -0x1

    #@4
    iput v0, p0, Lio/github/xtratter/droidtop/MainActivity;->n:I

    #@6
    new-instance v0, Ljava/util/HashSet;

    #@8
    invoke-direct {v0}, Ljava/util/HashSet;-><init>()V

    #@b
    iput-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->o:Ljava/util/HashSet;

    #@d
    sget-object v0, Le/p;->a:Le/p;

    #@f
    iput-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->p:Ljava/lang/Object;

    #@11
    new-instance v0, Lb/l0;

    #@13
    invoke-direct {v0, p0}, Lb/l0;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@16
    iput-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->B:Lb/l0;

    #@18
    const-string v0, ""

    #@1a
    iput-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->E:Ljava/lang/String;

    #@1c
    new-instance v0, Lb/f;

    #@1e
    const/4 v1, 0x2

    #@1f
    invoke-direct {v0, p0, v1}, Lb/f;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@22
    new-instance v1, Ld/d;

    #@24
    invoke-direct {v1, v0}, Ld/d;-><init>(Lb/f;)V

    #@27
    iput-object v1, p0, Lio/github/xtratter/droidtop/MainActivity;->J:Ld/d;

    #@29
    return-void
.end method

.method public static final f(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;F)V
    .registers 7

    #@0
    new-instance v0, Landroid/widget/LinearLayout$LayoutParams;

    #@2
    const/4 v1, -0x1

    #@3
    const/4 v2, -0x2

    #@4
    invoke-direct {v0, v1, v2}, Landroid/widget/LinearLayout$LayoutParams;-><init>(II)V

    #@7
    invoke-virtual {p1, p3}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@a
    move-result p1

    #@b
    iput p1, v0, Landroid/widget/LinearLayout$LayoutParams;->bottomMargin:I

    #@d
    invoke-virtual {p0, p2, v0}, Landroid/view/ViewGroup;->addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V

    #@10
    return-void
.end method

.method public static synthetic g(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;)V
    .registers 4

    #@0
    const/high16 v0, 0x41200000    # 10.0f

    #@2
    invoke-static {p0, p1, p2, v0}, Lio/github/xtratter/droidtop/MainActivity;->f(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;F)V

    #@5
    return-void
.end method

.method public static final l(Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;Landroid/widget/LinearLayout;)V
    .registers 8

    #@0
    sget v0, Landroid/os/Build$VERSION;->SDK_INT:I

    #@2
    const/16 v1, 0x1f

    #@4
    if-lt v0, v1, :cond_16

    #@6
    const-class v0, Landroid/view/WindowManager;

    #@8
    invoke-virtual {p0, v0}, Landroid/content/Context;->getSystemService(Ljava/lang/Class;)Ljava/lang/Object;

    #@b
    move-result-object v0

    #@c
    check-cast v0, Landroid/view/WindowManager;

    #@e
    invoke-static {v0}, Lb/v;->i(Landroid/view/WindowManager;)Z

    #@11
    move-result v0

    #@12
    if-eqz v0, :cond_16

    #@14
    const/4 v0, 0x1

    #@15
    goto :goto_17

    #@16
    :cond_16
    const/4 v0, 0x0

    #@17
    :goto_17
    invoke-virtual {p1}, Landroid/app/Dialog;->getWindow()Landroid/view/Window;

    #@1a
    move-result-object v1

    #@1b
    if-eqz v1, :cond_30

    #@1d
    new-instance v2, Lb/B;

    #@1f
    if-eqz v0, :cond_24

    #@21
    sget v0, Lb/r1;->w:I

    #@23
    goto :goto_26

    #@24
    :cond_24
    sget v0, Lb/r1;->x:I

    #@26
    :goto_26
    const/16 v3, 0x8

    #@28
    const/high16 v4, 0x41e00000    # 28.0f

    #@2a
    invoke-direct {v2, p0, v4, v0, v3}, Lb/B;-><init>(Landroid/content/Context;FII)V

    #@2d
    invoke-virtual {v1, v2}, Landroid/view/Window;->setBackgroundDrawable(Landroid/graphics/drawable/Drawable;)V

    #@30
    :cond_30
    const/4 v0, -0x1

    #@31
    invoke-static {v0}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@34
    move-result-object v0

    #@35
    const/4 v1, -0x2

    #@36
    invoke-static {v1}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@39
    move-result-object v1

    #@3a
    const/4 v2, -0x3

    #@3b
    invoke-static {v2}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@3e
    move-result-object v2

    #@3f
    filled-new-array {v0, v1, v2}, [Ljava/lang/Integer;

    #@42
    move-result-object v0

    #@43
    invoke-static {v0}, Le/h;->o([Ljava/lang/Object;)Ljava/util/List;

    #@46
    move-result-object v0

    #@47
    invoke-interface {v0}, Ljava/lang/Iterable;->iterator()Ljava/util/Iterator;

    #@4a
    move-result-object v0

    #@4b
    :cond_4b
    :goto_4b
    invoke-interface {v0}, Ljava/util/Iterator;->hasNext()Z

    #@4e
    move-result v1

    #@4f
    if-eqz v1, :cond_67

    #@51
    invoke-interface {v0}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@54
    move-result-object v1

    #@55
    check-cast v1, Ljava/lang/Number;

    #@57
    invoke-virtual {v1}, Ljava/lang/Number;->intValue()I

    #@5a
    move-result v1

    #@5b
    invoke-virtual {p1, v1}, Landroid/app/AlertDialog;->getButton(I)Landroid/widget/Button;

    #@5e
    move-result-object v1

    #@5f
    if-eqz v1, :cond_4b

    #@61
    sget v2, Lb/r1;->a:I

    #@63
    invoke-virtual {v1, v2}, Landroid/widget/TextView;->setTextColor(I)V

    #@66
    goto :goto_4b

    #@67
    :cond_67
    invoke-virtual {p0, p1, p2}, Lio/github/xtratter/droidtop/MainActivity;->k(Landroid/app/AlertDialog;Landroid/widget/LinearLayout;)V

    #@6a
    return-void
.end method


# virtual methods
.method public final a()Z
    .registers 2

    #@0
    const/4 v0, 0x1

    #@1
    return v0
.end method

.method public final b(Lb/i1;)V
    .registers 3

    #@0
    const-string v0, "s"

    #@2
    invoke-static {p1, v0}, Lj/d;->e(Ljava/lang/Object;Ljava/lang/String;)V

    #@5
    iput-object p1, p0, Lio/github/xtratter/droidtop/MainActivity;->C:Lb/i1;

    #@7
    iget-boolean p1, p0, Lio/github/xtratter/droidtop/MainActivity;->D:Z

    #@9
    if-nez p1, :cond_f

    #@b
    const/4 p1, 0x0

    #@c
    invoke-virtual {p0, p1}, Lio/github/xtratter/droidtop/MainActivity;->n(Z)V

    #@f
    :cond_f
    return-void
.end method

.method public final c(Lb/a;)V
    .registers 7

    #@0
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@2
    const/4 v1, 0x0

    #@3
    if-eqz v0, :cond_41

    #@5
    const-string v2, "a"

    #@7
    invoke-static {p1, v2}, Lj/d;->e(Ljava/lang/Object;Ljava/lang/String;)V

    #@a
    invoke-virtual {p1}, Ljava/lang/Enum;->name()Ljava/lang/String;

    #@d
    move-result-object v2

    #@e
    sget-object v3, Lb/y0;->x:[Lj/f;

    #@10
    const/4 v4, 0x1

    #@11
    aget-object v3, v3, v4

    #@13
    iget-object v0, v0, Lb/y0;->c:Lb/Q;

    #@15
    invoke-virtual {v0, v3, v2}, Lb/Q;->b(Lj/f;Ljava/lang/String;)V

    #@18
    sget-object v0, Lb/a;->a:Lb/a;

    #@1a
    if-eq p1, v0, :cond_27

    #@1c
    const v0, 0x7f080002

    #@1f
    const/4 v2, 0x0

    #@20
    invoke-static {p0, v0, v2}, Landroid/widget/Toast;->makeText(Landroid/content/Context;II)Landroid/widget/Toast;

    #@23
    move-result-object v0

    #@24
    invoke-virtual {v0}, Landroid/widget/Toast;->show()V

    #@27
    :cond_27
    new-instance v0, Lb/i0;

    #@29
    const/4 v2, 0x0

    #@2a
    invoke-direct {v0, p0, p1, v2}, Lb/i0;-><init>(Ljava/lang/Object;Ljava/lang/Object;I)V

    #@2d
    sget-object v2, Lb/W0;->c:Landroid/os/Handler;

    #@2f
    if-eqz v2, :cond_3b

    #@31
    new-instance v1, Lb/O0;

    #@33
    const/4 v3, 0x1

    #@34
    invoke-direct {v1, p1, v0, v3}, Lb/O0;-><init>(Ljava/lang/Object;Ljava/lang/Object;I)V

    #@37
    invoke-virtual {v2, v1}, Landroid/os/Handler;->post(Ljava/lang/Runnable;)Z

    #@3a
    return-void

    #@3b
    :cond_3b
    const-string p1, "handler"

    #@3d
    invoke-static {p1}, Lj/d;->g(Ljava/lang/String;)V

    #@40
    throw v1

    #@41
    :cond_41
    const-string p1, "prefs"

    #@43
    invoke-static {p1}, Lj/d;->g(Ljava/lang/String;)V

    #@46
    throw v1
.end method

.method public final d()V
    .registers 9

    #@0
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->b:Lb/n1;

    #@2
    const/4 v1, 0x0

    #@3
    if-eqz v0, :cond_11e

    #@5
    iget-object v2, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@7
    const-string v3, "prefs"

    #@9
    if-eqz v2, :cond_11a

    #@b
    invoke-virtual {v2}, Lb/y0;->b()I

    #@e
    move-result v2

    #@f
    invoke-virtual {v0, v2}, Lb/n1;->d(I)V

    #@12
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->w:Lb/q0;

    #@14
    const-string v2, "meters"

    #@16
    if-eqz v0, :cond_116

    #@18
    iget-object v4, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@1a
    if-eqz v4, :cond_112

    #@1c
    invoke-virtual {v4}, Lb/y0;->b()I

    #@1f
    move-result v4

    #@20
    invoke-virtual {v0, v4}, Lb/q0;->setFont(I)V

    #@23
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@25
    if-eqz v0, :cond_10e

    #@27
    invoke-virtual {v0}, Lb/y0;->e()Z

    #@2a
    move-result v0

    #@2b
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->r:Lb/o;

    #@2d
    const-string v4, "cpuCard"

    #@2f
    if-eqz v3, :cond_10a

    #@31
    const/4 v5, 0x0

    #@32
    const/16 v6, 0x8

    #@34
    if-eqz v0, :cond_38

    #@36
    move v7, v6

    #@37
    goto :goto_39

    #@38
    :cond_38
    move v7, v5

    #@39
    :goto_39
    invoke-virtual {v3, v7}, Landroid/view/View;->setVisibility(I)V

    #@3c
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->s:Lb/p0;

    #@3e
    if-eqz v3, :cond_104

    #@40
    iget-object v7, p0, Lio/github/xtratter/droidtop/MainActivity;->r:Lb/o;

    #@42
    if-eqz v7, :cond_100

    #@44
    invoke-virtual {v7}, Landroid/view/View;->getVisibility()I

    #@47
    move-result v7

    #@48
    invoke-virtual {v3, v7}, Landroid/view/View;->setVisibility(I)V

    #@4b
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->t:Lb/g;

    #@4d
    if-eqz v3, :cond_fa

    #@4f
    iget-object v7, p0, Lio/github/xtratter/droidtop/MainActivity;->r:Lb/o;

    #@51
    if-eqz v7, :cond_f6

    #@53
    invoke-virtual {v7}, Landroid/view/View;->getVisibility()I

    #@56
    move-result v7

    #@57
    invoke-virtual {v3, v7}, Landroid/view/View;->setVisibility(I)V

    #@5a
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->u:Lb/D;

    #@5c
    if-eqz v3, :cond_f0

    #@5e
    if-nez v0, :cond_6d

    #@60
    iget-object v7, p0, Lio/github/xtratter/droidtop/MainActivity;->C:Lb/i1;

    #@62
    if-eqz v7, :cond_67

    #@64
    iget-object v7, v7, Lb/i1;->n:Lb/C;

    #@66
    goto :goto_68

    #@67
    :cond_67
    move-object v7, v1

    #@68
    :goto_68
    if-nez v7, :cond_6b

    #@6a
    goto :goto_6d

    #@6b
    :cond_6b
    move v7, v5

    #@6c
    goto :goto_6e

    #@6d
    :cond_6d
    :goto_6d
    move v7, v6

    #@6e
    :goto_6e
    invoke-virtual {v3, v7}, Landroid/view/View;->setVisibility(I)V

    #@71
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->v:Lb/k;

    #@73
    if-eqz v3, :cond_ea

    #@75
    iget-object v7, p0, Lio/github/xtratter/droidtop/MainActivity;->r:Lb/o;

    #@77
    if-eqz v7, :cond_e6

    #@79
    invoke-virtual {v7}, Landroid/view/View;->getVisibility()I

    #@7c
    move-result v7

    #@7d
    invoke-virtual {v3, v7}, Landroid/view/View;->setVisibility(I)V

    #@80
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->y:Landroid/widget/HorizontalScrollView;

    #@82
    if-eqz v3, :cond_e0

    #@84
    iget-object v7, p0, Lio/github/xtratter/droidtop/MainActivity;->r:Lb/o;

    #@86
    if-eqz v7, :cond_dc

    #@88
    invoke-virtual {v7}, Landroid/view/View;->getVisibility()I

    #@8b
    move-result v4

    #@8c
    invoke-virtual {v3, v4}, Landroid/view/View;->setVisibility(I)V

    #@8f
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->w:Lb/q0;

    #@91
    if-eqz v3, :cond_d8

    #@93
    if-eqz v0, :cond_96

    #@95
    move v6, v5

    #@96
    :cond_96
    invoke-virtual {v3, v6}, Landroid/view/View;->setVisibility(I)V

    #@99
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->A:Lb/F;

    #@9b
    const-string v3, "header"

    #@9d
    if-eqz v0, :cond_d4

    #@9f
    iget-object v4, p0, Lio/github/xtratter/droidtop/MainActivity;->w:Lb/q0;

    #@a1
    if-eqz v4, :cond_d0

    #@a3
    invoke-virtual {v4}, Landroid/view/View;->getVisibility()I

    #@a6
    move-result v2

    #@a7
    invoke-virtual {v0, v2}, Landroid/view/View;->setVisibility(I)V

    #@aa
    invoke-virtual {p0}, Lio/github/xtratter/droidtop/MainActivity;->s()V

    #@ad
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->A:Lb/F;

    #@af
    if-eqz v0, :cond_cc

    #@b1
    invoke-virtual {v0}, Landroid/view/View;->requestLayout()V

    #@b4
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->c:Landroid/widget/ListView;

    #@b6
    if-eqz v0, :cond_c6

    #@b8
    invoke-virtual {v0}, Landroid/widget/AbsListView;->invalidateViews()V

    #@bb
    sget-object v0, Lio/github/xtratter/droidtop/OverlayService;->h:Lio/github/xtratter/droidtop/OverlayService;

    #@bd
    if-eqz v0, :cond_c2

    #@bf
    invoke-virtual {v0}, Lio/github/xtratter/droidtop/OverlayService;->c()V

    #@c2
    :cond_c2
    invoke-virtual {p0, v5}, Lio/github/xtratter/droidtop/MainActivity;->n(Z)V

    #@c5
    return-void

    #@c6
    :cond_c6
    const-string v0, "list"

    #@c8
    invoke-static {v0}, Lj/d;->g(Ljava/lang/String;)V

    #@cb
    throw v1

    #@cc
    :cond_cc
    invoke-static {v3}, Lj/d;->g(Ljava/lang/String;)V

    #@cf
    throw v1

    #@d0
    :cond_d0
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@d3
    throw v1

    #@d4
    :cond_d4
    invoke-static {v3}, Lj/d;->g(Ljava/lang/String;)V

    #@d7
    throw v1

    #@d8
    :cond_d8
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@db
    throw v1

    #@dc
    :cond_dc
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@df
    throw v1

    #@e0
    :cond_e0
    const-string v0, "sortScroll"

    #@e2
    invoke-static {v0}, Lj/d;->g(Ljava/lang/String;)V

    #@e5
    throw v1

    #@e6
    :cond_e6
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@e9
    throw v1

    #@ea
    :cond_ea
    const-string v0, "chips"

    #@ec
    invoke-static {v0}, Lj/d;->g(Ljava/lang/String;)V

    #@ef
    throw v1

    #@f0
    :cond_f0
    const-string v0, "gpuCard"

    #@f2
    invoke-static {v0}, Lj/d;->g(Ljava/lang/String;)V

    #@f5
    throw v1

    #@f6
    :cond_f6
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@f9
    throw v1

    #@fa
    :cond_fa
    const-string v0, "batteryCard"

    #@fc
    invoke-static {v0}, Lj/d;->g(Ljava/lang/String;)V

    #@ff
    throw v1

    #@100
    :cond_100
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@103
    throw v1

    #@104
    :cond_104
    const-string v0, "memCard"

    #@106
    invoke-static {v0}, Lj/d;->g(Ljava/lang/String;)V

    #@109
    throw v1

    #@10a
    :cond_10a
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@10d
    throw v1

    #@10e
    :cond_10e
    invoke-static {v3}, Lj/d;->g(Ljava/lang/String;)V

    #@111
    throw v1

    #@112
    :cond_112
    invoke-static {v3}, Lj/d;->g(Ljava/lang/String;)V

    #@115
    throw v1

    #@116
    :cond_116
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@119
    throw v1

    #@11a
    :cond_11a
    invoke-static {v3}, Lj/d;->g(Ljava/lang/String;)V

    #@11d
    throw v1

    #@11e
    :cond_11e
    const-string v0, "table"

    #@120
    invoke-static {v0}, Lj/d;->g(Ljava/lang/String;)V

    #@123
    throw v1
.end method

.method public final dispatchTouchEvent(Landroid/view/MotionEvent;)Z
    .registers 6

    #@0
    const-string v0, "e"

    #@2
    invoke-static {p1, v0}, Lj/d;->e(Ljava/lang/Object;Ljava/lang/String;)V

    #@5
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@7
    if-eqz v0, :cond_5a

    #@9
    invoke-virtual {v0}, Lb/y0;->e()Z

    #@c
    move-result v0

    #@d
    if-nez v0, :cond_14

    #@f
    invoke-super {p0, p1}, Landroid/app/Activity;->dispatchTouchEvent(Landroid/view/MotionEvent;)Z

    #@12
    move-result p1

    #@13
    return p1

    #@14
    :cond_14
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->J:Ld/d;

    #@16
    invoke-virtual {v0}, Ld/d;->a()Ljava/lang/Object;

    #@19
    move-result-object v1

    #@1a
    check-cast v1, Landroid/view/ScaleGestureDetector;

    #@1c
    invoke-virtual {v1, p1}, Landroid/view/ScaleGestureDetector;->onTouchEvent(Landroid/view/MotionEvent;)Z

    #@1f
    iget-boolean v1, p0, Lio/github/xtratter/droidtop/MainActivity;->I:Z

    #@21
    if-nez v1, :cond_28

    #@23
    invoke-super {p0, p1}, Landroid/app/Activity;->dispatchTouchEvent(Landroid/view/MotionEvent;)Z

    #@26
    move-result p1

    #@27
    return p1

    #@28
    :cond_28
    invoke-virtual {p1}, Landroid/view/MotionEvent;->getActionMasked()I

    #@2b
    move-result v1

    #@2c
    const/4 v2, 0x5

    #@2d
    const/4 v3, 0x3

    #@2e
    if-eq v1, v2, :cond_3c

    #@30
    invoke-virtual {v0}, Ld/d;->a()Ljava/lang/Object;

    #@33
    move-result-object v0

    #@34
    check-cast v0, Landroid/view/ScaleGestureDetector;

    #@36
    invoke-virtual {v0}, Landroid/view/ScaleGestureDetector;->isInProgress()Z

    #@39
    move-result v0

    #@3a
    if-eqz v0, :cond_49

    #@3c
    :cond_3c
    invoke-static {p1}, Landroid/view/MotionEvent;->obtain(Landroid/view/MotionEvent;)Landroid/view/MotionEvent;

    #@3f
    move-result-object v0

    #@40
    invoke-virtual {v0, v3}, Landroid/view/MotionEvent;->setAction(I)V

    #@43
    invoke-super {p0, v0}, Landroid/app/Activity;->dispatchTouchEvent(Landroid/view/MotionEvent;)Z

    #@46
    invoke-virtual {v0}, Landroid/view/MotionEvent;->recycle()V

    #@49
    :cond_49
    invoke-virtual {p1}, Landroid/view/MotionEvent;->getActionMasked()I

    #@4c
    move-result v0

    #@4d
    const/4 v1, 0x1

    #@4e
    if-eq v0, v1, :cond_56

    #@50
    invoke-virtual {p1}, Landroid/view/MotionEvent;->getActionMasked()I

    #@53
    move-result p1

    #@54
    if-ne p1, v3, :cond_59

    #@56
    :cond_56
    const/4 p1, 0x0

    #@57
    iput-boolean p1, p0, Lio/github/xtratter/droidtop/MainActivity;->I:Z

    #@59
    :cond_59
    return v1

    #@5a
    :cond_5a
    const-string p1, "prefs"

    #@5c
    invoke-static {p1}, Lj/d;->g(Ljava/lang/String;)V

    #@5f
    const/4 p1, 0x0

    #@60
    throw p1
.end method

.method public final e(Li/a;)V
    .registers 2

    #@0
    invoke-interface {p1}, Li/a;->a()Ljava/lang/Object;

    #@3
    sget p1, Lb/r1;->a:I

    #@5
    iget-object p1, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@7
    if-eqz p1, :cond_33

    #@9
    invoke-virtual {p1}, Lb/y0;->g()Lb/p1;

    #@c
    move-result-object p1

    #@d
    invoke-static {p0, p1}, Lb/r1;->a(Landroid/content/ContextWrapper;Lb/p1;)V

    #@10
    sget-boolean p1, Lb/r1;->e:Z

    #@12
    if-eqz p1, :cond_18

    #@14
    const p1, 0x7f090001

    #@17
    goto :goto_1a

    #@18
    :cond_18
    const/high16 p1, 0x7f090000

    #@1a
    :goto_1a
    invoke-virtual {p0, p1}, Landroid/content/Context;->setTheme(I)V

    #@1d
    invoke-virtual {p0}, Lio/github/xtratter/droidtop/MainActivity;->h()V

    #@20
    invoke-virtual {p0}, Landroid/app/Activity;->getWindow()Landroid/view/Window;

    #@23
    move-result-object p1

    #@24
    invoke-virtual {p1}, Landroid/view/Window;->getDecorView()Landroid/view/View;

    #@27
    move-result-object p1

    #@28
    invoke-virtual {p1}, Landroid/view/View;->requestApplyInsets()V

    #@2b
    sget-object p1, Lio/github/xtratter/droidtop/OverlayService;->h:Lio/github/xtratter/droidtop/OverlayService;

    #@2d
    if-eqz p1, :cond_32

    #@2f
    invoke-virtual {p1}, Lio/github/xtratter/droidtop/OverlayService;->e()V

    #@32
    :cond_32
    return-void

    #@33
    :cond_33
    const-string p1, "prefs"

    #@35
    invoke-static {p1}, Lj/d;->g(Ljava/lang/String;)V

    #@38
    const/4 p1, 0x0

    #@39
    throw p1
.end method

.method public final h()V
    .registers 18

    #@0
    move-object/from16 v0, p0

    #@2
    const/4 v2, 0x3

    #@3
    const/4 v3, 0x5

    #@4
    const/4 v5, 0x1

    #@5
    invoke-virtual/range {p0 .. p0}, Landroid/app/Activity;->getWindow()Landroid/view/Window;

    #@8
    move-result-object v6

    #@9
    sget-boolean v7, Lb/r1;->f:Z

    #@b
    if-eqz v7, :cond_13

    #@d
    new-instance v7, Lb/c;

    #@f
    invoke-direct {v7}, Lb/c;-><init>()V

    #@12
    goto :goto_1a

    #@13
    :cond_13
    new-instance v7, Landroid/graphics/drawable/ColorDrawable;

    #@15
    sget v8, Lb/r1;->d:I

    #@17
    invoke-direct {v7, v8}, Landroid/graphics/drawable/ColorDrawable;-><init>(I)V

    #@1a
    :goto_1a
    invoke-virtual {v6, v7}, Landroid/view/Window;->setBackgroundDrawable(Landroid/graphics/drawable/Drawable;)V

    #@1d
    sget v6, Landroid/os/Build$VERSION;->SDK_INT:I

    #@1f
    const/16 v7, 0x1e

    #@21
    if-lt v6, v7, :cond_2b

    #@23
    invoke-virtual/range {p0 .. p0}, Landroid/app/Activity;->getWindow()Landroid/view/Window;

    #@26
    move-result-object v8

    #@27
    invoke-static {v8}, Lb/V;->h(Landroid/view/Window;)V

    #@2a
    goto :goto_40

    #@2b
    :cond_2b
    invoke-virtual/range {p0 .. p0}, Landroid/app/Activity;->getWindow()Landroid/view/Window;

    #@2e
    move-result-object v8

    #@2f
    invoke-virtual {v8}, Landroid/view/Window;->getDecorView()Landroid/view/View;

    #@32
    move-result-object v8

    #@33
    sget-boolean v9, Lb/r1;->e:Z

    #@35
    if-eqz v9, :cond_3a

    #@37
    const/16 v9, 0x2010

    #@39
    goto :goto_3b

    #@3a
    :cond_3a
    const/4 v9, 0x0

    #@3b
    :goto_3b
    or-int/lit16 v9, v9, 0x700

    #@3d
    invoke-virtual {v8, v9}, Landroid/view/View;->setSystemUiVisibility(I)V

    #@40
    :goto_40
    const/16 v8, 0x1d

    #@42
    if-lt v6, v8, :cond_52

    #@44
    invoke-virtual/range {p0 .. p0}, Landroid/app/Activity;->getWindow()Landroid/view/Window;

    #@47
    move-result-object v8

    #@48
    invoke-static {v8}, Lb/W;->o(Landroid/view/Window;)V

    #@4b
    invoke-virtual/range {p0 .. p0}, Landroid/app/Activity;->getWindow()Landroid/view/Window;

    #@4e
    move-result-object v8

    #@4f
    invoke-static {v8}, Lb/W;->s(Landroid/view/Window;)V

    #@52
    :cond_52
    const/high16 v8, 0x7f040000

    #@54
    invoke-virtual {v0, v8}, Landroid/app/Activity;->setContentView(I)V

    #@57
    new-instance v8, Lb/n1;

    #@59
    invoke-direct {v8, v0}, Lb/n1;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@5c
    const v9, 0x7f080037

    #@5f
    invoke-virtual {v0, v9}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@62
    move-result-object v9

    #@63
    const-string v10, "<set-?>"

    #@65
    invoke-static {v9, v10}, Lj/d;->e(Ljava/lang/Object;Ljava/lang/String;)V

    #@68
    iput-object v9, v8, Lb/n1;->j:Ljava/lang/String;

    #@6a
    iput-object v8, v0, Lio/github/xtratter/droidtop/MainActivity;->b:Lb/n1;

    #@6c
    const v8, 0x7f030009

    #@6f
    invoke-virtual {v0, v8}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@72
    move-result-object v8

    #@73
    check-cast v8, Landroid/widget/ListView;

    #@75
    iput-object v8, v0, Lio/github/xtratter/droidtop/MainActivity;->c:Landroid/widget/ListView;

    #@77
    const v8, 0x7f030012

    #@7a
    invoke-virtual {v0, v8}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@7d
    move-result-object v8

    #@7e
    iput-object v8, v0, Lio/github/xtratter/droidtop/MainActivity;->d:Landroid/view/View;

    #@80
    const v8, 0x7f03000a

    #@83
    invoke-virtual {v0, v8}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@86
    move-result-object v9

    #@87
    check-cast v9, Landroid/widget/TextView;

    #@89
    iput-object v9, v0, Lio/github/xtratter/droidtop/MainActivity;->f:Landroid/widget/TextView;

    #@8b
    const v9, 0x7f030004

    #@8e
    invoke-virtual {v0, v9}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@91
    move-result-object v10

    #@92
    check-cast v10, Landroid/widget/ImageButton;

    #@94
    iput-object v10, v0, Lio/github/xtratter/droidtop/MainActivity;->g:Landroid/widget/ImageButton;

    #@96
    const v10, 0x7f030003

    #@99
    invoke-virtual {v0, v10}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@9c
    move-result-object v11

    #@9d
    check-cast v11, Landroid/widget/ImageButton;

    #@9f
    iput-object v11, v0, Lio/github/xtratter/droidtop/MainActivity;->h:Landroid/widget/ImageButton;

    #@a1
    const v11, 0x7f03000d

    #@a4
    invoke-virtual {v0, v11}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@a7
    move-result-object v11

    #@a8
    iput-object v11, v0, Lio/github/xtratter/droidtop/MainActivity;->i:Landroid/view/View;

    #@aa
    const v11, 0x7f03000e

    #@ad
    invoke-virtual {v0, v11}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@b0
    move-result-object v11

    #@b1
    check-cast v11, Landroid/widget/EditText;

    #@b3
    iput-object v11, v0, Lio/github/xtratter/droidtop/MainActivity;->j:Landroid/widget/EditText;

    #@b5
    sget v11, Lb/r1;->a:I

    #@b7
    sget v11, Lb/r1;->d:I

    #@b9
    sget v12, Lb/r1;->y:I

    #@bb
    const v13, 0x3f19999a    # 0.6f

    #@be
    invoke-static {v11, v12, v13}, Lb/r1;->i(IIF)I

    #@c1
    move-result v11

    #@c2
    const v12, 0x3f666666    # 0.9f

    #@c5
    invoke-static {v11, v12}, Lb/r1;->q(IF)I

    #@c8
    move-result v11

    #@c9
    const v12, 0x7f030001

    #@cc
    invoke-virtual {v0, v12}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@cf
    move-result-object v12

    #@d0
    new-instance v13, Lb/B;

    #@d2
    const/high16 v14, 0x42000000    # 32.0f

    #@d4
    const/16 v15, 0x8

    #@d6
    invoke-direct {v13, v0, v14, v11, v15}, Lb/B;-><init>(Landroid/content/Context;FII)V

    #@d9
    invoke-virtual {v12, v13}, Landroid/view/View;->setBackground(Landroid/graphics/drawable/Drawable;)V

    #@dc
    iget-object v12, v0, Lio/github/xtratter/droidtop/MainActivity;->i:Landroid/view/View;

    #@de
    if-eqz v12, :cond_53b

    #@e0
    new-instance v14, Lb/B;

    #@e2
    const/high16 v13, 0x41d00000    # 26.0f

    #@e4
    invoke-direct {v14, v0, v13, v11, v15}, Lb/B;-><init>(Landroid/content/Context;FII)V

    #@e7
    invoke-virtual {v12, v14}, Landroid/view/View;->setBackground(Landroid/graphics/drawable/Drawable;)V

    #@ea
    const v11, 0x7f030013

    #@ed
    invoke-virtual {v0, v11}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@f0
    move-result-object v11

    #@f1
    iput-object v11, v0, Lio/github/xtratter/droidtop/MainActivity;->k:Landroid/view/View;

    #@f3
    const-string v12, "topScrim"

    #@f5
    if-eqz v11, :cond_536

    #@f7
    new-instance v13, Landroid/graphics/drawable/GradientDrawable;

    #@f9
    sget-object v14, Landroid/graphics/drawable/GradientDrawable$Orientation;->TOP_BOTTOM:Landroid/graphics/drawable/GradientDrawable$Orientation;

    #@fb
    sget v15, Lb/r1;->d:I

    #@fd
    const v4, 0x3f70a3d7    # 0.94f

    #@100
    invoke-static {v15, v4}, Lb/r1;->q(IF)I

    #@103
    move-result v4

    #@104
    sget v15, Lb/r1;->d:I

    #@106
    const v8, 0x3f333333    # 0.7f

    #@109
    invoke-static {v15, v8}, Lb/r1;->q(IF)I

    #@10c
    move-result v8

    #@10d
    sget v15, Lb/r1;->d:I

    #@10f
    const/4 v1, 0x0

    #@110
    invoke-static {v15, v1}, Lb/r1;->q(IF)I

    #@113
    move-result v15

    #@114
    filled-new-array {v4, v8, v15}, [I

    #@117
    move-result-object v4

    #@118
    invoke-direct {v13, v14, v4}, Landroid/graphics/drawable/GradientDrawable;-><init>(Landroid/graphics/drawable/GradientDrawable$Orientation;[I)V

    #@11b
    invoke-virtual {v11, v13}, Landroid/view/View;->setBackground(Landroid/graphics/drawable/Drawable;)V

    #@11e
    if-lt v6, v7, :cond_135

    #@120
    invoke-virtual/range {p0 .. p0}, Landroid/app/Activity;->getWindow()Landroid/view/Window;

    #@123
    move-result-object v4

    #@124
    invoke-static {v4}, Lb/V;->f(Landroid/view/Window;)Landroid/view/WindowInsetsController;

    #@127
    move-result-object v4

    #@128
    if-eqz v4, :cond_135

    #@12a
    sget-boolean v6, Lb/r1;->e:Z

    #@12c
    if-eqz v6, :cond_131

    #@12e
    const/16 v6, 0x18

    #@130
    goto :goto_132

    #@131
    :cond_131
    const/4 v6, 0x0

    #@132
    :goto_132
    invoke-static {v4, v6}, Lb/V;->i(Landroid/view/WindowInsetsController;I)V

    #@135
    :cond_135
    sget v4, Lb/r1;->n:I

    #@137
    invoke-static {v4}, Landroid/content/res/ColorStateList;->valueOf(I)Landroid/content/res/ColorStateList;

    #@13a
    move-result-object v4

    #@13b
    const-string v6, "valueOf(...)"

    #@13d
    invoke-static {v4, v6}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@140
    const v6, 0x7f030005

    #@143
    const v7, 0x7f030002

    #@146
    const v8, 0x7f030006

    #@149
    filled-new-array {v6, v9, v10, v7, v8}, [I

    #@14c
    move-result-object v11

    #@14d
    const/4 v13, 0x0

    #@14e
    :goto_14e
    if-ge v13, v3, :cond_15d

    #@150
    aget v14, v11, v13

    #@152
    invoke-virtual {v0, v14}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@155
    move-result-object v14

    #@156
    check-cast v14, Landroid/widget/ImageButton;

    #@158
    invoke-virtual {v14, v4}, Landroid/widget/ImageView;->setImageTintList(Landroid/content/res/ColorStateList;)V

    #@15b
    add-int/2addr v13, v5

    #@15c
    goto :goto_14e

    #@15d
    :cond_15d
    const v11, 0x7f03000f

    #@160
    invoke-virtual {v0, v11}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@163
    move-result-object v11

    #@164
    check-cast v11, Landroid/widget/ImageView;

    #@166
    invoke-virtual {v11, v4}, Landroid/widget/ImageView;->setImageTintList(Landroid/content/res/ColorStateList;)V

    #@169
    const v4, 0x7f030011

    #@16c
    invoke-virtual {v0, v4}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@16f
    move-result-object v11

    #@170
    check-cast v11, Landroid/widget/TextView;

    #@172
    sget v13, Lb/r1;->n:I

    #@174
    invoke-virtual {v11, v13}, Landroid/widget/TextView;->setTextColor(I)V

    #@177
    iget-object v11, v0, Lio/github/xtratter/droidtop/MainActivity;->j:Landroid/widget/EditText;

    #@179
    const-string v13, "searchField"

    #@17b
    if-eqz v11, :cond_531

    #@17d
    sget v14, Lb/r1;->n:I

    #@17f
    invoke-virtual {v11, v14}, Landroid/widget/TextView;->setTextColor(I)V

    #@182
    iget-object v11, v0, Lio/github/xtratter/droidtop/MainActivity;->j:Landroid/widget/EditText;

    #@184
    if-eqz v11, :cond_52c

    #@186
    sget v14, Lb/r1;->p:I

    #@188
    invoke-virtual {v11, v14}, Landroid/widget/TextView;->setHintTextColor(I)V

    #@18b
    invoke-virtual {v0, v4}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@18e
    move-result-object v11

    #@18f
    check-cast v11, Landroid/widget/TextView;

    #@191
    new-instance v14, Lb/a0;

    #@193
    invoke-direct {v14, v0, v5}, Lb/a0;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@196
    invoke-virtual {v11, v14}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@199
    new-instance v14, Lb/c0;

    #@19b
    invoke-direct {v14, v0}, Lb/c0;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@19e
    invoke-virtual {v11, v14}, Landroid/view/View;->setOnLongClickListener(Landroid/view/View$OnLongClickListener;)V

    #@1a1
    invoke-virtual {v0, v6}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@1a4
    move-result-object v11

    #@1a5
    new-instance v14, Lb/a0;

    #@1a7
    const/4 v15, 0x2

    #@1a8
    invoke-direct {v14, v0, v15}, Lb/a0;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@1ab
    invoke-virtual {v11, v14}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@1ae
    invoke-virtual {v0, v8}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@1b1
    move-result-object v11

    #@1b2
    new-instance v14, Lb/a0;

    #@1b4
    invoke-direct {v14, v0, v2}, Lb/a0;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@1b7
    invoke-virtual {v11, v14}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@1ba
    iget-object v11, v0, Lio/github/xtratter/droidtop/MainActivity;->g:Landroid/widget/ImageButton;

    #@1bc
    if-eqz v11, :cond_525

    #@1be
    new-instance v14, Lb/a0;

    #@1c0
    const/4 v15, 0x4

    #@1c1
    invoke-direct {v14, v0, v15}, Lb/a0;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@1c4
    invoke-virtual {v11, v14}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@1c7
    iget-object v11, v0, Lio/github/xtratter/droidtop/MainActivity;->h:Landroid/widget/ImageButton;

    #@1c9
    if-eqz v11, :cond_51e

    #@1cb
    new-instance v14, Lb/a0;

    #@1cd
    invoke-direct {v14, v0, v3}, Lb/a0;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@1d0
    invoke-virtual {v11, v14}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@1d3
    invoke-virtual {v0, v7}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@1d6
    move-result-object v11

    #@1d7
    new-instance v14, Lb/a0;

    #@1d9
    const/4 v15, 0x6

    #@1da
    invoke-direct {v14, v0, v15}, Lb/a0;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@1dd
    invoke-virtual {v11, v14}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@1e0
    iget-object v11, v0, Lio/github/xtratter/droidtop/MainActivity;->f:Landroid/widget/TextView;

    #@1e2
    if-eqz v11, :cond_517

    #@1e4
    new-instance v14, Lb/a0;

    #@1e6
    const/4 v15, 0x7

    #@1e7
    invoke-direct {v14, v0, v15}, Lb/a0;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@1ea
    invoke-virtual {v11, v14}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@1ed
    new-instance v11, Ld/e;

    #@1ef
    invoke-static {v6}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@1f2
    move-result-object v6

    #@1f3
    const v14, 0x7f0800ee

    #@1f6
    invoke-static {v14}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@1f9
    move-result-object v14

    #@1fa
    const v15, 0x7f0800a5

    #@1fd
    invoke-static {v15}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@200
    move-result-object v15

    #@201
    invoke-direct {v11, v6, v14, v15}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@204
    new-instance v6, Ld/e;

    #@206
    invoke-static {v9}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@209
    move-result-object v9

    #@20a
    const v14, 0x7f0800ca

    #@20d
    invoke-static {v14}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@210
    move-result-object v14

    #@211
    const v15, 0x7f0800a4

    #@214
    invoke-static {v15}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@217
    move-result-object v15

    #@218
    invoke-direct {v6, v9, v14, v15}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@21b
    new-instance v9, Ld/e;

    #@21d
    invoke-static {v10}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@220
    move-result-object v10

    #@221
    const v14, 0x7f0800bf

    #@224
    invoke-static {v14}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@227
    move-result-object v14

    #@228
    const v15, 0x7f0800a3

    #@22b
    invoke-static {v15}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@22e
    move-result-object v15

    #@22f
    invoke-direct {v9, v10, v14, v15}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@232
    new-instance v10, Ld/e;

    #@234
    invoke-static {v7}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@237
    move-result-object v7

    #@238
    const v14, 0x7f0800f1

    #@23b
    invoke-static {v14}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@23e
    move-result-object v14

    #@23f
    const v15, 0x7f0800a2

    #@242
    invoke-static {v15}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@245
    move-result-object v15

    #@246
    invoke-direct {v10, v7, v14, v15}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@249
    new-instance v7, Ld/e;

    #@24b
    const v14, 0x7f03000a

    #@24e
    invoke-static {v14}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@251
    move-result-object v14

    #@252
    const v15, 0x7f0800a1

    #@255
    invoke-static {v15}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@258
    move-result-object v15

    #@259
    const v16, 0x7f0800a0

    #@25c
    invoke-static/range {v16 .. v16}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@25f
    move-result-object v3

    #@260
    invoke-direct {v7, v14, v15, v3}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@263
    filled-new-array {v11, v6, v9, v10, v7}, [Ld/e;

    #@266
    move-result-object v3

    #@267
    invoke-static {v3}, Le/h;->o([Ljava/lang/Object;)Ljava/util/List;

    #@26a
    move-result-object v3

    #@26b
    invoke-interface {v3}, Ljava/util/List;->iterator()Ljava/util/Iterator;

    #@26e
    move-result-object v3

    #@26f
    :goto_26f
    invoke-interface {v3}, Ljava/util/Iterator;->hasNext()Z

    #@272
    move-result v6

    #@273
    sget-object v7, Lc/e;->a:Lc/e;

    #@275
    if-eqz v6, :cond_2c0

    #@277
    invoke-interface {v3}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@27a
    move-result-object v6

    #@27b
    check-cast v6, Ld/e;

    #@27d
    iget-object v9, v6, Ld/e;->a:Ljava/lang/Object;

    #@27f
    check-cast v9, Ljava/lang/Number;

    #@281
    invoke-virtual {v9}, Ljava/lang/Number;->intValue()I

    #@284
    move-result v9

    #@285
    iget-object v10, v6, Ld/e;->b:Ljava/lang/Object;

    #@287
    check-cast v10, Ljava/lang/Number;

    #@289
    invoke-virtual {v10}, Ljava/lang/Number;->intValue()I

    #@28c
    move-result v10

    #@28d
    iget-object v6, v6, Ld/e;->c:Ljava/lang/Number;

    #@28f
    invoke-virtual {v6}, Ljava/lang/Number;->intValue()I

    #@292
    move-result v6

    #@293
    invoke-virtual {v0, v9}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@296
    move-result-object v9

    #@297
    sget-object v11, Lc/g;->a:Lc/f;

    #@299
    invoke-static {v9}, Lj/d;->b(Ljava/lang/Object;)V

    #@29c
    invoke-static {v9, v7}, Lc/g;->c(Landroid/view/View;Lc/e;)V

    #@29f
    invoke-virtual {v9}, Landroid/view/View;->getContext()Landroid/content/Context;

    #@2a2
    move-result-object v7

    #@2a3
    invoke-virtual {v7, v10}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@2a6
    move-result-object v7

    #@2a7
    const-string v10, "getString(...)"

    #@2a9
    invoke-static {v7, v10}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@2ac
    invoke-virtual {v9}, Landroid/view/View;->getContext()Landroid/content/Context;

    #@2af
    move-result-object v11

    #@2b0
    invoke-virtual {v11, v6}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@2b3
    move-result-object v6

    #@2b4
    invoke-static {v6, v10}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@2b7
    new-instance v10, Lb/t;

    #@2b9
    invoke-direct {v10, v7, v6, v5}, Lb/t;-><init>(Ljava/lang/Object;Ljava/lang/Object;I)V

    #@2bc
    invoke-virtual {v9, v10}, Landroid/view/View;->setOnLongClickListener(Landroid/view/View$OnLongClickListener;)V

    #@2bf
    goto :goto_26f

    #@2c0
    :cond_2c0
    sget-object v3, Lc/g;->a:Lc/f;

    #@2c2
    invoke-virtual {v0, v4}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@2c5
    move-result-object v3

    #@2c6
    const-string v4, "findViewById(...)"

    #@2c8
    invoke-static {v3, v4}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@2cb
    sget-object v6, Lc/e;->b:Lc/e;

    #@2cd
    invoke-static {v3, v6}, Lc/g;->c(Landroid/view/View;Lc/e;)V

    #@2d0
    invoke-virtual {v0, v8}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@2d3
    move-result-object v3

    #@2d4
    invoke-static {v3, v4}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@2d7
    invoke-static {v3, v7}, Lc/g;->c(Landroid/view/View;Lc/e;)V

    #@2da
    iget-object v3, v0, Lio/github/xtratter/droidtop/MainActivity;->j:Landroid/widget/EditText;

    #@2dc
    if-eqz v3, :cond_512

    #@2de
    new-instance v4, Lb/n0;

    #@2e0
    invoke-direct {v4, v0}, Lb/n0;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@2e3
    invoke-virtual {v3, v4}, Landroid/widget/TextView;->addTextChangedListener(Landroid/text/TextWatcher;)V

    #@2e6
    new-instance v3, Landroid/widget/LinearLayout;

    #@2e8
    invoke-direct {v3, v0}, Landroid/widget/LinearLayout;-><init>(Landroid/content/Context;)V

    #@2eb
    invoke-virtual {v3, v5}, Landroid/widget/LinearLayout;->setOrientation(I)V

    #@2ee
    const/high16 v4, 0x41400000    # 12.0f

    #@2f0
    invoke-virtual {v0, v4}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@2f3
    move-result v6

    #@2f4
    invoke-virtual {v0, v4}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@2f7
    move-result v7

    #@2f8
    const/high16 v8, 0x40800000    # 4.0f

    #@2fa
    invoke-virtual {v0, v8}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@2fd
    move-result v8

    #@2fe
    const/4 v9, 0x0

    #@2ff
    invoke-virtual {v3, v6, v9, v7, v8}, Landroid/view/View;->setPadding(IIII)V

    #@302
    iput-object v3, v0, Lio/github/xtratter/droidtop/MainActivity;->e:Landroid/widget/LinearLayout;

    #@304
    new-instance v6, Landroid/widget/TextView;

    #@306
    invoke-direct {v6, v0}, Landroid/widget/TextView;-><init>(Landroid/content/Context;)V

    #@309
    new-instance v7, Lb/B;

    #@30b
    sget v8, Lb/r1;->a:I

    #@30d
    sget v8, Lb/r1;->z:I

    #@30f
    const/high16 v9, 0x41c00000    # 24.0f

    #@311
    const/16 v10, 0x8

    #@313
    invoke-direct {v7, v0, v9, v8, v10}, Lb/B;-><init>(Landroid/content/Context;FII)V

    #@316
    invoke-virtual {v6, v7}, Landroid/view/View;->setBackground(Landroid/graphics/drawable/Drawable;)V

    #@319
    const/high16 v7, 0x41900000    # 18.0f

    #@31b
    invoke-virtual {v0, v7}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@31e
    move-result v8

    #@31f
    const/high16 v10, 0x41600000    # 14.0f

    #@321
    invoke-virtual {v0, v10}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@324
    move-result v11

    #@325
    invoke-virtual {v0, v7}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@328
    move-result v13

    #@329
    invoke-virtual {v0, v10}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@32c
    move-result v10

    #@32d
    invoke-virtual {v6, v8, v11, v13, v10}, Landroid/widget/TextView;->setPadding(IIII)V

    #@330
    sget v8, Lb/r1;->A:I

    #@332
    invoke-virtual {v6, v8}, Landroid/widget/TextView;->setTextColor(I)V

    #@335
    const/high16 v8, 0x41580000    # 13.5f

    #@337
    invoke-virtual {v6, v8}, Landroid/widget/TextView;->setTextSize(F)V

    #@33a
    const v8, 0x3f933333    # 1.15f

    #@33d
    invoke-virtual {v6, v1, v8}, Landroid/widget/TextView;->setLineSpacing(FF)V

    #@340
    invoke-static {v0, v9, v1, v1}, Lb/r1;->n(Landroid/content/Context;FFF)Landroid/graphics/drawable/RippleDrawable;

    #@343
    move-result-object v8

    #@344
    invoke-virtual {v6, v8}, Landroid/view/View;->setForeground(Landroid/graphics/drawable/Drawable;)V

    #@347
    new-instance v8, Lb/a0;

    #@349
    const/4 v10, 0x0

    #@34a
    invoke-direct {v8, v0, v10}, Lb/a0;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@34d
    invoke-virtual {v6, v8}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@350
    invoke-static {v3, v0, v6}, Lio/github/xtratter/droidtop/MainActivity;->g(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;)V

    #@353
    iput-object v6, v0, Lio/github/xtratter/droidtop/MainActivity;->q:Landroid/widget/TextView;

    #@355
    new-instance v6, Lb/o;

    #@357
    invoke-direct {v6, v0}, Lb/o;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@35a
    invoke-static {v3, v0, v6}, Lio/github/xtratter/droidtop/MainActivity;->g(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;)V

    #@35d
    iput-object v6, v0, Lio/github/xtratter/droidtop/MainActivity;->r:Lb/o;

    #@35f
    new-instance v6, Lb/p0;

    #@361
    invoke-direct {v6, v0}, Lb/p0;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@364
    invoke-static {v3, v0, v6}, Lio/github/xtratter/droidtop/MainActivity;->g(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;)V

    #@367
    iput-object v6, v0, Lio/github/xtratter/droidtop/MainActivity;->s:Lb/p0;

    #@369
    new-instance v6, Lb/D;

    #@36b
    invoke-direct {v6, v0}, Lb/D;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@36e
    const/16 v8, 0x8

    #@370
    invoke-virtual {v6, v8}, Landroid/view/View;->setVisibility(I)V

    #@373
    invoke-static {v3, v0, v6}, Lio/github/xtratter/droidtop/MainActivity;->g(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;)V

    #@376
    iput-object v6, v0, Lio/github/xtratter/droidtop/MainActivity;->u:Lb/D;

    #@378
    new-instance v6, Lb/g;

    #@37a
    invoke-direct {v6, v0}, Lb/g;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@37d
    invoke-static {v3, v0, v6}, Lio/github/xtratter/droidtop/MainActivity;->g(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;)V

    #@380
    iput-object v6, v0, Lio/github/xtratter/droidtop/MainActivity;->t:Lb/g;

    #@382
    new-instance v6, Lb/k;

    #@384
    invoke-direct {v6, v0}, Lb/k;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@387
    invoke-static {v3, v0, v6, v7}, Lio/github/xtratter/droidtop/MainActivity;->f(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;F)V

    #@38a
    iput-object v6, v0, Lio/github/xtratter/droidtop/MainActivity;->v:Lb/k;

    #@38c
    new-instance v6, Lb/q0;

    #@38e
    invoke-direct {v6, v0}, Lb/q0;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@391
    new-instance v7, Lb/B;

    #@393
    const/16 v8, 0xc

    #@395
    const/4 v10, 0x0

    #@396
    invoke-direct {v7, v0, v9, v10, v8}, Lb/B;-><init>(Landroid/content/Context;FII)V

    #@399
    invoke-virtual {v6, v7}, Landroid/view/View;->setBackground(Landroid/graphics/drawable/Drawable;)V

    #@39c
    invoke-virtual {v0, v4}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@39f
    move-result v7

    #@3a0
    invoke-virtual {v0, v4}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@3a3
    move-result v8

    #@3a4
    invoke-virtual {v0, v4}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@3a7
    move-result v9

    #@3a8
    invoke-virtual {v0, v4}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@3ab
    move-result v10

    #@3ac
    invoke-virtual {v6, v7, v8, v9, v10}, Landroid/view/View;->setPadding(IIII)V

    #@3af
    invoke-static {v3, v0, v6}, Lio/github/xtratter/droidtop/MainActivity;->g(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;)V

    #@3b2
    iput-object v6, v0, Lio/github/xtratter/droidtop/MainActivity;->w:Lb/q0;

    #@3b4
    new-instance v6, Landroid/widget/TextView;

    #@3b6
    invoke-direct {v6, v0}, Landroid/widget/TextView;-><init>(Landroid/content/Context;)V

    #@3b9
    sget v7, Lb/r1;->n:I

    #@3bb
    invoke-virtual {v6, v7}, Landroid/widget/TextView;->setTextColor(I)V

    #@3be
    const/high16 v7, 0x41a00000    # 20.0f

    #@3c0
    invoke-virtual {v6, v7}, Landroid/widget/TextView;->setTextSize(F)V

    #@3c3
    sget-object v7, Lb/r1;->C:Landroid/graphics/Typeface;

    #@3c5
    invoke-virtual {v6, v7}, Landroid/widget/TextView;->setTypeface(Landroid/graphics/Typeface;)V

    #@3c8
    const/high16 v7, 0x41000000    # 8.0f

    #@3ca
    invoke-virtual {v0, v7}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@3cd
    move-result v8

    #@3ce
    const/4 v9, 0x0

    #@3cf
    invoke-virtual {v6, v8, v9, v9, v9}, Landroid/widget/TextView;->setPadding(IIII)V

    #@3d2
    const/high16 v8, 0x41200000    # 10.0f

    #@3d4
    invoke-static {v3, v0, v6, v8}, Lio/github/xtratter/droidtop/MainActivity;->f(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;F)V

    #@3d7
    iput-object v6, v0, Lio/github/xtratter/droidtop/MainActivity;->x:Landroid/widget/TextView;

    #@3d9
    new-instance v6, Lb/l1;

    #@3db
    invoke-direct {v6, v0}, Lb/l1;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@3de
    new-instance v8, Lb/f;

    #@3e0
    invoke-direct {v8, v0, v2}, Lb/f;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@3e3
    invoke-virtual {v6, v8}, Lb/l1;->setOnSort(Li/l;)V

    #@3e6
    new-instance v2, Lb/f;

    #@3e8
    const/4 v8, 0x4

    #@3e9
    invoke-direct {v2, v0, v8}, Lb/f;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@3ec
    invoke-virtual {v6, v2}, Lb/l1;->setOnTree(Li/a;)V

    #@3ef
    iput-object v6, v0, Lio/github/xtratter/droidtop/MainActivity;->z:Lb/l1;

    #@3f1
    new-instance v2, Landroid/widget/HorizontalScrollView;

    #@3f3
    invoke-direct {v2, v0}, Landroid/widget/HorizontalScrollView;-><init>(Landroid/content/Context;)V

    #@3f6
    const/4 v6, 0x0

    #@3f7
    invoke-virtual {v2, v6}, Landroid/view/View;->setHorizontalScrollBarEnabled(Z)V

    #@3fa
    invoke-virtual {v2, v6}, Landroid/view/ViewGroup;->setClipToPadding(Z)V

    #@3fd
    invoke-virtual {v0, v4}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@400
    move-result v8

    #@401
    invoke-virtual {v0, v4}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@404
    move-result v9

    #@405
    invoke-virtual {v2, v8, v6, v9, v6}, Landroid/view/View;->setPadding(IIII)V

    #@408
    iget-object v6, v0, Lio/github/xtratter/droidtop/MainActivity;->z:Lb/l1;

    #@40a
    if-eqz v6, :cond_50b

    #@40c
    invoke-virtual {v2, v6}, Landroid/widget/HorizontalScrollView;->addView(Landroid/view/View;)V

    #@40f
    invoke-static {v3, v0, v2, v7}, Lio/github/xtratter/droidtop/MainActivity;->f(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;F)V

    #@412
    iput-object v2, v0, Lio/github/xtratter/droidtop/MainActivity;->y:Landroid/widget/HorizontalScrollView;

    #@414
    invoke-virtual {v2}, Landroid/view/View;->getLayoutParams()Landroid/view/ViewGroup$LayoutParams;

    #@417
    move-result-object v2

    #@418
    const-string v6, "null cannot be cast to non-null type android.widget.LinearLayout.LayoutParams"

    #@41a
    invoke-static {v2, v6}, Lj/d;->c(Ljava/lang/Object;Ljava/lang/String;)V

    #@41d
    check-cast v2, Landroid/widget/LinearLayout$LayoutParams;

    #@41f
    invoke-virtual {v0, v4}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@422
    move-result v6

    #@423
    neg-int v6, v6

    #@424
    iput v6, v2, Landroid/widget/LinearLayout$LayoutParams;->leftMargin:I

    #@426
    invoke-virtual {v0, v4}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@429
    move-result v4

    #@42a
    neg-int v4, v4

    #@42b
    iput v4, v2, Landroid/widget/LinearLayout$LayoutParams;->rightMargin:I

    #@42d
    new-instance v2, Lb/F;

    #@42f
    const/4 v4, 0x0

    #@430
    invoke-direct {v2, v0, v4}, Landroid/view/View;-><init>(Landroid/content/Context;Landroid/util/AttributeSet;)V

    #@433
    sget-object v4, Lb/k1;->g:Lb/k1;

    #@435
    iput-object v4, v2, Lb/F;->b:Lb/k1;

    #@437
    iget-object v4, v0, Lio/github/xtratter/droidtop/MainActivity;->b:Lb/n1;

    #@439
    if-eqz v4, :cond_504

    #@43b
    invoke-virtual {v2, v4}, Lb/F;->setTable(Lb/n1;)V

    #@43e
    new-instance v4, Lb/f;

    #@440
    const/4 v6, 0x5

    #@441
    invoke-direct {v4, v0, v6}, Lb/f;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@444
    invoke-virtual {v2, v4}, Lb/F;->setOnSort(Li/l;)V

    #@447
    iput-object v2, v0, Lio/github/xtratter/droidtop/MainActivity;->A:Lb/F;

    #@449
    invoke-static {v3, v0, v2, v1}, Lio/github/xtratter/droidtop/MainActivity;->f(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/view/View;F)V

    #@44c
    iget-object v2, v0, Lio/github/xtratter/droidtop/MainActivity;->c:Landroid/widget/ListView;

    #@44e
    const-string v4, "list"

    #@450
    if-eqz v2, :cond_4ff

    #@452
    const/4 v6, 0x0

    #@453
    const/4 v7, 0x0

    #@454
    invoke-virtual {v2, v3, v6, v7}, Landroid/widget/ListView;->addHeaderView(Landroid/view/View;Ljava/lang/Object;Z)V

    #@457
    const v2, 0x7f03000c

    #@45a
    invoke-virtual {v0, v2}, Landroid/app/Activity;->findViewById(I)Landroid/view/View;

    #@45d
    move-result-object v2

    #@45e
    new-instance v3, Lb/b0;

    #@460
    invoke-direct {v3, v0}, Lb/b0;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@463
    invoke-virtual {v2, v3}, Landroid/view/View;->setOnApplyWindowInsetsListener(Landroid/view/View$OnApplyWindowInsetsListener;)V

    #@466
    iget-object v2, v0, Lio/github/xtratter/droidtop/MainActivity;->d:Landroid/view/View;

    #@468
    if-eqz v2, :cond_4f8

    #@46a
    new-instance v3, Lb/Z;

    #@46c
    invoke-direct {v3, v0, v5}, Lb/Z;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@46f
    invoke-virtual {v2, v3}, Landroid/view/View;->addOnLayoutChangeListener(Landroid/view/View$OnLayoutChangeListener;)V

    #@472
    iget-object v2, v0, Lio/github/xtratter/droidtop/MainActivity;->c:Landroid/widget/ListView;

    #@474
    if-eqz v2, :cond_4f3

    #@476
    iget-object v3, v0, Lio/github/xtratter/droidtop/MainActivity;->B:Lb/l0;

    #@478
    invoke-virtual {v2, v3}, Landroid/widget/ListView;->setAdapter(Landroid/widget/ListAdapter;)V

    #@47b
    sget v2, Lc/b;->s:I

    #@47d
    iget-object v2, v0, Lio/github/xtratter/droidtop/MainActivity;->c:Landroid/widget/ListView;

    #@47f
    if-eqz v2, :cond_4ee

    #@481
    sget v3, Lb/r1;->d:I

    #@483
    const v6, 0x3f0ccccd    # 0.55f

    #@486
    invoke-static {v3, v6}, Lb/r1;->q(IF)I

    #@489
    move-result v3

    #@48a
    sget v6, Lb/r1;->d:I

    #@48c
    const v7, 0x3eb33333    # 0.35f

    #@48f
    invoke-static {v6, v7}, Lb/r1;->q(IF)I

    #@492
    move-result v6

    #@493
    invoke-static {v2, v1, v3, v6}, Lc/i;->b(Landroid/view/View;FII)Lc/b;

    #@496
    move-result-object v1

    #@497
    invoke-static {v1}, Lj/d;->b(Ljava/lang/Object;)V

    #@49a
    iput-object v1, v0, Lio/github/xtratter/droidtop/MainActivity;->l:Lc/b;

    #@49c
    invoke-virtual {v1, v5}, Lc/b;->setAlwaysTop(Z)V

    #@49f
    iget-object v1, v0, Lio/github/xtratter/droidtop/MainActivity;->l:Lc/b;

    #@4a1
    if-eqz v1, :cond_4e7

    #@4a3
    invoke-virtual {v1, v5}, Lc/b;->setAlwaysBottom(Z)V

    #@4a6
    iget-object v1, v0, Lio/github/xtratter/droidtop/MainActivity;->k:Landroid/view/View;

    #@4a8
    if-eqz v1, :cond_4e2

    #@4aa
    const/16 v2, 0x8

    #@4ac
    invoke-virtual {v1, v2}, Landroid/view/View;->setVisibility(I)V

    #@4af
    iget-object v1, v0, Lio/github/xtratter/droidtop/MainActivity;->c:Landroid/widget/ListView;

    #@4b1
    if-eqz v1, :cond_4dd

    #@4b3
    new-instance v2, Lb/Y;

    #@4b5
    invoke-direct {v2, v0}, Lb/Y;-><init>(Lio/github/xtratter/droidtop/MainActivity;)V

    #@4b8
    invoke-virtual {v1, v2}, Landroid/widget/AdapterView;->setOnItemClickListener(Landroid/widget/AdapterView$OnItemClickListener;)V

    #@4bb
    iget-object v1, v0, Lio/github/xtratter/droidtop/MainActivity;->c:Landroid/widget/ListView;

    #@4bd
    if-eqz v1, :cond_4d8

    #@4bf
    new-instance v2, Lb/Z;

    #@4c1
    const/4 v3, 0x0

    #@4c2
    invoke-direct {v2, v0, v3}, Lb/Z;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@4c5
    invoke-virtual {v1, v2}, Landroid/view/View;->addOnLayoutChangeListener(Landroid/view/View$OnLayoutChangeListener;)V

    #@4c8
    invoke-virtual/range {p0 .. p0}, Lio/github/xtratter/droidtop/MainActivity;->d()V

    #@4cb
    const/4 v1, 0x0

    #@4cc
    iput-object v1, v0, Lio/github/xtratter/droidtop/MainActivity;->m:Lb/a;

    #@4ce
    const/4 v1, -0x1

    #@4cf
    iput v1, v0, Lio/github/xtratter/droidtop/MainActivity;->n:I

    #@4d1
    invoke-virtual/range {p0 .. p0}, Lio/github/xtratter/droidtop/MainActivity;->t()V

    #@4d4
    invoke-virtual {v0, v5}, Lio/github/xtratter/droidtop/MainActivity;->n(Z)V

    #@4d7
    return-void

    #@4d8
    :cond_4d8
    const/4 v1, 0x0

    #@4d9
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@4dc
    throw v1

    #@4dd
    :cond_4dd
    const/4 v1, 0x0

    #@4de
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@4e1
    throw v1

    #@4e2
    :cond_4e2
    const/4 v1, 0x0

    #@4e3
    invoke-static {v12}, Lj/d;->g(Ljava/lang/String;)V

    #@4e6
    throw v1

    #@4e7
    :cond_4e7
    const/4 v1, 0x0

    #@4e8
    const-string v2, "edges"

    #@4ea
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@4ed
    throw v1

    #@4ee
    :cond_4ee
    const/4 v1, 0x0

    #@4ef
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@4f2
    throw v1

    #@4f3
    :cond_4f3
    const/4 v1, 0x0

    #@4f4
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@4f7
    throw v1

    #@4f8
    :cond_4f8
    const/4 v1, 0x0

    #@4f9
    const-string v2, "topBar"

    #@4fb
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@4fe
    throw v1

    #@4ff
    :cond_4ff
    const/4 v1, 0x0

    #@500
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@503
    throw v1

    #@504
    :cond_504
    const/4 v1, 0x0

    #@505
    const-string v2, "table"

    #@507
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@50a
    throw v1

    #@50b
    :cond_50b
    const/4 v1, 0x0

    #@50c
    const-string v2, "sortBar"

    #@50e
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@511
    throw v1

    #@512
    :cond_512
    const/4 v1, 0x0

    #@513
    invoke-static {v13}, Lj/d;->g(Ljava/lang/String;)V

    #@516
    throw v1

    #@517
    :cond_517
    const/4 v1, 0x0

    #@518
    const-string v2, "modeChip"

    #@51a
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@51d
    throw v1

    #@51e
    :cond_51e
    const/4 v1, 0x0

    #@51f
    const-string v2, "btnOverlay"

    #@521
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@524
    throw v1

    #@525
    :cond_525
    const/4 v1, 0x0

    #@526
    const-string v2, "btnPause"

    #@528
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@52b
    throw v1

    #@52c
    :cond_52c
    const/4 v1, 0x0

    #@52d
    invoke-static {v13}, Lj/d;->g(Ljava/lang/String;)V

    #@530
    throw v1

    #@531
    :cond_531
    const/4 v1, 0x0

    #@532
    invoke-static {v13}, Lj/d;->g(Ljava/lang/String;)V

    #@535
    throw v1

    #@536
    :cond_536
    const/4 v1, 0x0

    #@537
    invoke-static {v12}, Lj/d;->g(Ljava/lang/String;)V

    #@53a
    throw v1

    #@53b
    :cond_53b
    const/4 v1, 0x0

    #@53c
    const-string v2, "searchBox"

    #@53e
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@541
    throw v1
.end method

.method public final i(Lb/k1;)V
    .registers 9

    #@0
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@2
    const/4 v1, 0x0

    #@3
    const-string v2, "prefs"

    #@5
    if-eqz v0, :cond_5a

    #@7
    invoke-virtual {v0}, Lb/y0;->f()Lb/k1;

    #@a
    move-result-object v0

    #@b
    const/4 v3, 0x7

    #@c
    if-ne v0, p1, :cond_26

    #@e
    iget-object p1, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@10
    if-eqz p1, :cond_22

    #@12
    invoke-virtual {p1}, Lb/y0;->d()Z

    #@15
    move-result v0

    #@16
    xor-int/lit8 v0, v0, 0x1

    #@18
    sget-object v1, Lb/y0;->x:[Lj/f;

    #@1a
    aget-object v1, v1, v3

    #@1c
    iget-object p1, p1, Lb/y0;->i:Lb/w0;

    #@1e
    invoke-virtual {p1, v1, v0}, Lb/w0;->c(Lj/f;Z)V

    #@21
    goto :goto_4a

    #@22
    :cond_22
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@25
    throw v1

    #@26
    :cond_26
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@28
    if-eqz v0, :cond_56

    #@2a
    invoke-virtual {p1}, Ljava/lang/Enum;->name()Ljava/lang/String;

    #@2d
    move-result-object v4

    #@2e
    const-string v5, "<set-?>"

    #@30
    invoke-static {v4, v5}, Lj/d;->e(Ljava/lang/Object;Ljava/lang/String;)V

    #@33
    sget-object v5, Lb/y0;->x:[Lj/f;

    #@35
    const/4 v6, 0x6

    #@36
    aget-object v6, v5, v6

    #@38
    iget-object v0, v0, Lb/y0;->h:Lb/Q;

    #@3a
    invoke-virtual {v0, v6, v4}, Lb/Q;->b(Lj/f;Ljava/lang/String;)V

    #@3d
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@3f
    if-eqz v0, :cond_52

    #@41
    aget-object v1, v5, v3

    #@43
    iget-object v0, v0, Lb/y0;->i:Lb/w0;

    #@45
    iget-boolean p1, p1, Lb/k1;->b:Z

    #@47
    invoke-virtual {v0, v1, p1}, Lb/w0;->c(Lj/f;Z)V

    #@4a
    :goto_4a
    invoke-virtual {p0}, Lio/github/xtratter/droidtop/MainActivity;->s()V

    #@4d
    const/4 p1, 0x0

    #@4e
    invoke-virtual {p0, p1}, Lio/github/xtratter/droidtop/MainActivity;->n(Z)V

    #@51
    return-void

    #@52
    :cond_52
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@55
    throw v1

    #@56
    :cond_56
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@59
    throw v1

    #@5a
    :cond_5a
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@5d
    throw v1
.end method

.method public final j(F)I
    .registers 3

    #@0
    sget v0, Lb/r1;->a:I

    #@2
    invoke-static {p0, p1}, Lb/r1;->b(Landroid/content/Context;F)F

    #@5
    move-result p1

    #@6
    float-to-int p1, p1

    #@7
    return p1
.end method

.method public final k(Landroid/app/AlertDialog;Landroid/widget/LinearLayout;)V
    .registers 19

    #@0
    move-object/from16 v6, p0

    #@2
    move-object/from16 v7, p2

    #@4
    invoke-virtual/range {p2 .. p2}, Landroid/view/ViewGroup;->removeAllViews()V

    #@7
    sget v0, Lb/r1;->a:I

    #@9
    invoke-static {v0}, Landroid/content/res/ColorStateList;->valueOf(I)Landroid/content/res/ColorStateList;

    #@c
    move-result-object v8

    #@d
    const-string v0, "valueOf(...)"

    #@f
    invoke-static {v8, v0}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@12
    new-instance v0, Landroid/widget/TextView;

    #@14
    invoke-direct {v0, v6}, Landroid/widget/TextView;-><init>(Landroid/content/Context;)V

    #@17
    const v1, 0x7f0800ed

    #@1a
    invoke-virtual {v0, v1}, Landroid/widget/TextView;->setText(I)V

    #@1d
    const/high16 v1, 0x41a00000    # 20.0f

    #@1f
    invoke-virtual {v0, v1}, Landroid/widget/TextView;->setTextSize(F)V

    #@22
    sget-object v1, Lb/r1;->C:Landroid/graphics/Typeface;

    #@24
    invoke-virtual {v0, v1}, Landroid/widget/TextView;->setTypeface(Landroid/graphics/Typeface;)V

    #@27
    sget v1, Lb/r1;->n:I

    #@29
    invoke-virtual {v0, v1}, Landroid/widget/TextView;->setTextColor(I)V

    #@2c
    const/high16 v9, 0x40800000    # 4.0f

    #@2e
    invoke-virtual {v6, v9}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@31
    move-result v1

    #@32
    const/high16 v10, 0x41000000    # 8.0f

    #@34
    invoke-virtual {v6, v10}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@37
    move-result v2

    #@38
    const/4 v11, 0x0

    #@39
    invoke-virtual {v0, v1, v11, v11, v2}, Landroid/widget/TextView;->setPadding(IIII)V

    #@3c
    invoke-virtual {v7, v0}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@3f
    new-instance v12, Landroid/widget/RadioGroup;

    #@41
    invoke-direct {v12, v6}, Landroid/widget/RadioGroup;-><init>(Landroid/content/Context;)V

    #@44
    sget-object v0, Lb/p1;->h:Lg/a;

    #@46
    invoke-virtual {v0}, Ljava/lang/Object;->getClass()Ljava/lang/Class;

    #@49
    new-instance v13, Le/b;

    #@4b
    invoke-direct {v13, v0}, Le/b;-><init>(Le/e;)V

    #@4e
    :goto_4e
    invoke-virtual {v13}, Le/b;->hasNext()Z

    #@51
    move-result v0

    #@52
    const/4 v1, 0x0

    #@53
    const/high16 v2, 0x41800000    # 16.0f

    #@55
    const-string v3, "prefs"

    #@57
    if-eqz v0, :cond_ae

    #@59
    invoke-virtual {v13}, Le/b;->next()Ljava/lang/Object;

    #@5c
    move-result-object v0

    #@5d
    move-object v4, v0

    #@5e
    check-cast v4, Lb/p1;

    #@60
    new-instance v14, Landroid/widget/RadioButton;

    #@62
    invoke-direct {v14, v6}, Landroid/widget/RadioButton;-><init>(Landroid/content/Context;)V

    #@65
    invoke-static {}, Landroid/view/View;->generateViewId()I

    #@68
    move-result v0

    #@69
    invoke-virtual {v14, v0}, Landroid/view/View;->setId(I)V

    #@6c
    iget v0, v4, Lb/p1;->a:I

    #@6e
    invoke-virtual {v14, v0}, Landroid/widget/TextView;->setText(I)V

    #@71
    invoke-virtual {v14, v2}, Landroid/widget/TextView;->setTextSize(F)V

    #@74
    sget v0, Lb/r1;->n:I

    #@76
    invoke-virtual {v14, v0}, Landroid/widget/TextView;->setTextColor(I)V

    #@79
    invoke-virtual {v14, v8}, Landroid/widget/CompoundButton;->setButtonTintList(Landroid/content/res/ColorStateList;)V

    #@7c
    const/high16 v0, 0x42400000    # 48.0f

    #@7e
    invoke-virtual {v6, v0}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@81
    move-result v0

    #@82
    invoke-virtual {v14, v0}, Landroid/widget/TextView;->setMinHeight(I)V

    #@85
    iget-object v0, v6, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@87
    if-eqz v0, :cond_aa

    #@89
    invoke-virtual {v0}, Lb/y0;->g()Lb/p1;

    #@8c
    move-result-object v0

    #@8d
    if-ne v4, v0, :cond_91

    #@8f
    const/4 v0, 0x1

    #@90
    goto :goto_92

    #@91
    :cond_91
    move v0, v11

    #@92
    :goto_92
    invoke-virtual {v14, v0}, Landroid/widget/CompoundButton;->setChecked(Z)V

    #@95
    new-instance v15, Lb/k0;

    #@97
    const/4 v5, 0x0

    #@98
    move-object v0, v15

    #@99
    move-object v1, v4

    #@9a
    move-object/from16 v2, p0

    #@9c
    move-object/from16 v3, p1

    #@9e
    move-object/from16 v4, p2

    #@a0
    invoke-direct/range {v0 .. v5}, Lb/k0;-><init>(Ljava/lang/Object;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;Landroid/widget/LinearLayout;I)V

    #@a3
    invoke-virtual {v14, v15}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@a6
    invoke-virtual {v12, v14}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@a9
    goto :goto_4e

    #@aa
    :cond_aa
    invoke-static {v3}, Lj/d;->g(Ljava/lang/String;)V

    #@ad
    throw v1

    #@ae
    :cond_ae
    invoke-virtual {v7, v12}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@b1
    new-instance v0, Landroid/view/View;

    #@b3
    invoke-direct {v0, v6}, Landroid/view/View;-><init>(Landroid/content/Context;)V

    #@b6
    sget v4, Lb/r1;->a:I

    #@b8
    const/16 v4, 0x22

    #@ba
    invoke-static {v4}, Lb/r1;->e(I)I

    #@bd
    move-result v4

    #@be
    invoke-virtual {v0, v4}, Landroid/view/View;->setBackgroundColor(I)V

    #@c1
    new-instance v4, Landroid/widget/LinearLayout$LayoutParams;

    #@c3
    const/high16 v5, 0x3f800000    # 1.0f

    #@c5
    invoke-virtual {v6, v5}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@c8
    move-result v8

    #@c9
    const/4 v12, -0x1

    #@ca
    invoke-direct {v4, v12, v8}, Landroid/widget/LinearLayout$LayoutParams;-><init>(II)V

    #@cd
    invoke-virtual {v6, v10}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@d0
    move-result v8

    #@d1
    iput v8, v4, Landroid/widget/LinearLayout$LayoutParams;->topMargin:I

    #@d3
    invoke-virtual {v6, v9}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@d6
    move-result v8

    #@d7
    iput v8, v4, Landroid/widget/LinearLayout$LayoutParams;->bottomMargin:I

    #@d9
    invoke-virtual {v7, v0, v4}, Landroid/view/ViewGroup;->addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V

    #@dc
    new-instance v8, Landroid/widget/LinearLayout;

    #@de
    invoke-direct {v8, v6}, Landroid/widget/LinearLayout;-><init>(Landroid/content/Context;)V

    #@e1
    const/16 v0, 0x10

    #@e3
    invoke-virtual {v8, v0}, Landroid/widget/LinearLayout;->setGravity(I)V

    #@e6
    const/high16 v0, 0x42500000    # 52.0f

    #@e8
    invoke-virtual {v6, v0}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@eb
    move-result v0

    #@ec
    invoke-virtual {v8, v0}, Landroid/view/View;->setMinimumHeight(I)V

    #@ef
    const/4 v0, 0x0

    #@f0
    invoke-static {v6, v2, v0, v0}, Lb/r1;->n(Landroid/content/Context;FFF)Landroid/graphics/drawable/RippleDrawable;

    #@f3
    move-result-object v0

    #@f4
    invoke-virtual {v8, v0}, Landroid/view/View;->setBackground(Landroid/graphics/drawable/Drawable;)V

    #@f7
    new-instance v0, Landroid/widget/TextView;

    #@f9
    invoke-direct {v0, v6}, Landroid/widget/TextView;-><init>(Landroid/content/Context;)V

    #@fc
    const v4, 0x7f080119

    #@ff
    invoke-virtual {v0, v4}, Landroid/widget/TextView;->setText(I)V

    #@102
    invoke-virtual {v0, v2}, Landroid/widget/TextView;->setTextSize(F)V

    #@105
    sget v2, Lb/r1;->n:I

    #@107
    invoke-virtual {v0, v2}, Landroid/widget/TextView;->setTextColor(I)V

    #@10a
    new-instance v2, Landroid/widget/LinearLayout$LayoutParams;

    #@10c
    const/4 v9, -0x2

    #@10d
    invoke-direct {v2, v11, v9, v5}, Landroid/widget/LinearLayout$LayoutParams;-><init>(IIF)V

    #@110
    invoke-virtual {v8, v0, v2}, Landroid/view/ViewGroup;->addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V

    #@113
    new-instance v2, Landroid/widget/Switch;

    #@115
    invoke-direct {v2, v6}, Landroid/widget/Switch;-><init>(Landroid/content/Context;)V

    #@118
    iget-object v0, v6, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@11a
    if-eqz v0, :cond_198

    #@11c
    sget-object v1, Lb/y0;->x:[Lj/f;

    #@11e
    const/16 v3, 0x9

    #@120
    aget-object v1, v1, v3

    #@122
    iget-object v0, v0, Lb/y0;->k:Lb/w0;

    #@124
    invoke-virtual {v0, v1}, Lb/w0;->b(Lj/f;)Ljava/lang/Boolean;

    #@127
    move-result-object v0

    #@128
    invoke-virtual {v0}, Ljava/lang/Boolean;->booleanValue()Z

    #@12b
    move-result v0

    #@12c
    invoke-virtual {v2, v0}, Landroid/widget/Switch;->setChecked(Z)V

    #@12f
    invoke-virtual {v2, v11}, Landroid/view/View;->setClickable(Z)V

    #@132
    new-instance v0, Landroid/content/res/ColorStateList;

    #@134
    const v1, 0x10100a0

    #@137
    filled-new-array {v1}, [I

    #@13a
    move-result-object v3

    #@13b
    new-array v4, v11, [I

    #@13d
    filled-new-array {v3, v4}, [[I

    #@140
    move-result-object v3

    #@141
    sget v4, Lb/r1;->a:I

    #@143
    sget v5, Lb/r1;->p:I

    #@145
    filled-new-array {v4, v5}, [I

    #@148
    move-result-object v4

    #@149
    invoke-direct {v0, v3, v4}, Landroid/content/res/ColorStateList;-><init>([[I[I)V

    #@14c
    invoke-virtual {v2, v0}, Landroid/widget/Switch;->setThumbTintList(Landroid/content/res/ColorStateList;)V

    #@14f
    new-instance v0, Landroid/content/res/ColorStateList;

    #@151
    filled-new-array {v1}, [I

    #@154
    move-result-object v1

    #@155
    new-array v3, v11, [I

    #@157
    filled-new-array {v1, v3}, [[I

    #@15a
    move-result-object v1

    #@15b
    sget v3, Lb/r1;->a:I

    #@15d
    const/high16 v4, 0x3f000000    # 0.5f

    #@15f
    invoke-static {v3, v4}, Lb/r1;->q(IF)I

    #@162
    move-result v3

    #@163
    const/16 v4, 0x33

    #@165
    invoke-static {v4}, Lb/r1;->e(I)I

    #@168
    move-result v4

    #@169
    filled-new-array {v3, v4}, [I

    #@16c
    move-result-object v3

    #@16d
    invoke-direct {v0, v1, v3}, Landroid/content/res/ColorStateList;-><init>([[I[I)V

    #@170
    invoke-virtual {v2, v0}, Landroid/widget/Switch;->setTrackTintList(Landroid/content/res/ColorStateList;)V

    #@173
    invoke-virtual {v8, v2}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@176
    new-instance v10, Lb/k0;

    #@178
    const/4 v5, 0x1

    #@179
    move-object v0, v10

    #@17a
    move-object v1, v2

    #@17b
    move-object/from16 v2, p0

    #@17d
    move-object/from16 v3, p1

    #@17f
    move-object/from16 v4, p2

    #@181
    invoke-direct/range {v0 .. v5}, Lb/k0;-><init>(Ljava/lang/Object;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;Landroid/widget/LinearLayout;I)V

    #@184
    invoke-virtual {v8, v10}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@187
    new-instance v0, Landroid/widget/LinearLayout$LayoutParams;

    #@189
    invoke-direct {v0, v12, v9}, Landroid/widget/LinearLayout$LayoutParams;-><init>(II)V

    #@18c
    const/high16 v1, 0x40c00000    # 6.0f

    #@18e
    invoke-virtual {v6, v1}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@191
    move-result v1

    #@192
    iput v1, v0, Landroid/widget/LinearLayout$LayoutParams;->bottomMargin:I

    #@194
    invoke-virtual {v7, v8, v0}, Landroid/view/ViewGroup;->addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V

    #@197
    return-void

    #@198
    :cond_198
    invoke-static {v3}, Lj/d;->g(Ljava/lang/String;)V

    #@19b
    throw v1
.end method

.method public final m(Lb/z0;)V
    .registers 32

    #@0
    move-object/from16 v9, p0

    #@2
    move-object/from16 v10, p1

    #@4
    const/4 v13, 0x4

    #@5
    const/4 v15, 0x2

    #@6
    const/4 v8, 0x1

    #@7
    const/4 v7, 0x0

    #@8
    const-string v0, "p"

    #@a
    invoke-static {v10, v0}, Lj/d;->e(Ljava/lang/Object;Ljava/lang/String;)V

    #@d
    iget-object v6, v9, Lio/github/xtratter/droidtop/MainActivity;->C:Lb/i1;

    #@f
    if-eqz v6, :cond_58f

    #@11
    invoke-virtual/range {p0 .. p0}, Landroid/content/Context;->getResources()Landroid/content/res/Resources;

    #@14
    move-result-object v0

    #@15
    invoke-virtual {v0}, Landroid/content/res/Resources;->getDisplayMetrics()Landroid/util/DisplayMetrics;

    #@18
    move-result-object v0

    #@19
    iget v5, v0, Landroid/util/DisplayMetrics;->density:F

    #@1b
    new-instance v4, Landroid/widget/LinearLayout;

    #@1d
    invoke-direct {v4, v9}, Landroid/widget/LinearLayout;-><init>(Landroid/content/Context;)V

    #@20
    invoke-virtual {v4, v8}, Landroid/widget/LinearLayout;->setOrientation(I)V

    #@23
    const/high16 v0, 0x41b00000    # 22.0f

    #@25
    mul-float/2addr v0, v5

    #@26
    float-to-int v0, v0

    #@27
    const/high16 v1, 0x41000000    # 8.0f

    #@29
    mul-float/2addr v1, v5

    #@2a
    float-to-int v3, v1

    #@2b
    invoke-virtual {v4, v0, v0, v0, v3}, Landroid/view/View;->setPadding(IIII)V

    #@2e
    new-instance v0, Landroid/widget/LinearLayout;

    #@30
    invoke-direct {v0, v9}, Landroid/widget/LinearLayout;-><init>(Landroid/content/Context;)V

    #@33
    const/16 v1, 0x10

    #@35
    invoke-virtual {v0, v1}, Landroid/widget/LinearLayout;->setGravity(I)V

    #@38
    sget-object v1, Lb/b;->a:Ljava/util/concurrent/ConcurrentHashMap;

    #@3a
    iget-object v1, v10, Lb/z0;->o:Ljava/lang/String;

    #@3c
    if-eqz v1, :cond_47

    #@3e
    sget-object v2, Lb/b;->a:Ljava/util/concurrent/ConcurrentHashMap;

    #@40
    invoke-virtual {v2, v1}, Ljava/util/concurrent/ConcurrentHashMap;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@43
    move-result-object v1

    #@44
    check-cast v1, Landroid/graphics/Bitmap;

    #@46
    goto :goto_48

    #@47
    :cond_47
    const/4 v1, 0x0

    #@48
    :goto_48
    const/high16 v2, 0x41a00000    # 20.0f

    #@4a
    if-eqz v1, :cond_55

    #@4c
    new-instance v11, Landroid/widget/ImageView;

    #@4e
    invoke-direct {v11, v9}, Landroid/widget/ImageView;-><init>(Landroid/content/Context;)V

    #@51
    invoke-virtual {v11, v1}, Landroid/widget/ImageView;->setImageBitmap(Landroid/graphics/Bitmap;)V

    #@54
    goto :goto_9a

    #@55
    :cond_55
    new-instance v11, Landroid/widget/TextView;

    #@57
    invoke-direct {v11, v9}, Landroid/widget/TextView;-><init>(Landroid/content/Context;)V

    #@5a
    iget-object v1, v10, Lb/z0;->n:Ljava/lang/String;

    #@5c
    const/16 v17, 0x2e

    #@5e
    new-array v14, v13, [C

    #@60
    fill-array-data v14, :array_590

    #@63
    invoke-static {v1, v14}, Lo/g;->U(Ljava/lang/String;[C)Ljava/lang/String;

    #@66
    move-result-object v1

    #@67
    invoke-static {v1, v8}, Lo/g;->R(Ljava/lang/String;I)Ljava/lang/String;

    #@6a
    move-result-object v1

    #@6b
    sget-object v14, Ljava/util/Locale;->ROOT:Ljava/util/Locale;

    #@6d
    invoke-virtual {v1, v14}, Ljava/lang/String;->toUpperCase(Ljava/util/Locale;)Ljava/lang/String;

    #@70
    move-result-object v1

    #@71
    const-string v14, "toUpperCase(...)"

    #@73
    invoke-static {v1, v14}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@76
    invoke-virtual {v11, v1}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@79
    const/16 v1, 0x11

    #@7b
    invoke-virtual {v11, v1}, Landroid/widget/TextView;->setGravity(I)V

    #@7e
    invoke-virtual {v11, v2}, Landroid/widget/TextView;->setTextSize(F)V

    #@81
    sget v1, Lb/r1;->a:I

    #@83
    sget-object v1, Lb/r1;->C:Landroid/graphics/Typeface;

    #@85
    invoke-virtual {v11, v1}, Landroid/widget/TextView;->setTypeface(Landroid/graphics/Typeface;)V

    #@88
    sget v1, Lb/r1;->n:I

    #@8a
    invoke-virtual {v11, v1}, Landroid/widget/TextView;->setTextColor(I)V

    #@8d
    invoke-static/range {v17 .. v17}, Lb/r1;->e(I)I

    #@90
    move-result v1

    #@91
    const/16 v14, 0xc

    #@93
    invoke-static {v9, v1, v7, v14}, Lb/r1;->l(Lio/github/xtratter/droidtop/MainActivity;III)Landroid/graphics/drawable/GradientDrawable;

    #@96
    move-result-object v1

    #@97
    invoke-virtual {v11, v1}, Landroid/view/View;->setBackground(Landroid/graphics/drawable/Drawable;)V

    #@9a
    :goto_9a
    new-instance v1, Landroid/widget/LinearLayout$LayoutParams;

    #@9c
    const/high16 v14, 0x42400000    # 48.0f

    #@9e
    mul-float/2addr v14, v5

    #@9f
    float-to-int v14, v14

    #@a0
    invoke-direct {v1, v14, v14}, Landroid/widget/LinearLayout$LayoutParams;-><init>(II)V

    #@a3
    invoke-virtual {v0, v11, v1}, Landroid/view/ViewGroup;->addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V

    #@a6
    new-instance v1, Landroid/widget/LinearLayout;

    #@a8
    invoke-direct {v1, v9}, Landroid/widget/LinearLayout;-><init>(Landroid/content/Context;)V

    #@ab
    invoke-virtual {v1, v8}, Landroid/widget/LinearLayout;->setOrientation(I)V

    #@ae
    const/high16 v11, 0x41600000    # 14.0f

    #@b0
    mul-float/2addr v11, v5

    #@b1
    float-to-int v11, v11

    #@b2
    invoke-virtual {v1, v11, v7, v7, v7}, Landroid/view/View;->setPadding(IIII)V

    #@b5
    new-instance v11, Landroid/widget/TextView;

    #@b7
    invoke-direct {v11, v9}, Landroid/widget/TextView;-><init>(Landroid/content/Context;)V

    #@ba
    iget-object v14, v10, Lb/z0;->n:Ljava/lang/String;

    #@bc
    invoke-virtual {v11, v14}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@bf
    invoke-virtual {v11, v2}, Landroid/widget/TextView;->setTextSize(F)V

    #@c2
    sget-object v2, Lb/r1;->C:Landroid/graphics/Typeface;

    #@c4
    invoke-virtual {v11, v2}, Landroid/widget/TextView;->setTypeface(Landroid/graphics/Typeface;)V

    #@c7
    sget v2, Lb/r1;->n:I

    #@c9
    invoke-virtual {v11, v2}, Landroid/widget/TextView;->setTextColor(I)V

    #@cc
    invoke-virtual {v11, v15}, Landroid/widget/TextView;->setMaxLines(I)V

    #@cf
    sget-object v2, Landroid/text/TextUtils$TruncateAt;->END:Landroid/text/TextUtils$TruncateAt;

    #@d1
    invoke-virtual {v11, v2}, Landroid/widget/TextView;->setEllipsize(Landroid/text/TextUtils$TruncateAt;)V

    #@d4
    invoke-virtual {v1, v11}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@d7
    new-instance v2, Landroid/widget/TextView;

    #@d9
    invoke-direct {v2, v9}, Landroid/widget/TextView;-><init>(Landroid/content/Context;)V

    #@dc
    iget-object v11, v10, Lb/z0;->n:Ljava/lang/String;

    #@de
    iget-object v14, v10, Lb/z0;->m:Ljava/lang/String;

    #@e0
    invoke-virtual {v11, v14}, Ljava/lang/Object;->equals(Ljava/lang/Object;)Z

    #@e3
    move-result v11

    #@e4
    const-string v14, "getString(...)"

    #@e6
    iget-char v13, v10, Lb/z0;->d:C

    #@e8
    iget v12, v10, Lb/z0;->a:I

    #@ea
    if-nez v11, :cond_ef

    #@ec
    iget-object v11, v10, Lb/z0;->m:Ljava/lang/String;

    #@ee
    goto :goto_113

    #@ef
    :cond_ef
    invoke-static {v12}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@f2
    move-result-object v11

    #@f3
    iget-object v8, v10, Lb/z0;->l:Ljava/lang/String;

    #@f5
    invoke-virtual {v8}, Ljava/lang/String;->length()I

    #@f8
    move-result v18

    #@f9
    if-nez v18, :cond_fd

    #@fb
    const-string v8, "?"

    #@fd
    :cond_fd
    invoke-static {v13}, Lb/L;->O(C)I

    #@100
    move-result v7

    #@101
    invoke-virtual {v9, v7}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@104
    move-result-object v7

    #@105
    filled-new-array {v11, v8, v7}, [Ljava/lang/Object;

    #@108
    move-result-object v7

    #@109
    const v8, 0x7f0800dc

    #@10c
    invoke-virtual {v9, v8, v7}, Landroid/content/Context;->getString(I[Ljava/lang/Object;)Ljava/lang/String;

    #@10f
    move-result-object v11

    #@110
    invoke-static {v11, v14}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@113
    :goto_113
    invoke-virtual {v2, v11}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@116
    const/high16 v7, 0x41500000    # 13.0f

    #@118
    invoke-virtual {v2, v7}, Landroid/widget/TextView;->setTextSize(F)V

    #@11b
    sget v8, Lb/r1;->o:I

    #@11d
    invoke-virtual {v2, v8}, Landroid/widget/TextView;->setTextColor(I)V

    #@120
    invoke-virtual {v2, v15}, Landroid/widget/TextView;->setMaxLines(I)V

    #@123
    sget-object v8, Landroid/text/TextUtils$TruncateAt;->MIDDLE:Landroid/text/TextUtils$TruncateAt;

    #@125
    invoke-virtual {v2, v8}, Landroid/widget/TextView;->setEllipsize(Landroid/text/TextUtils$TruncateAt;)V

    #@128
    invoke-virtual {v1, v2}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@12b
    new-instance v2, Landroid/widget/LinearLayout$LayoutParams;

    #@12d
    const/4 v8, -0x2

    #@12e
    const/high16 v11, 0x3f800000    # 1.0f

    #@130
    const/4 v7, 0x0

    #@131
    invoke-direct {v2, v7, v8, v11}, Landroid/widget/LinearLayout$LayoutParams;-><init>(IIF)V

    #@134
    invoke-virtual {v0, v1, v2}, Landroid/view/ViewGroup;->addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V

    #@137
    invoke-virtual {v4, v0}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@13a
    invoke-static/range {p0 .. p0}, Lb/L;->I(Lio/github/xtratter/droidtop/MainActivity;)Landroid/widget/TextView;

    #@13d
    move-result-object v7

    #@13e
    invoke-static/range {p0 .. p0}, Lb/L;->I(Lio/github/xtratter/droidtop/MainActivity;)Landroid/widget/TextView;

    #@141
    move-result-object v2

    #@142
    invoke-static/range {p0 .. p0}, Lb/L;->I(Lio/github/xtratter/droidtop/MainActivity;)Landroid/widget/TextView;

    #@145
    move-result-object v1

    #@146
    invoke-static/range {p0 .. p0}, Lb/L;->I(Lio/github/xtratter/droidtop/MainActivity;)Landroid/widget/TextView;

    #@149
    move-result-object v0

    #@14a
    move-object/from16 v20, v0

    #@14c
    move-object v0, v7

    #@14d
    move-object/from16 v21, v1

    #@14f
    move-object v1, v2

    #@150
    move-object v11, v2

    #@151
    move-object/from16 v2, v21

    #@153
    move/from16 v22, v3

    #@155
    move-object/from16 v3, v20

    #@157
    move-object/from16 v23, v4

    #@159
    move-object/from16 v4, p1

    #@15b
    move v8, v5

    #@15c
    move-object v5, v6

    #@15d
    invoke-static/range {v0 .. v5}, Lb/L;->A(Landroid/widget/TextView;Landroid/widget/TextView;Landroid/widget/TextView;Landroid/widget/TextView;Lb/z0;Lb/i1;)V

    #@160
    new-instance v0, Landroid/widget/LinearLayout;

    #@162
    invoke-direct {v0, v9}, Landroid/widget/LinearLayout;-><init>(Landroid/content/Context;)V

    #@165
    const/4 v1, 0x1

    #@166
    invoke-virtual {v0, v1}, Landroid/widget/LinearLayout;->setOrientation(I)V

    #@169
    const/high16 v1, 0x41900000    # 18.0f

    #@16b
    mul-float v5, v1, v8

    #@16d
    float-to-int v2, v5

    #@16e
    const/high16 v3, 0x40c00000    # 6.0f

    #@170
    mul-float/2addr v3, v8

    #@171
    float-to-int v5, v3

    #@172
    const/4 v3, 0x0

    #@173
    invoke-virtual {v0, v3, v2, v3, v5}, Landroid/view/View;->setPadding(IIII)V

    #@176
    const v2, 0x7f0800f8

    #@179
    invoke-static {v9, v8, v2, v7}, Lb/L;->H(Lio/github/xtratter/droidtop/MainActivity;FILandroid/widget/TextView;)Landroid/widget/LinearLayout;

    #@17c
    move-result-object v2

    #@17d
    const v4, 0x7f0800f9

    #@180
    invoke-static {v9, v8, v4, v11}, Lb/L;->H(Lio/github/xtratter/droidtop/MainActivity;FILandroid/widget/TextView;)Landroid/widget/LinearLayout;

    #@183
    move-result-object v4

    #@184
    new-array v1, v15, [Landroid/view/View;

    #@186
    aput-object v2, v1, v3

    #@188
    const/4 v2, 0x1

    #@189
    aput-object v4, v1, v2

    #@18b
    invoke-static {v9, v8, v1}, Lb/L;->D(Lio/github/xtratter/droidtop/MainActivity;F[Landroid/view/View;)Landroid/widget/LinearLayout;

    #@18e
    move-result-object v1

    #@18f
    invoke-virtual {v0, v1}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@192
    const v1, 0x7f0800fc

    #@195
    move-object/from16 v4, v21

    #@197
    invoke-static {v9, v8, v1, v4}, Lb/L;->H(Lio/github/xtratter/droidtop/MainActivity;FILandroid/widget/TextView;)Landroid/widget/LinearLayout;

    #@19a
    move-result-object v1

    #@19b
    const/4 v3, 0x0

    #@19c
    const/high16 v2, 0x41900000    # 18.0f

    #@19e
    invoke-static {v9, v2, v3, v3}, Lb/r1;->n(Landroid/content/Context;FFF)Landroid/graphics/drawable/RippleDrawable;

    #@1a1
    move-result-object v2

    #@1a2
    invoke-virtual {v1, v2}, Landroid/view/View;->setForeground(Landroid/graphics/drawable/Drawable;)V

    #@1a5
    new-instance v2, Lb/p;

    #@1a7
    invoke-direct {v2, v9, v10}, Lb/p;-><init>(Lio/github/xtratter/droidtop/MainActivity;Lb/z0;)V

    #@1aa
    invoke-virtual {v1, v2}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@1ad
    const v2, 0x7f0800fd

    #@1b0
    move/from16 v21, v5

    #@1b2
    move-object/from16 v5, v20

    #@1b4
    invoke-static {v9, v8, v2, v5}, Lb/L;->H(Lio/github/xtratter/droidtop/MainActivity;FILandroid/widget/TextView;)Landroid/widget/LinearLayout;

    #@1b7
    move-result-object v2

    #@1b8
    new-array v3, v15, [Landroid/view/View;

    #@1ba
    const/16 v18, 0x0

    #@1bc
    aput-object v1, v3, v18

    #@1be
    const/4 v1, 0x1

    #@1bf
    aput-object v2, v3, v1

    #@1c1
    invoke-static {v9, v8, v3}, Lb/L;->D(Lio/github/xtratter/droidtop/MainActivity;F[Landroid/view/View;)Landroid/widget/LinearLayout;

    #@1c4
    move-result-object v1

    #@1c5
    new-instance v2, Landroid/widget/LinearLayout$LayoutParams;

    #@1c7
    const/4 v3, -0x1

    #@1c8
    const/4 v15, -0x2

    #@1c9
    invoke-direct {v2, v3, v15}, Landroid/widget/LinearLayout$LayoutParams;-><init>(II)V

    #@1cc
    move/from16 v15, v22

    #@1ce
    iput v15, v2, Landroid/widget/LinearLayout$LayoutParams;->topMargin:I

    #@1d0
    invoke-virtual {v0, v1, v2}, Landroid/view/ViewGroup;->addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V

    #@1d3
    move-object/from16 v2, v23

    #@1d5
    invoke-virtual {v2, v0}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@1d8
    new-instance v0, Lb/j;

    #@1da
    const v1, 0x7f080032

    #@1dd
    invoke-virtual {v9, v1}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@1e0
    move-result-object v1

    #@1e1
    invoke-static {v1, v14}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@1e4
    invoke-direct {v0, v9, v1}, Lb/j;-><init>(Lio/github/xtratter/droidtop/MainActivity;Ljava/lang/String;)V

    #@1e7
    invoke-virtual {v0}, Lb/j;->getChart()Lb/i;

    #@1ea
    move-result-object v1

    #@1eb
    const/4 v3, 0x1

    #@1ec
    iput-boolean v3, v1, Lb/i;->f:Z

    #@1ee
    invoke-virtual {v0}, Lb/j;->getChart()Lb/i;

    #@1f1
    move-result-object v1

    #@1f2
    const/high16 v3, 0x40a00000    # 5.0f

    #@1f4
    iput v3, v1, Lb/i;->e:F

    #@1f6
    new-instance v1, Lb/j;

    #@1f8
    const v3, 0x7f080033

    #@1fb
    invoke-virtual {v9, v3}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@1fe
    move-result-object v3

    #@1ff
    invoke-static {v3, v14}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@202
    invoke-direct {v1, v9, v3}, Lb/j;-><init>(Lio/github/xtratter/droidtop/MainActivity;Ljava/lang/String;)V

    #@205
    invoke-virtual {v1}, Lb/j;->getChart()Lb/i;

    #@208
    move-result-object v3

    #@209
    move-object/from16 v23, v4

    #@20b
    const/4 v4, 0x1

    #@20c
    iput-boolean v4, v3, Lb/i;->f:Z

    #@20e
    invoke-virtual {v1}, Lb/j;->getChart()Lb/i;

    #@211
    move-result-object v3

    #@212
    const/high16 v4, 0x3f800000    # 1.0f

    #@214
    iput v4, v3, Lb/i;->e:F

    #@216
    invoke-virtual {v1}, Lb/j;->getChart()Lb/i;

    #@219
    move-result-object v3

    #@21a
    sget v4, Lb/r1;->c:I

    #@21c
    iput v4, v3, Lb/i;->g:I

    #@21e
    invoke-virtual {v1}, Lb/j;->getChart()Lb/i;

    #@221
    move-result-object v3

    #@222
    new-instance v4, Lb/f;

    #@224
    move-object/from16 v16, v5

    #@226
    const/4 v5, 0x7

    #@227
    invoke-direct {v4, v9, v5}, Lb/f;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@22a
    invoke-virtual {v3}, Ljava/lang/Object;->getClass()Ljava/lang/Class;

    #@22d
    iput-object v4, v3, Lb/i;->h:Li/l;

    #@22f
    invoke-static {v10, v0, v1}, Lb/L;->z(Lb/z0;Lb/j;Lb/j;)V

    #@232
    new-instance v3, Landroid/widget/LinearLayout$LayoutParams;

    #@234
    const/4 v4, -0x2

    #@235
    const/4 v5, -0x1

    #@236
    invoke-direct {v3, v5, v4}, Landroid/widget/LinearLayout$LayoutParams;-><init>(II)V

    #@239
    iput v15, v3, Landroid/widget/LinearLayout$LayoutParams;->topMargin:I

    #@23b
    invoke-virtual {v2, v0, v3}, Landroid/view/ViewGroup;->addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V

    #@23e
    invoke-virtual {v2, v1}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@241
    new-instance v15, Lj/l;

    #@243
    const/4 v3, 0x0

    #@244
    invoke-direct {v15, v3}, Lj/l;-><init>(I)V

    #@247
    new-instance v4, Lb/F0;

    #@249
    invoke-direct {v4}, Ljava/lang/Object;-><init>()V

    #@24c
    iput-object v4, v15, Lj/l;->b:Ljava/lang/Object;

    #@24e
    new-instance v5, Lb/M0;

    #@250
    invoke-direct {v5, v10, v15, v0, v1}, Lb/M0;-><init>(Lb/z0;Lj/l;Lb/j;Lb/j;)V

    #@253
    new-instance v4, Lj/l;

    #@255
    invoke-direct {v4, v3}, Lj/l;-><init>(I)V

    #@258
    iget-object v3, v6, Lb/i1;->k:Ljava/util/ArrayList;

    #@25a
    invoke-virtual {v3}, Ljava/util/ArrayList;->iterator()Ljava/util/Iterator;

    #@25d
    move-result-object v0

    #@25e
    :goto_25e
    invoke-interface {v0}, Ljava/util/Iterator;->hasNext()Z

    #@261
    move-result v1

    #@262
    if-eqz v1, :cond_27b

    #@264
    invoke-interface {v0}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@267
    move-result-object v1

    #@268
    move-object/from16 v22, v0

    #@26a
    move-object v0, v1

    #@26b
    check-cast v0, Lb/z0;

    #@26d
    iget v0, v0, Lb/z0;->a:I

    #@26f
    move-object/from16 v24, v1

    #@271
    iget v1, v10, Lb/z0;->b:I

    #@273
    if-ne v0, v1, :cond_278

    #@275
    if-eq v1, v12, :cond_278

    #@277
    goto :goto_27d

    #@278
    :cond_278
    move-object/from16 v0, v22

    #@27a
    goto :goto_25e

    #@27b
    :cond_27b
    const/16 v24, 0x0

    #@27d
    :goto_27d
    move-object/from16 v22, v24

    #@27f
    check-cast v22, Lb/z0;

    #@281
    if-eqz v22, :cond_2ad

    #@283
    const v0, 0x7f080042

    #@286
    invoke-virtual {v9, v0}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@289
    move-result-object v0

    #@28a
    invoke-static {v0, v14}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@28d
    invoke-static {v2, v9, v8, v0}, Lb/L;->F(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;FLjava/lang/String;)V

    #@290
    const/16 v24, 0x1

    #@292
    move-object v0, v2

    #@293
    move-object/from16 v1, p0

    #@295
    move-object/from16 v25, v2

    #@297
    move v2, v8

    #@298
    move-object/from16 v20, v3

    #@29a
    move-object v3, v4

    #@29b
    move-object/from16 v26, v4

    #@29d
    move-object/from16 v4, v22

    #@29f
    move-object/from16 v22, v5

    #@2a1
    move/from16 v29, v21

    #@2a3
    move/from16 v21, v13

    #@2a5
    move/from16 v13, v29

    #@2a7
    move/from16 v5, v24

    #@2a9
    invoke-static/range {v0 .. v5}, Lb/L;->C(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;FLj/l;Lb/z0;Z)V

    #@2ac
    goto :goto_2bb

    #@2ad
    :cond_2ad
    move-object/from16 v25, v2

    #@2af
    move-object/from16 v20, v3

    #@2b1
    move-object/from16 v26, v4

    #@2b3
    move-object/from16 v22, v5

    #@2b5
    move/from16 v29, v21

    #@2b7
    move/from16 v21, v13

    #@2b9
    move/from16 v13, v29

    #@2bb
    :goto_2bb
    new-instance v0, Ljava/util/ArrayList;

    #@2bd
    invoke-direct {v0}, Ljava/util/ArrayList;-><init>()V

    #@2c0
    invoke-virtual/range {v20 .. v20}, Ljava/util/ArrayList;->iterator()Ljava/util/Iterator;

    #@2c3
    move-result-object v1

    #@2c4
    :cond_2c4
    :goto_2c4
    invoke-interface {v1}, Ljava/util/Iterator;->hasNext()Z

    #@2c7
    move-result v2

    #@2c8
    if-eqz v2, :cond_2dd

    #@2ca
    invoke-interface {v1}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@2cd
    move-result-object v2

    #@2ce
    move-object v3, v2

    #@2cf
    check-cast v3, Lb/z0;

    #@2d1
    iget v4, v3, Lb/z0;->b:I

    #@2d3
    if-ne v4, v12, :cond_2c4

    #@2d5
    iget v3, v3, Lb/z0;->a:I

    #@2d7
    if-eq v3, v12, :cond_2c4

    #@2d9
    invoke-virtual {v0, v2}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z

    #@2dc
    goto :goto_2c4

    #@2dd
    :cond_2dd
    new-instance v1, Lb/z;

    #@2df
    const/4 v2, 0x6

    #@2e0
    invoke-direct {v1, v2}, Lb/z;-><init>(I)V

    #@2e3
    invoke-static {v0, v1}, Le/g;->y(Ljava/util/List;Ljava/util/Comparator;)Ljava/util/List;

    #@2e6
    move-result-object v5

    #@2e7
    invoke-interface {v5}, Ljava/util/Collection;->isEmpty()Z

    #@2ea
    move-result v0

    #@2eb
    const/high16 v20, 0x40800000    # 4.0f

    #@2ed
    if-nez v0, :cond_378

    #@2ef
    invoke-interface {v5}, Ljava/util/List;->size()I

    #@2f2
    move-result v0

    #@2f3
    invoke-static {v0}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@2f6
    move-result-object v0

    #@2f7
    filled-new-array {v0}, [Ljava/lang/Object;

    #@2fa
    move-result-object v0

    #@2fb
    const v1, 0x7f08003c

    #@2fe
    invoke-virtual {v9, v1, v0}, Landroid/content/Context;->getString(I[Ljava/lang/Object;)Ljava/lang/String;

    #@301
    move-result-object v0

    #@302
    invoke-static {v0, v14}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@305
    move-object/from16 v14, v25

    #@307
    invoke-static {v14, v9, v8, v0}, Lb/L;->F(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;FLjava/lang/String;)V

    #@30a
    const/16 v4, 0x1e

    #@30c
    invoke-static {v5, v4}, Le/g;->z(Ljava/util/List;I)Ljava/util/List;

    #@30f
    move-result-object v0

    #@310
    invoke-interface {v0}, Ljava/lang/Iterable;->iterator()Ljava/util/Iterator;

    #@313
    move-result-object v24

    #@314
    :goto_314
    invoke-interface/range {v24 .. v24}, Ljava/util/Iterator;->hasNext()Z

    #@317
    move-result v0

    #@318
    if-eqz v0, :cond_33c

    #@31a
    invoke-interface/range {v24 .. v24}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@31d
    move-result-object v0

    #@31e
    move-object/from16 v25, v0

    #@320
    check-cast v25, Lb/z0;

    #@322
    const/16 v27, 0x0

    #@324
    move-object v0, v14

    #@325
    move-object/from16 v1, p0

    #@327
    move v2, v8

    #@328
    move-object/from16 v3, v26

    #@32a
    move/from16 v28, v12

    #@32c
    move v12, v4

    #@32d
    move-object/from16 v4, v25

    #@32f
    move-object/from16 v25, v5

    #@331
    move/from16 v5, v27

    #@333
    invoke-static/range {v0 .. v5}, Lb/L;->C(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;FLj/l;Lb/z0;Z)V

    #@336
    move v4, v12

    #@337
    move-object/from16 v5, v25

    #@339
    move/from16 v12, v28

    #@33b
    goto :goto_314

    #@33c
    :cond_33c
    move-object/from16 v25, v5

    #@33e
    move/from16 v28, v12

    #@340
    move v12, v4

    #@341
    invoke-interface/range {v25 .. v25}, Ljava/util/List;->size()I

    #@344
    move-result v0

    #@345
    if-le v0, v12, :cond_37c

    #@347
    new-instance v0, Landroid/widget/TextView;

    #@349
    invoke-direct {v0, v9}, Landroid/widget/TextView;-><init>(Landroid/content/Context;)V

    #@34c
    invoke-interface/range {v25 .. v25}, Ljava/util/List;->size()I

    #@34f
    move-result v1

    #@350
    sub-int/2addr v1, v12

    #@351
    invoke-static {v1}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@354
    move-result-object v1

    #@355
    filled-new-array {v1}, [Ljava/lang/Object;

    #@358
    move-result-object v1

    #@359
    const v2, 0x7f080041

    #@35c
    invoke-virtual {v9, v2, v1}, Landroid/content/Context;->getString(I[Ljava/lang/Object;)Ljava/lang/String;

    #@35f
    move-result-object v1

    #@360
    invoke-virtual {v0, v1}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@363
    const/high16 v1, 0x41400000    # 12.0f

    #@365
    invoke-virtual {v0, v1}, Landroid/widget/TextView;->setTextSize(F)V

    #@368
    sget v1, Lb/r1;->p:I

    #@36a
    invoke-virtual {v0, v1}, Landroid/widget/TextView;->setTextColor(I)V

    #@36d
    mul-float v5, v20, v8

    #@36f
    float-to-int v1, v5

    #@370
    const/4 v2, 0x0

    #@371
    invoke-virtual {v0, v1, v13, v2, v2}, Landroid/widget/TextView;->setPadding(IIII)V

    #@374
    invoke-virtual {v14, v0}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@377
    goto :goto_37c

    #@378
    :cond_378
    move/from16 v28, v12

    #@37a
    move-object/from16 v14, v25

    #@37c
    :cond_37c
    :goto_37c
    new-instance v12, Landroid/widget/TextView;

    #@37e
    invoke-direct {v12, v9}, Landroid/widget/TextView;-><init>(Landroid/content/Context;)V

    #@381
    const/high16 v0, 0x41500000    # 13.0f

    #@383
    invoke-virtual {v12, v0}, Landroid/widget/TextView;->setTextSize(F)V

    #@386
    sget v0, Lb/r1;->a:I

    #@388
    sget v0, Lb/r1;->o:I

    #@38a
    invoke-virtual {v12, v0}, Landroid/widget/TextView;->setTextColor(I)V

    #@38d
    const v0, 0x3f99999a    # 1.2f

    #@390
    const/4 v1, 0x0

    #@391
    invoke-virtual {v12, v1, v0}, Landroid/widget/TextView;->setLineSpacing(FF)V

    #@394
    const/4 v0, 0x1

    #@395
    invoke-virtual {v12, v0}, Landroid/widget/TextView;->setTextIsSelectable(Z)V

    #@398
    invoke-static {v9, v10, v6}, Lb/L;->b(Lio/github/xtratter/droidtop/MainActivity;Lb/z0;Lb/i1;)Ljava/lang/String;

    #@39b
    move-result-object v0

    #@39c
    invoke-virtual {v12, v0}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@39f
    mul-float v0, v20, v8

    #@3a1
    float-to-int v0, v0

    #@3a2
    const/high16 v1, 0x41200000    # 10.0f

    #@3a4
    mul-float/2addr v1, v8

    #@3a5
    float-to-int v1, v1

    #@3a6
    invoke-virtual {v12, v0, v1, v0, v1}, Landroid/widget/TextView;->setPadding(IIII)V

    #@3a9
    invoke-virtual {v14, v12}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@3ac
    new-instance v13, Lj/l;

    #@3ae
    const/4 v5, 0x0

    #@3af
    invoke-direct {v13, v5}, Lj/l;-><init>(I)V

    #@3b2
    const-string v0, ""

    #@3b4
    iput-object v0, v13, Lj/l;->b:Ljava/lang/Object;

    #@3b6
    new-instance v4, Lb/G0;

    #@3b8
    move-object v0, v4

    #@3b9
    move-object/from16 v1, p0

    #@3bb
    move-object v2, v13

    #@3bc
    move-object v3, v12

    #@3bd
    move-object/from16 v18, v13

    #@3bf
    move-object v13, v4

    #@3c0
    move-object v4, v7

    #@3c1
    move v7, v5

    #@3c2
    move-object v5, v11

    #@3c3
    move-object v11, v6

    #@3c4
    move-object/from16 v6, v23

    #@3c6
    move-object/from16 v19, v11

    #@3c8
    move v11, v7

    #@3c9
    move-object/from16 v7, v16

    #@3cb
    invoke-direct/range {v0 .. v7}, Lb/G0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Lj/l;Landroid/widget/TextView;Landroid/widget/TextView;Landroid/widget/TextView;Landroid/widget/TextView;Landroid/widget/TextView;)V

    #@3ce
    iput-object v13, v15, Lj/l;->b:Ljava/lang/Object;

    #@3d0
    new-instance v0, Landroid/app/AlertDialog$Builder;

    #@3d2
    invoke-direct {v0, v9}, Landroid/app/AlertDialog$Builder;-><init>(Landroid/content/Context;)V

    #@3d5
    new-instance v1, Landroid/widget/ScrollView;

    #@3d7
    invoke-direct {v1, v9}, Landroid/widget/ScrollView;-><init>(Landroid/content/Context;)V

    #@3da
    invoke-virtual {v1, v14}, Landroid/widget/ScrollView;->addView(Landroid/view/View;)V

    #@3dd
    invoke-virtual {v0, v1}, Landroid/app/AlertDialog$Builder;->setView(Landroid/view/View;)Landroid/app/AlertDialog$Builder;

    #@3e0
    move-result-object v0

    #@3e1
    const v1, 0x7f080036

    #@3e4
    const/4 v2, 0x0

    #@3e5
    invoke-virtual {v0, v1, v2}, Landroid/app/AlertDialog$Builder;->setNegativeButton(ILandroid/content/DialogInterface$OnClickListener;)Landroid/app/AlertDialog$Builder;

    #@3e8
    move-result-object v0

    #@3e9
    invoke-virtual {v0}, Landroid/app/AlertDialog$Builder;->create()Landroid/app/AlertDialog;

    #@3ec
    move-result-object v13

    #@3ed
    move-object/from16 v0, v26

    #@3ef
    iput-object v13, v0, Lj/l;->b:Ljava/lang/Object;

    #@3f1
    sget-object v0, Lb/W0;->a:Landroid/content/Context;

    #@3f3
    invoke-static/range {v22 .. v22}, Lb/W0;->a(Lb/T0;)V

    #@3f6
    new-instance v0, Lb/M;

    #@3f8
    move-object/from16 v1, v22

    #@3fa
    const/4 v15, 0x1

    #@3fb
    invoke-direct {v0, v1, v15}, Lb/M;-><init>(Lb/T0;I)V

    #@3fe
    invoke-virtual {v13, v0}, Landroid/app/Dialog;->setOnDismissListener(Landroid/content/DialogInterface$OnDismissListener;)V

    #@401
    iget-object v0, v9, Lio/github/xtratter/droidtop/MainActivity;->p:Ljava/lang/Object;

    #@403
    invoke-static/range {v28 .. v28}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@406
    move-result-object v1

    #@407
    invoke-interface {v0, v1}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@40a
    move-result-object v0

    #@40b
    check-cast v0, Lb/P0;

    #@40d
    if-eqz v0, :cond_418

    #@40f
    iget-object v1, v0, Lb/P0;->c:[Z

    #@411
    if-eqz v1, :cond_418

    #@413
    iget v1, v0, Lb/P0;->d:I

    #@415
    if-lez v1, :cond_418

    #@417
    move-object v2, v0

    #@418
    :cond_418
    if-eqz v2, :cond_43e

    #@41a
    iget-boolean v0, v2, Lb/P0;->f:Z

    #@41c
    if-eqz v0, :cond_423

    #@41e
    const v0, 0x7f08000e

    #@421
    :goto_421
    move v4, v0

    #@422
    goto :goto_427

    #@423
    :cond_423
    const v0, 0x7f08000b

    #@426
    goto :goto_421

    #@427
    :goto_427
    new-instance v7, Lb/H0;

    #@429
    invoke-direct {v7, v9, v10, v11}, Lb/H0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Lb/z0;I)V

    #@42c
    const/4 v6, 0x0

    #@42d
    const/16 v11, 0x60

    #@42f
    const/4 v5, 0x0

    #@430
    move-object v0, v14

    #@431
    move-object/from16 v1, p0

    #@433
    move-object v2, v13

    #@434
    move v3, v8

    #@435
    move-object/from16 v16, v12

    #@437
    move v12, v15

    #@438
    move v15, v8

    #@439
    move v8, v11

    #@43a
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@43d
    goto :goto_442

    #@43e
    :cond_43e
    move-object/from16 v16, v12

    #@440
    move v12, v15

    #@441
    move v15, v8

    #@442
    :goto_442
    new-instance v7, Lb/H0;

    #@444
    invoke-direct {v7, v9, v10, v12}, Lb/H0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Lb/z0;I)V

    #@447
    const v4, 0x7f080016

    #@44a
    const/16 v8, 0x20

    #@44c
    const/4 v5, 0x0

    #@44d
    const/4 v6, 0x1

    #@44e
    move-object v0, v14

    #@44f
    move-object/from16 v1, p0

    #@451
    move-object v2, v13

    #@452
    move v3, v15

    #@453
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@456
    new-instance v7, Lb/H0;

    #@458
    const/4 v0, 0x2

    #@459
    invoke-direct {v7, v9, v10, v0}, Lb/H0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Lb/z0;I)V

    #@45c
    const v4, 0x7f08000f

    #@45f
    move-object v0, v14

    #@460
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@463
    new-instance v7, Lb/E;

    #@465
    move-object/from16 v11, v16

    #@467
    const/4 v0, 0x3

    #@468
    invoke-direct {v7, v10, v9, v11, v0}, Lb/E;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Object;I)V

    #@46b
    const v4, 0x7f08000d

    #@46e
    move-object v0, v14

    #@46f
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@472
    sget-object v0, Lio/github/xtratter/droidtop/RecordService;->k:Lb/Q;

    #@474
    if-nez v0, :cond_492

    #@476
    invoke-virtual/range {v19 .. v19}, Lb/i1;->a()Z

    #@479
    move-result v0

    #@47a
    if-eqz v0, :cond_4c0

    #@47c
    new-instance v7, Lb/H0;

    #@47e
    const/4 v0, 0x3

    #@47f
    invoke-direct {v7, v9, v10, v0}, Lb/H0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Lb/z0;I)V

    #@482
    const v4, 0x7f080012

    #@485
    const/16 v8, 0x60

    #@487
    const/4 v5, 0x0

    #@488
    const/4 v6, 0x0

    #@489
    move-object v0, v14

    #@48a
    move-object/from16 v1, p0

    #@48c
    move-object v2, v13

    #@48d
    move v3, v15

    #@48e
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@491
    goto :goto_4c0

    #@492
    :cond_492
    iget-object v1, v0, Lb/Q;->a:Ljava/lang/Object;

    #@494
    check-cast v1, Ljava/lang/String;

    #@496
    if-eqz v1, :cond_49f

    #@498
    iget-object v0, v10, Lb/z0;->o:Ljava/lang/String;

    #@49a
    invoke-static {v0, v1}, Lj/d;->a(Ljava/lang/Object;Ljava/lang/Object;)Z

    #@49d
    move-result v0

    #@49e
    goto :goto_4a9

    #@49f
    :cond_49f
    iget-object v1, v10, Lb/z0;->m:Ljava/lang/String;

    #@4a1
    iget-object v0, v0, Lb/Q;->b:Ljava/lang/Object;

    #@4a3
    check-cast v0, Ljava/lang/String;

    #@4a5
    invoke-static {v1, v0}, Lj/d;->a(Ljava/lang/Object;Ljava/lang/Object;)Z

    #@4a8
    move-result v0

    #@4a9
    :goto_4a9
    if-eqz v0, :cond_4c0

    #@4ab
    new-instance v7, Lb/f;

    #@4ad
    const/4 v0, 0x6

    #@4ae
    invoke-direct {v7, v9, v0}, Lb/f;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@4b1
    const v4, 0x7f080013

    #@4b4
    const/16 v8, 0x40

    #@4b6
    const/4 v5, 0x1

    #@4b7
    const/4 v6, 0x0

    #@4b8
    move-object v0, v14

    #@4b9
    move-object/from16 v1, p0

    #@4bb
    move-object v2, v13

    #@4bc
    move v3, v15

    #@4bd
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@4c0
    :cond_4c0
    :goto_4c0
    new-instance v7, Lb/H0;

    #@4c2
    const/4 v0, 0x4

    #@4c3
    invoke-direct {v7, v9, v10, v0}, Lb/H0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Lb/z0;I)V

    #@4c6
    const v4, 0x7f080015

    #@4c9
    const/16 v8, 0x60

    #@4cb
    const/4 v5, 0x0

    #@4cc
    const/4 v6, 0x0

    #@4cd
    move-object v0, v14

    #@4ce
    move-object/from16 v1, p0

    #@4d0
    move-object v2, v13

    #@4d1
    move v3, v15

    #@4d2
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@4d5
    new-instance v7, Lb/H0;

    #@4d7
    const/4 v0, 0x5

    #@4d8
    invoke-direct {v7, v9, v10, v0}, Lb/H0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Lb/z0;I)V

    #@4db
    const v4, 0x7f080011

    #@4de
    const/16 v8, 0x40

    #@4e0
    const/4 v5, 0x1

    #@4e1
    move-object v0, v14

    #@4e2
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@4e5
    const/16 v0, 0x54

    #@4e7
    move/from16 v1, v21

    #@4e9
    if-ne v1, v0, :cond_501

    #@4eb
    new-instance v7, Lb/H0;

    #@4ed
    const/4 v0, 0x6

    #@4ee
    invoke-direct {v7, v9, v10, v0}, Lb/H0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Lb/z0;I)V

    #@4f1
    const v4, 0x7f08000c

    #@4f4
    const/16 v8, 0x60

    #@4f6
    const/4 v5, 0x0

    #@4f7
    const/4 v6, 0x0

    #@4f8
    move-object v0, v14

    #@4f9
    move-object/from16 v1, p0

    #@4fb
    move-object v2, v13

    #@4fc
    move v3, v15

    #@4fd
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@500
    goto :goto_516

    #@501
    :cond_501
    new-instance v7, Lb/H0;

    #@503
    const/4 v0, 0x7

    #@504
    invoke-direct {v7, v9, v10, v0}, Lb/H0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Lb/z0;I)V

    #@507
    const v4, 0x7f080014

    #@50a
    const/16 v8, 0x60

    #@50c
    const/4 v5, 0x0

    #@50d
    const/4 v6, 0x0

    #@50e
    move-object v0, v14

    #@50f
    move-object/from16 v1, p0

    #@511
    move-object v2, v13

    #@512
    move v3, v15

    #@513
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@516
    :goto_516
    iget-object v8, v10, Lb/z0;->o:Ljava/lang/String;

    #@518
    if-eqz v8, :cond_54c

    #@51a
    invoke-virtual/range {v19 .. v19}, Lb/i1;->a()Z

    #@51d
    move-result v0

    #@51e
    if-eqz v0, :cond_537

    #@520
    new-instance v7, Lb/J0;

    #@522
    invoke-direct {v7, v9, v8, v10, v12}, Lb/J0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Ljava/lang/String;Lb/z0;I)V

    #@525
    const v4, 0x7f080010

    #@528
    const/16 v10, 0x40

    #@52a
    const/4 v5, 0x1

    #@52b
    const/4 v6, 0x0

    #@52c
    move-object v0, v14

    #@52d
    move-object/from16 v1, p0

    #@52f
    move-object v2, v13

    #@530
    move v3, v15

    #@531
    move-object v12, v8

    #@532
    move v8, v10

    #@533
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@536
    goto :goto_538

    #@537
    :cond_537
    move-object v12, v8

    #@538
    :goto_538
    new-instance v7, Lb/K0;

    #@53a
    invoke-direct {v7, v9, v12}, Lb/K0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Ljava/lang/String;)V

    #@53d
    const v4, 0x7f08000a

    #@540
    const/16 v8, 0x60

    #@542
    const/4 v5, 0x0

    #@543
    const/4 v6, 0x0

    #@544
    move-object v0, v14

    #@545
    move-object/from16 v1, p0

    #@547
    move-object v2, v13

    #@548
    move v3, v15

    #@549
    invoke-static/range {v0 .. v8}, Lb/L;->w(Landroid/widget/LinearLayout;Lio/github/xtratter/droidtop/MainActivity;Landroid/app/AlertDialog;FIZZLi/a;I)V

    #@54c
    :cond_54c
    invoke-virtual {v13}, Landroid/app/Dialog;->show()V

    #@54f
    invoke-static {v13}, Lb/r1;->d(Landroid/app/AlertDialog;)V

    #@552
    new-instance v0, Ljava/lang/StringBuilder;

    #@554
    const-string v1, "/proc/"

    #@556
    invoke-direct {v0, v1}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    #@559
    move/from16 v1, v28

    #@55b
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    #@55e
    invoke-virtual {v0}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@561
    move-result-object v0

    #@562
    new-instance v1, Ljava/lang/StringBuilder;

    #@564
    const-string v2, "tr \'\\000\' \' \' < "

    #@566
    invoke-direct {v1, v2}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    #@569
    invoke-virtual {v1, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@56c
    const-string v2, "/cmdline; echo; echo @; grep -E \'^(Uid|VmHWM|VmSwap):\' "

    #@56e
    invoke-virtual {v1, v2}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@571
    invoke-virtual {v1, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@574
    const-string v2, "/status; echo @; cat "

    #@576
    invoke-virtual {v1, v2}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@579
    invoke-virtual {v1, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@57c
    const-string v0, "/oom_score_adj"

    #@57e
    invoke-virtual {v1, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@581
    invoke-virtual {v1}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@584
    move-result-object v0

    #@585
    new-instance v1, Lb/L0;

    #@587
    move-object/from16 v2, v18

    #@589
    invoke-direct {v1, v13, v2, v11, v9}, Lb/L0;-><init>(Landroid/app/AlertDialog;Lj/l;Landroid/widget/TextView;Lio/github/xtratter/droidtop/MainActivity;)V

    #@58c
    invoke-static {v1, v0}, Lb/W0;->b(Li/l;Ljava/lang/String;)V

    #@58f
    :cond_58f
    return-void

    #@590
    :array_590
    .array-data 2
        0x5bs
        0x2fs
        0x2es
        0x40s
    .end array-data
.end method

.method public final n(Z)V
    .registers 30

    #@0
    move-object/from16 v0, p0

    #@2
    const/4 v1, 0x2

    #@3
    const/4 v2, 0x0

    #@4
    const/4 v3, 0x1

    #@5
    sget v4, Lb/r1;->a:I

    #@7
    sget-object v4, Lb/r1;->H:Ljava/util/HashSet;

    #@9
    invoke-virtual {v4}, Ljava/util/HashSet;->size()I

    #@c
    move-result v4

    #@d
    if-lez v4, :cond_12

    #@f
    if-nez p1, :cond_12

    #@11
    return-void

    #@12
    :cond_12
    iget-object v4, v0, Lio/github/xtratter/droidtop/MainActivity;->C:Lb/i1;

    #@14
    if-nez v4, :cond_17

    #@16
    return-void

    #@17
    :cond_17
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->m:Lb/a;

    #@19
    const/16 v6, 0x8

    #@1b
    const/4 v7, 0x0

    #@1c
    const-string v8, "hint"

    #@1e
    iget-object v9, v4, Lb/i1;->a:Lb/a;

    #@20
    if-eq v5, v9, :cond_94

    #@22
    iput-object v9, v0, Lio/github/xtratter/droidtop/MainActivity;->m:Lb/a;

    #@24
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->f:Landroid/widget/TextView;

    #@26
    const-string v10, "modeChip"

    #@28
    if-eqz v5, :cond_90

    #@2a
    invoke-virtual {v9}, Ljava/lang/Enum;->ordinal()I

    #@2d
    move-result v9

    #@2e
    if-eqz v9, :cond_42

    #@30
    if-eq v9, v3, :cond_3e

    #@32
    if-ne v9, v1, :cond_38

    #@34
    const v9, 0x7f0800ba

    #@37
    goto :goto_45

    #@38
    :cond_38
    new-instance v1, Ld/a;

    #@3a
    invoke-direct {v1}, Ljava/lang/RuntimeException;-><init>()V

    #@3d
    throw v1

    #@3e
    :cond_3e
    const v9, 0x7f0800bb

    #@41
    goto :goto_45

    #@42
    :cond_42
    const v9, 0x7f0800bc

    #@45
    :goto_45
    invoke-virtual {v5, v9}, Landroid/widget/TextView;->setText(I)V

    #@48
    invoke-virtual {v4}, Lb/i1;->a()Z

    #@4b
    move-result v5

    #@4c
    if-eqz v5, :cond_51

    #@4e
    sget v5, Lb/r1;->t:I

    #@50
    goto :goto_53

    #@51
    :cond_51
    sget v5, Lb/r1;->r:I

    #@53
    :goto_53
    iget-object v9, v0, Lio/github/xtratter/droidtop/MainActivity;->f:Landroid/widget/TextView;

    #@55
    if-eqz v9, :cond_8c

    #@57
    invoke-virtual {v9, v5}, Landroid/widget/TextView;->setTextColor(I)V

    #@5a
    iget-object v9, v0, Lio/github/xtratter/droidtop/MainActivity;->f:Landroid/widget/TextView;

    #@5c
    if-eqz v9, :cond_88

    #@5e
    const v10, 0x3e23d70a    # 0.16f

    #@61
    invoke-static {v5, v10}, Lb/r1;->q(IF)I

    #@64
    move-result v10

    #@65
    const v11, 0x3eb33333    # 0.35f

    #@68
    invoke-static {v5, v11}, Lb/r1;->q(IF)I

    #@6b
    move-result v5

    #@6c
    invoke-static {v0, v10, v5, v6}, Lb/r1;->l(Lio/github/xtratter/droidtop/MainActivity;III)Landroid/graphics/drawable/GradientDrawable;

    #@6f
    move-result-object v5

    #@70
    invoke-virtual {v9, v5}, Landroid/view/View;->setBackground(Landroid/graphics/drawable/Drawable;)V

    #@73
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->q:Landroid/widget/TextView;

    #@75
    if-eqz v5, :cond_84

    #@77
    invoke-virtual {v4}, Lb/i1;->a()Z

    #@7a
    move-result v9

    #@7b
    if-eqz v9, :cond_7f

    #@7d
    move v9, v6

    #@7e
    goto :goto_80

    #@7f
    :cond_7f
    move v9, v2

    #@80
    :goto_80
    invoke-virtual {v5, v9}, Landroid/view/View;->setVisibility(I)V

    #@83
    goto :goto_94

    #@84
    :cond_84
    invoke-static {v8}, Lj/d;->g(Ljava/lang/String;)V

    #@87
    throw v7

    #@88
    :cond_88
    invoke-static {v10}, Lj/d;->g(Ljava/lang/String;)V

    #@8b
    throw v7

    #@8c
    :cond_8c
    invoke-static {v10}, Lj/d;->g(Ljava/lang/String;)V

    #@8f
    throw v7

    #@90
    :cond_90
    invoke-static {v10}, Lj/d;->g(Ljava/lang/String;)V

    #@93
    throw v7

    #@94
    :cond_94
    :goto_94
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@96
    const-string v9, "prefs"

    #@98
    if-eqz v5, :cond_70e

    #@9a
    invoke-virtual {v5}, Lb/y0;->a()Lb/a;

    #@9d
    move-result-object v5

    #@9e
    invoke-virtual {v5}, Ljava/lang/Enum;->ordinal()I

    #@a1
    move-result v5

    #@a2
    if-eqz v5, :cond_b6

    #@a4
    if-eq v5, v3, :cond_b2

    #@a6
    if-ne v5, v1, :cond_ac

    #@a8
    const v5, 0x7f0800ab

    #@ab
    goto :goto_b9

    #@ac
    :cond_ac
    new-instance v1, Ld/a;

    #@ae
    invoke-direct {v1}, Ljava/lang/RuntimeException;-><init>()V

    #@b1
    throw v1

    #@b2
    :cond_b2
    const v5, 0x7f0800ac

    #@b5
    goto :goto_b9

    #@b6
    :cond_b6
    const v5, 0x7f0800aa

    #@b9
    :goto_b9
    iget v10, v0, Lio/github/xtratter/droidtop/MainActivity;->n:I

    #@bb
    if-eq v10, v5, :cond_cb

    #@bd
    iput v5, v0, Lio/github/xtratter/droidtop/MainActivity;->n:I

    #@bf
    iget-object v10, v0, Lio/github/xtratter/droidtop/MainActivity;->q:Landroid/widget/TextView;

    #@c1
    if-eqz v10, :cond_c7

    #@c3
    invoke-virtual {v10, v5}, Landroid/widget/TextView;->setText(I)V

    #@c6
    goto :goto_cb

    #@c7
    :cond_c7
    invoke-static {v8}, Lj/d;->g(Ljava/lang/String;)V

    #@ca
    throw v7

    #@cb
    :cond_cb
    :goto_cb
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@cd
    if-eqz v5, :cond_709

    #@cf
    invoke-virtual {v5}, Lb/y0;->e()Z

    #@d2
    move-result v5

    #@d3
    iget-object v8, v4, Lb/i1;->k:Ljava/util/ArrayList;

    #@d5
    const/high16 v10, 0x42c80000    # 100.0f

    #@d7
    if-eqz v5, :cond_ec

    #@d9
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->w:Lb/q0;

    #@db
    if-eqz v5, :cond_e6

    #@dd
    invoke-virtual {v5, v4}, Lb/q0;->setSnapshot(Lb/i1;)V

    #@e0
    move-object/from16 v17, v4

    #@e2
    move-object/from16 v19, v8

    #@e4
    goto/16 :goto_3cb

    #@e6
    :cond_e6
    const-string v1, "meters"

    #@e8
    invoke-static {v1}, Lj/d;->g(Ljava/lang/String;)V

    #@eb
    throw v7

    #@ec
    :cond_ec
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->r:Lb/o;

    #@ee
    if-eqz v5, :cond_702

    #@f0
    iput-object v4, v5, Lb/o;->n:Lb/i1;

    #@f2
    iget-object v12, v4, Lb/i1;->b:Ljava/util/ArrayList;

    #@f4
    invoke-virtual {v12}, Ljava/util/ArrayList;->size()I

    #@f7
    move-result v13

    #@f8
    add-int/2addr v13, v3

    #@f9
    new-array v13, v13, [F

    #@fb
    iget v14, v4, Lb/i1;->c:F

    #@fd
    invoke-static {v14}, Ljava/lang/Float;->isNaN(F)Z

    #@100
    move-result v15

    #@101
    const-wide/16 v16, 0x0

    #@103
    if-nez v15, :cond_109

    #@105
    move-object/from16 v19, v8

    #@107
    move v6, v14

    #@108
    goto :goto_14b

    #@109
    :cond_109
    invoke-virtual {v12}, Ljava/util/ArrayList;->iterator()Ljava/util/Iterator;

    #@10c
    move-result-object v15

    #@10d
    invoke-interface {v15}, Ljava/util/Iterator;->hasNext()Z

    #@110
    move-result v18

    #@111
    if-nez v18, :cond_117

    #@113
    move-object v6, v7

    #@114
    move-object/from16 v19, v8

    #@116
    goto :goto_141

    #@117
    :cond_117
    invoke-interface {v15}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@11a
    move-result-object v18

    #@11b
    move-object/from16 v6, v18

    #@11d
    check-cast v6, Lb/m;

    #@11f
    move-object/from16 v19, v8

    #@121
    iget-wide v7, v6, Lb/m;->b:J

    #@123
    invoke-static {v7, v8}, Ljava/lang/Long;->valueOf(J)Ljava/lang/Long;

    #@126
    move-result-object v6

    #@127
    :cond_127
    :goto_127
    invoke-interface {v15}, Ljava/util/Iterator;->hasNext()Z

    #@12a
    move-result v7

    #@12b
    if-eqz v7, :cond_141

    #@12d
    invoke-interface {v15}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@130
    move-result-object v7

    #@131
    check-cast v7, Lb/m;

    #@133
    iget-wide v7, v7, Lb/m;->b:J

    #@135
    invoke-static {v7, v8}, Ljava/lang/Long;->valueOf(J)Ljava/lang/Long;

    #@138
    move-result-object v7

    #@139
    invoke-virtual {v6, v7}, Ljava/lang/Long;->compareTo(Ljava/lang/Object;)I

    #@13c
    move-result v8

    #@13d
    if-gez v8, :cond_127

    #@13f
    move-object v6, v7

    #@140
    goto :goto_127

    #@141
    :cond_141
    :goto_141
    if-eqz v6, :cond_148

    #@143
    invoke-virtual {v6}, Ljava/lang/Long;->longValue()J

    #@146
    move-result-wide v6

    #@147
    goto :goto_14a

    #@148
    :cond_148
    move-wide/from16 v6, v16

    #@14a
    :goto_14a
    long-to-float v6, v6

    #@14b
    :goto_14b
    aput v6, v13, v2

    #@14d
    invoke-virtual {v12}, Ljava/util/ArrayList;->iterator()Ljava/util/Iterator;

    #@150
    move-result-object v6

    #@151
    move v7, v2

    #@152
    :goto_152
    invoke-interface {v6}, Ljava/util/Iterator;->hasNext()Z

    #@155
    move-result v8

    #@156
    if-eqz v8, :cond_18a

    #@158
    invoke-interface {v6}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@15b
    move-result-object v8

    #@15c
    add-int/lit8 v12, v7, 0x1

    #@15e
    if-ltz v7, :cond_185

    #@160
    check-cast v8, Lb/m;

    #@162
    iget v7, v8, Lb/m;->a:F

    #@164
    invoke-static {v7}, Ljava/lang/Float;->isNaN(F)Z

    #@167
    move-result v7

    #@168
    if-nez v7, :cond_16e

    #@16a
    iget v7, v8, Lb/m;->a:F

    #@16c
    div-float/2addr v7, v10

    #@16d
    goto :goto_17f

    #@16e
    :cond_16e
    iget-wide v10, v8, Lb/m;->c:J

    #@170
    cmp-long v20, v10, v16

    #@172
    if-lez v20, :cond_17e

    #@174
    iget-wide v7, v8, Lb/m;->b:J

    #@176
    cmp-long v21, v7, v16

    #@178
    if-lez v21, :cond_17e

    #@17a
    long-to-float v7, v7

    #@17b
    long-to-float v8, v10

    #@17c
    div-float/2addr v7, v8

    #@17d
    goto :goto_17f

    #@17e
    :cond_17e
    const/4 v7, 0x0

    #@17f
    :goto_17f
    aput v7, v13, v12

    #@181
    move v7, v12

    #@182
    const/high16 v10, 0x42c80000    # 100.0f

    #@184
    goto :goto_152

    #@185
    :cond_185
    invoke-static {}, Le/h;->q()V

    #@188
    const/4 v1, 0x0

    #@189
    throw v1

    #@18a
    :cond_18a
    iget-object v6, v5, Lb/o;->l:Lb/h1;

    #@18c
    invoke-virtual {v6, v13}, Lb/h1;->a([F)V

    #@18f
    sget-object v6, Lb/H;->a:Lb/X0;

    #@191
    invoke-virtual {v6}, Lb/X0;->b()[F

    #@194
    move-result-object v6

    #@195
    iget-object v7, v5, Lb/o;->o:Lb/i;

    #@197
    iput-object v6, v7, Lb/i;->d:[F

    #@199
    iput-boolean v3, v7, Lb/i;->A:Z

    #@19b
    sget v6, Lb/r1;->a:I

    #@19d
    iput v6, v7, Lb/i;->g:I

    #@19f
    invoke-static {v14}, Ljava/lang/Float;->isNaN(F)Z

    #@1a2
    move-result v6

    #@1a3
    if-eqz v6, :cond_1ab

    #@1a5
    new-instance v6, Lb/n;

    #@1a7
    invoke-direct {v6, v2, v5}, Lb/n;-><init>(ILjava/lang/Object;)V

    #@1aa
    goto :goto_1b0

    #@1ab
    :cond_1ab
    new-instance v6, Lb/h;

    #@1ad
    invoke-direct {v6, v1}, Lb/h;-><init>(I)V

    #@1b0
    :goto_1b0
    iput-object v6, v7, Lb/i;->h:Li/l;

    #@1b2
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->s:Lb/p0;

    #@1b4
    if-eqz v5, :cond_6fb

    #@1b6
    invoke-virtual {v5, v4}, Lb/p0;->d(Lb/i1;)V

    #@1b9
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->u:Lb/D;

    #@1bb
    if-eqz v5, :cond_6f4

    #@1bd
    iget-object v6, v4, Lb/i1;->n:Lb/C;

    #@1bf
    iput-object v6, v5, Lb/D;->m:Lb/C;

    #@1c1
    if-nez v6, :cond_1c6

    #@1c3
    const/16 v7, 0x8

    #@1c5
    goto :goto_1c7

    #@1c6
    :cond_1c6
    move v7, v2

    #@1c7
    :goto_1c7
    invoke-virtual {v5, v7}, Landroid/view/View;->setVisibility(I)V

    #@1ca
    if-nez v6, :cond_1cd

    #@1cc
    goto :goto_208

    #@1cd
    :cond_1cd
    iget v7, v6, Lb/C;->a:F

    #@1cf
    invoke-static {v7}, Ljava/lang/Float;->isNaN(F)Z

    #@1d2
    move-result v7

    #@1d3
    xor-int/lit8 v8, v7, 0x1

    #@1d5
    iget-boolean v10, v5, Lb/D;->n:Z

    #@1d7
    if-eq v8, v10, :cond_1de

    #@1d9
    iput-boolean v8, v5, Lb/D;->n:Z

    #@1db
    invoke-virtual {v5}, Landroid/view/View;->requestLayout()V

    #@1de
    :cond_1de
    invoke-virtual {v6}, Lb/C;->a()F

    #@1e1
    move-result v6

    #@1e2
    new-array v8, v3, [F

    #@1e4
    aput v6, v8, v2

    #@1e6
    iget-object v6, v5, Lb/D;->j:Lb/h1;

    #@1e8
    invoke-virtual {v6, v8}, Lb/h1;->a([F)V

    #@1eb
    sget-object v6, Lb/H;->d:Lb/X0;

    #@1ed
    invoke-virtual {v6}, Lb/X0;->b()[F

    #@1f0
    move-result-object v6

    #@1f1
    iget-object v8, v5, Lb/D;->k:Lb/i;

    #@1f3
    iput-object v6, v8, Lb/i;->d:[F

    #@1f5
    iput-boolean v3, v8, Lb/i;->A:Z

    #@1f7
    if-nez v7, :cond_200

    #@1f9
    new-instance v5, Lb/h;

    #@1fb
    const/4 v6, 0x7

    #@1fc
    invoke-direct {v5, v6}, Lb/h;-><init>(I)V

    #@1ff
    goto :goto_206

    #@200
    :cond_200
    new-instance v6, Lb/n;

    #@202
    invoke-direct {v6, v3, v5}, Lb/n;-><init>(ILjava/lang/Object;)V

    #@205
    move-object v5, v6

    #@206
    :goto_206
    iput-object v5, v8, Lb/i;->h:Li/l;

    #@208
    :goto_208
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->t:Lb/g;

    #@20a
    if-eqz v5, :cond_6ed

    #@20c
    iget-object v6, v4, Lb/i1;->o:Lb/e;

    #@20e
    iput-object v6, v5, Lb/g;->l:Lb/e;

    #@210
    sget-object v6, Lb/H;->c:Lb/X0;

    #@212
    invoke-virtual {v6}, Lb/X0;->b()[F

    #@215
    move-result-object v6

    #@216
    iget-object v7, v5, Lb/g;->j:Lb/i;

    #@218
    iput-object v6, v7, Lb/i;->d:[F

    #@21a
    iput-boolean v3, v7, Lb/i;->A:Z

    #@21c
    iget-object v6, v5, Lb/g;->l:Lb/e;

    #@21e
    if-eqz v6, :cond_227

    #@220
    iget-boolean v6, v6, Lb/e;->b:Z

    #@222
    if-ne v6, v3, :cond_227

    #@224
    sget v6, Lb/r1;->t:I

    #@226
    goto :goto_229

    #@227
    :cond_227
    sget v6, Lb/r1;->r:I

    #@229
    :goto_229
    iput v6, v7, Lb/i;->g:I

    #@22b
    invoke-virtual {v5}, Landroid/view/View;->invalidate()V

    #@22e
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->v:Lb/k;

    #@230
    if-eqz v5, :cond_6e6

    #@232
    invoke-virtual {v5}, Landroid/view/View;->getContext()Landroid/content/Context;

    #@235
    move-result-object v6

    #@236
    new-instance v7, Ljava/util/ArrayList;

    #@238
    invoke-direct {v7}, Ljava/util/ArrayList;-><init>()V

    #@23b
    new-instance v8, Ld/e;

    #@23d
    const v10, 0x7f0800af

    #@240
    invoke-virtual {v6, v10}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@243
    move-result-object v10

    #@244
    invoke-virtual/range {v19 .. v19}, Ljava/util/ArrayList;->size()I

    #@247
    move-result v11

    #@248
    invoke-static {v11}, Ljava/lang/String;->valueOf(I)Ljava/lang/String;

    #@24b
    move-result-object v11

    #@24c
    sget v12, Lb/r1;->n:I

    #@24e
    invoke-static {v12}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@251
    move-result-object v12

    #@252
    invoke-direct {v8, v10, v11, v12}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@255
    invoke-virtual {v7, v8}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z

    #@258
    new-instance v8, Ld/e;

    #@25a
    const v10, 0x7f0800b0

    #@25d
    invoke-virtual {v6, v10}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@260
    move-result-object v10

    #@261
    iget v11, v4, Lb/i1;->q:I

    #@263
    invoke-static {v11}, Ljava/lang/String;->valueOf(I)Ljava/lang/String;

    #@266
    move-result-object v11

    #@267
    sget v12, Lb/r1;->n:I

    #@269
    invoke-static {v12}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@26c
    move-result-object v12

    #@26d
    invoke-direct {v8, v10, v11, v12}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@270
    invoke-virtual {v7, v8}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z

    #@273
    invoke-virtual {v4}, Lb/i1;->a()Z

    #@276
    move-result v8

    #@277
    if-eqz v8, :cond_294

    #@279
    new-instance v8, Ld/e;

    #@27b
    const v10, 0x7f0800ae

    #@27e
    invoke-virtual {v6, v10}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@281
    move-result-object v10

    #@282
    iget v11, v4, Lb/i1;->r:I

    #@284
    invoke-static {v11}, Ljava/lang/String;->valueOf(I)Ljava/lang/String;

    #@287
    move-result-object v11

    #@288
    sget v12, Lb/r1;->t:I

    #@28a
    invoke-static {v12}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@28d
    move-result-object v12

    #@28e
    invoke-direct {v8, v10, v11, v12}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@291
    invoke-virtual {v7, v8}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z

    #@294
    :cond_294
    iget-object v8, v4, Lb/i1;->i:[F

    #@296
    if-eqz v8, :cond_2b8

    #@298
    new-instance v10, Ld/e;

    #@29a
    const v11, 0x7f0800ad

    #@29d
    invoke-virtual {v6, v11}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@2a0
    move-result-object v11

    #@2a1
    new-instance v12, Lb/h;

    #@2a3
    invoke-direct {v12, v3}, Lb/h;-><init>(I)V

    #@2a6
    const-string v13, " \u00b7 "

    #@2a8
    invoke-static {v8, v13, v12}, Le/f;->p([FLjava/lang/String;Li/l;)Ljava/lang/String;

    #@2ab
    move-result-object v8

    #@2ac
    sget v12, Lb/r1;->n:I

    #@2ae
    invoke-static {v12}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@2b1
    move-result-object v12

    #@2b2
    invoke-direct {v10, v11, v8, v12}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@2b5
    invoke-virtual {v7, v10}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z

    #@2b8
    :cond_2b8
    iget-wide v10, v4, Lb/i1;->j:D

    #@2ba
    double-to-long v10, v10

    #@2bb
    const v8, 0x15180

    #@2be
    int-to-long v12, v8

    #@2bf
    div-long v12, v10, v12

    #@2c1
    new-instance v8, Ld/e;

    #@2c3
    const v14, 0x7f0800b1

    #@2c6
    invoke-virtual {v6, v14}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@2c9
    move-result-object v14

    #@2ca
    cmp-long v16, v12, v16

    #@2cc
    if-lez v16, :cond_2ef

    #@2ce
    invoke-static {v12, v13}, Ljava/lang/Long;->valueOf(J)Ljava/lang/Long;

    #@2d1
    move-result-object v12

    #@2d2
    filled-new-array {v12}, [Ljava/lang/Object;

    #@2d5
    move-result-object v12

    #@2d6
    const v13, 0x7f0800b4

    #@2d9
    invoke-virtual {v6, v13, v12}, Landroid/content/Context;->getString(I[Ljava/lang/Object;)Ljava/lang/String;

    #@2dc
    move-result-object v6

    #@2dd
    new-instance v12, Ljava/lang/StringBuilder;

    #@2df
    invoke-direct {v12}, Ljava/lang/StringBuilder;-><init>()V

    #@2e2
    invoke-virtual {v12, v6}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@2e5
    const-string v6, " "

    #@2e7
    invoke-virtual {v12, v6}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@2ea
    invoke-virtual {v12}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@2ed
    move-result-object v6

    #@2ee
    goto :goto_2f1

    #@2ef
    :cond_2ef
    const-string v6, ""

    #@2f1
    :goto_2f1
    const/16 v12, 0xe10

    #@2f3
    int-to-long v12, v12

    #@2f4
    div-long v12, v10, v12

    #@2f6
    const/16 v15, 0x18

    #@2f8
    move-object/from16 v17, v4

    #@2fa
    int-to-long v3, v15

    #@2fb
    rem-long/2addr v12, v3

    #@2fc
    invoke-static {v12, v13}, Ljava/lang/Long;->valueOf(J)Ljava/lang/Long;

    #@2ff
    move-result-object v3

    #@300
    const/16 v4, 0x3c

    #@302
    int-to-long v12, v4

    #@303
    div-long v21, v10, v12

    #@305
    rem-long v21, v21, v12

    #@307
    invoke-static/range {v21 .. v22}, Ljava/lang/Long;->valueOf(J)Ljava/lang/Long;

    #@30a
    move-result-object v4

    #@30b
    rem-long/2addr v10, v12

    #@30c
    invoke-static {v10, v11}, Ljava/lang/Long;->valueOf(J)Ljava/lang/Long;

    #@30f
    move-result-object v10

    #@310
    filled-new-array {v3, v4, v10}, [Ljava/lang/Object;

    #@313
    move-result-object v3

    #@314
    sget-object v4, Ljava/util/Locale;->ROOT:Ljava/util/Locale;

    #@316
    const/4 v10, 0x3

    #@317
    invoke-static {v3, v10}, Ljava/util/Arrays;->copyOf([Ljava/lang/Object;I)[Ljava/lang/Object;

    #@31a
    move-result-object v3

    #@31b
    array-length v10, v3

    #@31c
    invoke-static {v3, v10}, Ljava/util/Arrays;->copyOf([Ljava/lang/Object;I)[Ljava/lang/Object;

    #@31f
    move-result-object v3

    #@320
    const-string v10, "%02d:%02d:%02d"

    #@322
    invoke-static {v4, v10, v3}, Ljava/lang/String;->format(Ljava/util/Locale;Ljava/lang/String;[Ljava/lang/Object;)Ljava/lang/String;

    #@325
    move-result-object v3

    #@326
    new-instance v4, Ljava/lang/StringBuilder;

    #@328
    invoke-direct {v4}, Ljava/lang/StringBuilder;-><init>()V

    #@32b
    invoke-virtual {v4, v6}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@32e
    invoke-virtual {v4, v3}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@331
    invoke-virtual {v4}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@334
    move-result-object v3

    #@335
    sget v4, Lb/r1;->n:I

    #@337
    invoke-static {v4}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@33a
    move-result-object v4

    #@33b
    invoke-direct {v8, v14, v3, v4}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@33e
    invoke-virtual {v7, v8}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z

    #@341
    invoke-virtual {v7}, Ljava/util/ArrayList;->size()I

    #@344
    move-result v3

    #@345
    iget-object v4, v5, Lb/k;->h:Ljava/lang/Object;

    #@347
    invoke-interface {v4}, Ljava/util/List;->size()I

    #@34a
    move-result v4

    #@34b
    if-ne v3, v4, :cond_3c0

    #@34d
    iget-object v3, v5, Lb/k;->h:Ljava/lang/Object;

    #@34f
    const-string v4, "other"

    #@351
    invoke-static {v3, v4}, Lj/d;->e(Ljava/lang/Object;Ljava/lang/String;)V

    #@354
    invoke-virtual {v7}, Ljava/util/ArrayList;->iterator()Ljava/util/Iterator;

    #@357
    move-result-object v4

    #@358
    invoke-interface {v3}, Ljava/lang/Iterable;->iterator()Ljava/util/Iterator;

    #@35b
    move-result-object v6

    #@35c
    new-instance v8, Ljava/util/ArrayList;

    #@35e
    const/16 v10, 0xa

    #@360
    invoke-static {v7, v10}, Le/i;->r(Ljava/lang/Iterable;I)I

    #@363
    move-result v11

    #@364
    invoke-static {v3, v10}, Le/i;->r(Ljava/lang/Iterable;I)I

    #@367
    move-result v3

    #@368
    invoke-static {v11, v3}, Ljava/lang/Math;->min(II)I

    #@36b
    move-result v3

    #@36c
    invoke-direct {v8, v3}, Ljava/util/ArrayList;-><init>(I)V

    #@36f
    :goto_36f
    invoke-interface {v4}, Ljava/util/Iterator;->hasNext()Z

    #@372
    move-result v3

    #@373
    if-eqz v3, :cond_38c

    #@375
    invoke-interface {v6}, Ljava/util/Iterator;->hasNext()Z

    #@378
    move-result v3

    #@379
    if-eqz v3, :cond_38c

    #@37b
    invoke-interface {v4}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@37e
    move-result-object v3

    #@37f
    invoke-interface {v6}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@382
    move-result-object v10

    #@383
    new-instance v11, Ld/b;

    #@385
    invoke-direct {v11, v3, v10}, Ld/b;-><init>(Ljava/lang/Object;Ljava/lang/Object;)V

    #@388
    invoke-virtual {v8, v11}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z

    #@38b
    goto :goto_36f

    #@38c
    :cond_38c
    invoke-virtual {v8}, Ljava/util/ArrayList;->isEmpty()Z

    #@38f
    move-result v3

    #@390
    if-eqz v3, :cond_393

    #@392
    goto :goto_3be

    #@393
    :cond_393
    invoke-virtual {v8}, Ljava/util/ArrayList;->iterator()Ljava/util/Iterator;

    #@396
    move-result-object v3

    #@397
    :cond_397
    invoke-interface {v3}, Ljava/util/Iterator;->hasNext()Z

    #@39a
    move-result v4

    #@39b
    if-eqz v4, :cond_3be

    #@39d
    invoke-interface {v3}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@3a0
    move-result-object v4

    #@3a1
    check-cast v4, Ld/b;

    #@3a3
    iget-object v6, v4, Ld/b;->a:Ljava/lang/Object;

    #@3a5
    check-cast v6, Ld/e;

    #@3a7
    iget-object v4, v4, Ld/b;->b:Ljava/lang/Object;

    #@3a9
    check-cast v4, Ld/e;

    #@3ab
    iget-object v6, v6, Ld/e;->b:Ljava/lang/Object;

    #@3ad
    check-cast v6, Ljava/lang/String;

    #@3af
    invoke-virtual {v6}, Ljava/lang/String;->length()I

    #@3b2
    move-result v6

    #@3b3
    iget-object v4, v4, Ld/e;->b:Ljava/lang/Object;

    #@3b5
    check-cast v4, Ljava/lang/String;

    #@3b7
    invoke-virtual {v4}, Ljava/lang/String;->length()I

    #@3ba
    move-result v4

    #@3bb
    if-eq v6, v4, :cond_397

    #@3bd
    goto :goto_3c0

    #@3be
    :cond_3be
    :goto_3be
    move v3, v2

    #@3bf
    goto :goto_3c1

    #@3c0
    :cond_3c0
    :goto_3c0
    const/4 v3, 0x1

    #@3c1
    :goto_3c1
    iput-object v7, v5, Lb/k;->h:Ljava/lang/Object;

    #@3c3
    if-eqz v3, :cond_3c8

    #@3c5
    invoke-virtual {v5}, Landroid/view/View;->requestLayout()V

    #@3c8
    :cond_3c8
    invoke-virtual {v5}, Landroid/view/View;->invalidate()V

    #@3cb
    :goto_3cb
    iget-object v3, v0, Lio/github/xtratter/droidtop/MainActivity;->E:Ljava/lang/String;

    #@3cd
    invoke-static {v3}, Lo/g;->S(Ljava/lang/CharSequence;)Ljava/lang/CharSequence;

    #@3d0
    move-result-object v3

    #@3d1
    invoke-virtual {v3}, Ljava/lang/Object;->toString()Ljava/lang/String;

    #@3d4
    move-result-object v3

    #@3d5
    sget-object v4, Ljava/util/Locale;->ROOT:Ljava/util/Locale;

    #@3d7
    invoke-virtual {v3, v4}, Ljava/lang/String;->toLowerCase(Ljava/util/Locale;)Ljava/lang/String;

    #@3da
    move-result-object v3

    #@3db
    const-string v4, "toLowerCase(...)"

    #@3dd
    invoke-static {v3, v4}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@3e0
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@3e2
    if-eqz v5, :cond_6e1

    #@3e4
    invoke-virtual {v5}, Lb/y0;->c()Z

    #@3e7
    move-result v5

    #@3e8
    new-instance v6, Ljava/util/ArrayList;

    #@3ea
    invoke-direct {v6}, Ljava/util/ArrayList;-><init>()V

    #@3ed
    invoke-virtual/range {v19 .. v19}, Ljava/util/ArrayList;->iterator()Ljava/util/Iterator;

    #@3f0
    move-result-object v7

    #@3f1
    :cond_3f1
    :goto_3f1
    invoke-interface {v7}, Ljava/util/Iterator;->hasNext()Z

    #@3f4
    move-result v8

    #@3f5
    if-eqz v8, :cond_44c

    #@3f7
    invoke-interface {v7}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@3fa
    move-result-object v8

    #@3fb
    move-object v10, v8

    #@3fc
    check-cast v10, Lb/z0;

    #@3fe
    if-nez v5, :cond_406

    #@400
    invoke-virtual {v10}, Lb/z0;->a()Z

    #@403
    move-result v11

    #@404
    if-nez v11, :cond_3f1

    #@406
    :cond_406
    invoke-virtual {v3}, Ljava/lang/String;->length()I

    #@409
    move-result v11

    #@40a
    if-nez v11, :cond_40d

    #@40c
    goto :goto_448

    #@40d
    :cond_40d
    iget-object v11, v10, Lb/z0;->n:Ljava/lang/String;

    #@40f
    sget-object v12, Ljava/util/Locale;->ROOT:Ljava/util/Locale;

    #@411
    invoke-virtual {v11, v12}, Ljava/lang/String;->toLowerCase(Ljava/util/Locale;)Ljava/lang/String;

    #@414
    move-result-object v11

    #@415
    invoke-static {v11, v4}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@418
    invoke-static {v11, v3}, Lo/g;->v(Ljava/lang/String;Ljava/lang/String;)Z

    #@41b
    move-result v11

    #@41c
    if-nez v11, :cond_448

    #@41e
    iget-object v11, v10, Lb/z0;->m:Ljava/lang/String;

    #@420
    invoke-virtual {v11, v12}, Ljava/lang/String;->toLowerCase(Ljava/util/Locale;)Ljava/lang/String;

    #@423
    move-result-object v11

    #@424
    invoke-static {v11, v4}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@427
    invoke-static {v11, v3}, Lo/g;->v(Ljava/lang/String;Ljava/lang/String;)Z

    #@42a
    move-result v11

    #@42b
    if-nez v11, :cond_448

    #@42d
    iget-object v11, v10, Lb/z0;->l:Ljava/lang/String;

    #@42f
    invoke-virtual {v11, v12}, Ljava/lang/String;->toLowerCase(Ljava/util/Locale;)Ljava/lang/String;

    #@432
    move-result-object v11

    #@433
    invoke-static {v11, v4}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@436
    invoke-static {v11, v3}, Lo/g;->v(Ljava/lang/String;Ljava/lang/String;)Z

    #@439
    move-result v11

    #@43a
    if-nez v11, :cond_448

    #@43c
    iget v10, v10, Lb/z0;->a:I

    #@43e
    invoke-static {v10}, Ljava/lang/String;->valueOf(I)Ljava/lang/String;

    #@441
    move-result-object v10

    #@442
    invoke-static {v10, v3}, Lj/d;->a(Ljava/lang/Object;Ljava/lang/Object;)Z

    #@445
    move-result v10

    #@446
    if-eqz v10, :cond_3f1

    #@448
    :cond_448
    :goto_448
    invoke-virtual {v6, v8}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z

    #@44b
    goto :goto_3f1

    #@44c
    :cond_44c
    iget-object v4, v0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@44e
    if-eqz v4, :cond_6dc

    #@450
    invoke-virtual {v4}, Lb/y0;->f()Lb/k1;

    #@453
    move-result-object v4

    #@454
    iget-object v5, v0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@456
    if-eqz v5, :cond_6d7

    #@458
    invoke-virtual {v5}, Lb/y0;->d()Z

    #@45b
    move-result v5

    #@45c
    iget-object v4, v4, Lb/k1;->a:Ljava/util/Comparator;

    #@45e
    if-eqz v5, :cond_461

    #@460
    goto :goto_465

    #@461
    :cond_461
    invoke-interface {v4}, Ljava/util/Comparator;->reversed()Ljava/util/Comparator;

    #@464
    move-result-object v4

    #@465
    :goto_465
    invoke-static {v4}, Lj/d;->b(Ljava/lang/Object;)V

    #@468
    new-instance v5, Lb/j1;

    #@46a
    invoke-direct {v5, v4, v2}, Lb/j1;-><init>(Ljava/util/Comparator;I)V

    #@46d
    iget-object v2, v0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@46f
    if-eqz v2, :cond_6d2

    #@471
    sget-object v4, Lb/y0;->x:[Lj/f;

    #@473
    const/16 v7, 0xb

    #@475
    aget-object v4, v4, v7

    #@477
    iget-object v2, v2, Lb/y0;->m:Lb/w0;

    #@479
    invoke-virtual {v2, v4}, Lb/w0;->b(Lj/f;)Ljava/lang/Boolean;

    #@47c
    move-result-object v2

    #@47d
    invoke-virtual {v2}, Ljava/lang/Boolean;->booleanValue()Z

    #@480
    move-result v2

    #@481
    if-eqz v2, :cond_556

    #@483
    invoke-virtual {v3}, Ljava/lang/String;->length()I

    #@486
    move-result v2

    #@487
    if-nez v2, :cond_556

    #@489
    iget-object v2, v0, Lio/github/xtratter/droidtop/MainActivity;->o:Ljava/util/HashSet;

    #@48b
    const-string v3, "collapsed"

    #@48d
    invoke-static {v2, v3}, Lj/d;->e(Ljava/lang/Object;Ljava/lang/String;)V

    #@490
    new-instance v3, Ljava/util/HashMap;

    #@492
    invoke-virtual {v6}, Ljava/util/ArrayList;->size()I

    #@495
    move-result v4

    #@496
    mul-int/2addr v4, v1

    #@497
    invoke-direct {v3, v4}, Ljava/util/HashMap;-><init>(I)V

    #@49a
    invoke-virtual {v6}, Ljava/util/ArrayList;->iterator()Ljava/util/Iterator;

    #@49d
    move-result-object v4

    #@49e
    :goto_49e
    invoke-interface {v4}, Ljava/util/Iterator;->hasNext()Z

    #@4a1
    move-result v7

    #@4a2
    if-eqz v7, :cond_4b4

    #@4a4
    invoke-interface {v4}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@4a7
    move-result-object v7

    #@4a8
    check-cast v7, Lb/z0;

    #@4aa
    iget v8, v7, Lb/z0;->a:I

    #@4ac
    invoke-static {v8}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@4af
    move-result-object v8

    #@4b0
    invoke-virtual {v3, v8, v7}, Ljava/util/HashMap;->put(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;

    #@4b3
    goto :goto_49e

    #@4b4
    :cond_4b4
    new-instance v4, Ljava/util/HashMap;

    #@4b6
    invoke-direct {v4}, Ljava/util/HashMap;-><init>()V

    #@4b9
    new-instance v7, Ljava/util/ArrayList;

    #@4bb
    invoke-direct {v7}, Ljava/util/ArrayList;-><init>()V

    #@4be
    invoke-virtual {v6}, Ljava/util/ArrayList;->iterator()Ljava/util/Iterator;

    #@4c1
    move-result-object v8

    #@4c2
    :goto_4c2
    invoke-interface {v8}, Ljava/util/Iterator;->hasNext()Z

    #@4c5
    move-result v10

    #@4c6
    if-eqz v10, :cond_4fc

    #@4c8
    invoke-interface {v8}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@4cb
    move-result-object v10

    #@4cc
    check-cast v10, Lb/z0;

    #@4ce
    iget v11, v10, Lb/z0;->b:I

    #@4d0
    iget v12, v10, Lb/z0;->a:I

    #@4d2
    if-eq v11, v12, :cond_4f8

    #@4d4
    invoke-static {v11}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@4d7
    move-result-object v11

    #@4d8
    invoke-virtual {v3, v11}, Ljava/util/HashMap;->containsKey(Ljava/lang/Object;)Z

    #@4db
    move-result v11

    #@4dc
    if-eqz v11, :cond_4f8

    #@4de
    iget v11, v10, Lb/z0;->b:I

    #@4e0
    invoke-static {v11}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@4e3
    move-result-object v11

    #@4e4
    invoke-virtual {v4, v11}, Ljava/util/HashMap;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@4e7
    move-result-object v12

    #@4e8
    if-nez v12, :cond_4f2

    #@4ea
    new-instance v12, Ljava/util/ArrayList;

    #@4ec
    invoke-direct {v12}, Ljava/util/ArrayList;-><init>()V

    #@4ef
    invoke-virtual {v4, v11, v12}, Ljava/util/HashMap;->put(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;

    #@4f2
    :cond_4f2
    check-cast v12, Ljava/util/List;

    #@4f4
    invoke-interface {v12, v10}, Ljava/util/List;->add(Ljava/lang/Object;)Z

    #@4f7
    goto :goto_4c2

    #@4f8
    :cond_4f8
    invoke-virtual {v7, v10}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z

    #@4fb
    goto :goto_4c2

    #@4fc
    :cond_4fc
    invoke-virtual {v4}, Ljava/util/HashMap;->values()Ljava/util/Collection;

    #@4ff
    move-result-object v3

    #@500
    const-string v8, "<get-values>(...)"

    #@502
    invoke-static {v3, v8}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@505
    invoke-interface {v3}, Ljava/lang/Iterable;->iterator()Ljava/util/Iterator;

    #@508
    move-result-object v3

    #@509
    :goto_509
    invoke-interface {v3}, Ljava/util/Iterator;->hasNext()Z

    #@50c
    move-result v8

    #@50d
    if-eqz v8, :cond_51c

    #@50f
    invoke-interface {v3}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@512
    move-result-object v8

    #@513
    check-cast v8, Ljava/util/List;

    #@515
    invoke-static {v8}, Lj/d;->b(Ljava/lang/Object;)V

    #@518
    invoke-static {v8, v5}, Le/l;->s(Ljava/util/List;Ljava/util/Comparator;)V

    #@51b
    goto :goto_509

    #@51c
    :cond_51c
    invoke-static {v7, v5}, Le/l;->s(Ljava/util/List;Ljava/util/Comparator;)V

    #@51f
    new-instance v3, Ljava/util/HashMap;

    #@521
    invoke-direct {v3}, Ljava/util/HashMap;-><init>()V

    #@524
    new-instance v5, Ljava/util/ArrayList;

    #@526
    invoke-virtual {v6}, Ljava/util/ArrayList;->size()I

    #@529
    move-result v8

    #@52a
    invoke-direct {v5, v8}, Ljava/util/ArrayList;-><init>(I)V

    #@52d
    const/16 v8, 0x3e

    #@52f
    new-array v8, v8, [Z

    #@531
    invoke-virtual {v7}, Ljava/util/ArrayList;->iterator()Ljava/util/Iterator;

    #@534
    move-result-object v7

    #@535
    :goto_535
    invoke-interface {v7}, Ljava/util/Iterator;->hasNext()Z

    #@538
    move-result v10

    #@539
    if-eqz v10, :cond_553

    #@53b
    invoke-interface {v7}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@53e
    move-result-object v10

    #@53f
    move-object/from16 v26, v10

    #@541
    check-cast v26, Lb/z0;

    #@543
    const/16 v27, 0x0

    #@545
    move-object/from16 v21, v4

    #@547
    move-object/from16 v22, v2

    #@549
    move-object/from16 v23, v5

    #@54b
    move-object/from16 v24, v8

    #@54d
    move-object/from16 v25, v3

    #@54f
    invoke-static/range {v21 .. v27}, Lb/L;->d(Ljava/util/HashMap;Ljava/util/HashSet;Ljava/util/ArrayList;[ZLjava/util/HashMap;Lb/z0;I)V

    #@552
    goto :goto_535

    #@553
    :cond_553
    const/16 v2, 0xa

    #@555
    goto :goto_58c

    #@556
    :cond_556
    invoke-static {v6, v5}, Le/g;->y(Ljava/util/List;Ljava/util/Comparator;)Ljava/util/List;

    #@559
    move-result-object v2

    #@55a
    new-instance v5, Ljava/util/ArrayList;

    #@55c
    const/16 v3, 0xa

    #@55e
    invoke-static {v2, v3}, Le/i;->r(Ljava/lang/Iterable;I)I

    #@561
    move-result v4

    #@562
    invoke-direct {v5, v4}, Ljava/util/ArrayList;-><init>(I)V

    #@565
    invoke-interface {v2}, Ljava/lang/Iterable;->iterator()Ljava/util/Iterator;

    #@568
    move-result-object v2

    #@569
    :goto_569
    invoke-interface {v2}, Ljava/util/Iterator;->hasNext()Z

    #@56c
    move-result v3

    #@56d
    if-eqz v3, :cond_553

    #@56f
    invoke-interface {v2}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@572
    move-result-object v3

    #@573
    move-object/from16 v22, v3

    #@575
    check-cast v22, Lb/z0;

    #@577
    new-instance v3, Lb/P0;

    #@579
    const/16 v25, 0x0

    #@57b
    const/16 v26, 0x0

    #@57d
    const/16 v23, 0x0

    #@57f
    const/16 v24, 0x0

    #@581
    const/16 v27, 0x0

    #@583
    move-object/from16 v21, v3

    #@585
    invoke-direct/range {v21 .. v27}, Lb/P0;-><init>(Lb/z0;I[ZIIZ)V

    #@588
    invoke-virtual {v5, v3}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z

    #@58b
    goto :goto_569

    #@58c
    :goto_58c
    invoke-static {v5, v2}, Le/i;->r(Ljava/lang/Iterable;I)I

    #@58f
    move-result v2

    #@590
    invoke-static {v2}, Le/r;->o(I)I

    #@593
    move-result v2

    #@594
    const/16 v3, 0x10

    #@596
    if-ge v2, v3, :cond_599

    #@598
    move v2, v3

    #@599
    :cond_599
    new-instance v3, Ljava/util/LinkedHashMap;

    #@59b
    invoke-direct {v3, v2}, Ljava/util/LinkedHashMap;-><init>(I)V

    #@59e
    invoke-interface {v5}, Ljava/lang/Iterable;->iterator()Ljava/util/Iterator;

    #@5a1
    move-result-object v2

    #@5a2
    :goto_5a2
    invoke-interface {v2}, Ljava/util/Iterator;->hasNext()Z

    #@5a5
    move-result v4

    #@5a6
    if-eqz v4, :cond_5bb

    #@5a8
    invoke-interface {v2}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@5ab
    move-result-object v4

    #@5ac
    move-object v7, v4

    #@5ad
    check-cast v7, Lb/P0;

    #@5af
    iget-object v7, v7, Lb/P0;->a:Lb/z0;

    #@5b1
    iget v7, v7, Lb/z0;->a:I

    #@5b3
    invoke-static {v7}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@5b6
    move-result-object v7

    #@5b7
    invoke-interface {v3, v7, v4}, Ljava/util/Map;->put(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;

    #@5ba
    goto :goto_5a2

    #@5bb
    :cond_5bb
    iput-object v3, v0, Lio/github/xtratter/droidtop/MainActivity;->p:Ljava/lang/Object;

    #@5bd
    const v2, 0x7f0800cb

    #@5c0
    invoke-virtual {v0, v2}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@5c3
    move-result-object v2

    #@5c4
    invoke-virtual {v6}, Ljava/util/ArrayList;->size()I

    #@5c7
    move-result v3

    #@5c8
    new-instance v4, Ljava/lang/StringBuilder;

    #@5ca
    invoke-direct {v4}, Ljava/lang/StringBuilder;-><init>()V

    #@5cd
    invoke-virtual {v4, v2}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@5d0
    const-string v2, "  \u00b7  "

    #@5d2
    invoke-virtual {v4, v2}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@5d5
    invoke-virtual {v4, v3}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    #@5d8
    invoke-virtual {v4}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@5db
    move-result-object v2

    #@5dc
    iget-object v3, v0, Lio/github/xtratter/droidtop/MainActivity;->x:Landroid/widget/TextView;

    #@5de
    const-string v4, "procsTitle"

    #@5e0
    if-eqz v3, :cond_6cd

    #@5e2
    invoke-virtual {v3}, Landroid/widget/TextView;->getText()Ljava/lang/CharSequence;

    #@5e5
    move-result-object v3

    #@5e6
    invoke-virtual {v3}, Ljava/lang/Object;->toString()Ljava/lang/String;

    #@5e9
    move-result-object v3

    #@5ea
    invoke-static {v3, v2}, Lj/d;->a(Ljava/lang/Object;Ljava/lang/Object;)Z

    #@5ed
    move-result v3

    #@5ee
    if-nez v3, :cond_5fd

    #@5f0
    iget-object v3, v0, Lio/github/xtratter/droidtop/MainActivity;->x:Landroid/widget/TextView;

    #@5f2
    if-eqz v3, :cond_5f8

    #@5f4
    invoke-virtual {v3, v2}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@5f7
    goto :goto_5fd

    #@5f8
    :cond_5f8
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@5fb
    const/4 v1, 0x0

    #@5fc
    throw v1

    #@5fd
    :cond_5fd
    :goto_5fd
    iget-object v2, v0, Lio/github/xtratter/droidtop/MainActivity;->B:Lb/l0;

    #@5ff
    invoke-virtual {v2}, Ljava/lang/Object;->getClass()Ljava/lang/Class;

    #@602
    iput-object v5, v2, Lb/l0;->a:Ljava/lang/Object;

    #@604
    move-object/from16 v3, v17

    #@606
    iget-wide v3, v3, Lb/i1;->m:J

    #@608
    iput-wide v3, v2, Lb/l0;->b:J

    #@60a
    iget-object v3, v2, Lb/l0;->e:Lio/github/xtratter/droidtop/MainActivity;

    #@60c
    iget-object v3, v3, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@60e
    if-eqz v3, :cond_6c8

    #@610
    invoke-virtual {v3}, Lb/y0;->f()Lb/k1;

    #@613
    move-result-object v3

    #@614
    invoke-virtual {v3}, Ljava/lang/Enum;->ordinal()I

    #@617
    move-result v3

    #@618
    const/4 v4, 0x5

    #@619
    if-eq v3, v4, :cond_624

    #@61b
    const/4 v4, 0x6

    #@61c
    if-eq v3, v4, :cond_621

    #@61e
    sget-object v3, Lb/r0;->a:Lb/r0;

    #@620
    goto :goto_626

    #@621
    :cond_621
    sget-object v3, Lb/r0;->c:Lb/r0;

    #@623
    goto :goto_626

    #@624
    :cond_624
    sget-object v3, Lb/r0;->b:Lb/r0;

    #@626
    :goto_626
    iput-object v3, v2, Lb/l0;->c:Lb/r0;

    #@628
    invoke-virtual {v3}, Ljava/lang/Enum;->ordinal()I

    #@62b
    move-result v3

    #@62c
    if-eqz v3, :cond_6ba

    #@62e
    const-wide/16 v4, 0x1

    #@630
    const/4 v6, 0x1

    #@631
    if-eq v3, v6, :cond_67b

    #@633
    if-ne v3, v1, :cond_675

    #@635
    iget-object v1, v2, Lb/l0;->a:Ljava/lang/Object;

    #@637
    invoke-interface {v1}, Ljava/lang/Iterable;->iterator()Ljava/util/Iterator;

    #@63a
    move-result-object v1

    #@63b
    invoke-interface {v1}, Ljava/util/Iterator;->hasNext()Z

    #@63e
    move-result v3

    #@63f
    if-nez v3, :cond_643

    #@641
    const/4 v7, 0x0

    #@642
    goto :goto_66d

    #@643
    :cond_643
    invoke-interface {v1}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@646
    move-result-object v3

    #@647
    check-cast v3, Lb/P0;

    #@649
    iget-object v3, v3, Lb/P0;->a:Lb/z0;

    #@64b
    iget-wide v6, v3, Lb/z0;->e:J

    #@64d
    invoke-static {v6, v7}, Ljava/lang/Long;->valueOf(J)Ljava/lang/Long;

    #@650
    move-result-object v3

    #@651
    :goto_651
    move-object v7, v3

    #@652
    :cond_652
    invoke-interface {v1}, Ljava/util/Iterator;->hasNext()Z

    #@655
    move-result v3

    #@656
    if-eqz v3, :cond_66d

    #@658
    invoke-interface {v1}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@65b
    move-result-object v3

    #@65c
    check-cast v3, Lb/P0;

    #@65e
    iget-object v3, v3, Lb/P0;->a:Lb/z0;

    #@660
    iget-wide v8, v3, Lb/z0;->e:J

    #@662
    invoke-static {v8, v9}, Ljava/lang/Long;->valueOf(J)Ljava/lang/Long;

    #@665
    move-result-object v3

    #@666
    invoke-virtual {v7, v3}, Ljava/lang/Long;->compareTo(Ljava/lang/Object;)I

    #@669
    move-result v6

    #@66a
    if-gez v6, :cond_652

    #@66c
    goto :goto_651

    #@66d
    :cond_66d
    :goto_66d
    if-eqz v7, :cond_673

    #@66f
    invoke-virtual {v7}, Ljava/lang/Long;->longValue()J

    #@672
    move-result-wide v4

    #@673
    :cond_673
    :goto_673
    long-to-float v10, v4

    #@674
    goto :goto_6bc

    #@675
    :cond_675
    new-instance v1, Ld/a;

    #@677
    invoke-direct {v1}, Ljava/lang/RuntimeException;-><init>()V

    #@67a
    throw v1

    #@67b
    :cond_67b
    iget-object v1, v2, Lb/l0;->a:Ljava/lang/Object;

    #@67d
    invoke-interface {v1}, Ljava/lang/Iterable;->iterator()Ljava/util/Iterator;

    #@680
    move-result-object v1

    #@681
    invoke-interface {v1}, Ljava/util/Iterator;->hasNext()Z

    #@684
    move-result v3

    #@685
    if-nez v3, :cond_689

    #@687
    const/4 v7, 0x0

    #@688
    goto :goto_6b3

    #@689
    :cond_689
    invoke-interface {v1}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@68c
    move-result-object v3

    #@68d
    check-cast v3, Lb/P0;

    #@68f
    iget-object v3, v3, Lb/P0;->a:Lb/z0;

    #@691
    iget-wide v6, v3, Lb/z0;->k:J

    #@693
    invoke-static {v6, v7}, Ljava/lang/Long;->valueOf(J)Ljava/lang/Long;

    #@696
    move-result-object v3

    #@697
    :goto_697
    move-object v7, v3

    #@698
    :cond_698
    invoke-interface {v1}, Ljava/util/Iterator;->hasNext()Z

    #@69b
    move-result v3

    #@69c
    if-eqz v3, :cond_6b3

    #@69e
    invoke-interface {v1}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@6a1
    move-result-object v3

    #@6a2
    check-cast v3, Lb/P0;

    #@6a4
    iget-object v3, v3, Lb/P0;->a:Lb/z0;

    #@6a6
    iget-wide v8, v3, Lb/z0;->k:J

    #@6a8
    invoke-static {v8, v9}, Ljava/lang/Long;->valueOf(J)Ljava/lang/Long;

    #@6ab
    move-result-object v3

    #@6ac
    invoke-virtual {v7, v3}, Ljava/lang/Long;->compareTo(Ljava/lang/Object;)I

    #@6af
    move-result v6

    #@6b0
    if-gez v6, :cond_698

    #@6b2
    goto :goto_697

    #@6b3
    :cond_6b3
    :goto_6b3
    if-eqz v7, :cond_673

    #@6b5
    invoke-virtual {v7}, Ljava/lang/Long;->longValue()J

    #@6b8
    move-result-wide v4

    #@6b9
    goto :goto_673

    #@6ba
    :cond_6ba
    const/high16 v10, 0x42c80000    # 100.0f

    #@6bc
    :goto_6bc
    const/high16 v1, 0x3f800000    # 1.0f

    #@6be
    invoke-static {v10, v1}, Ld/f;->c(FF)F

    #@6c1
    move-result v1

    #@6c2
    iput v1, v2, Lb/l0;->d:F

    #@6c4
    invoke-virtual {v2}, Landroid/widget/BaseAdapter;->notifyDataSetChanged()V

    #@6c7
    return-void

    #@6c8
    :cond_6c8
    invoke-static {v9}, Lj/d;->g(Ljava/lang/String;)V

    #@6cb
    const/4 v1, 0x0

    #@6cc
    throw v1

    #@6cd
    :cond_6cd
    const/4 v1, 0x0

    #@6ce
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@6d1
    throw v1

    #@6d2
    :cond_6d2
    const/4 v1, 0x0

    #@6d3
    invoke-static {v9}, Lj/d;->g(Ljava/lang/String;)V

    #@6d6
    throw v1

    #@6d7
    :cond_6d7
    const/4 v1, 0x0

    #@6d8
    invoke-static {v9}, Lj/d;->g(Ljava/lang/String;)V

    #@6db
    throw v1

    #@6dc
    :cond_6dc
    const/4 v1, 0x0

    #@6dd
    invoke-static {v9}, Lj/d;->g(Ljava/lang/String;)V

    #@6e0
    throw v1

    #@6e1
    :cond_6e1
    const/4 v1, 0x0

    #@6e2
    invoke-static {v9}, Lj/d;->g(Ljava/lang/String;)V

    #@6e5
    throw v1

    #@6e6
    :cond_6e6
    const/4 v1, 0x0

    #@6e7
    const-string v2, "chips"

    #@6e9
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@6ec
    throw v1

    #@6ed
    :cond_6ed
    const/4 v1, 0x0

    #@6ee
    const-string v2, "batteryCard"

    #@6f0
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@6f3
    throw v1

    #@6f4
    :cond_6f4
    const/4 v1, 0x0

    #@6f5
    const-string v2, "gpuCard"

    #@6f7
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@6fa
    throw v1

    #@6fb
    :cond_6fb
    const/4 v1, 0x0

    #@6fc
    const-string v2, "memCard"

    #@6fe
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@701
    throw v1

    #@702
    :cond_702
    move-object v1, v7

    #@703
    const-string v2, "cpuCard"

    #@705
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@708
    throw v1

    #@709
    :cond_709
    move-object v1, v7

    #@70a
    invoke-static {v9}, Lj/d;->g(Ljava/lang/String;)V

    #@70d
    throw v1

    #@70e
    :cond_70e
    move-object v1, v7

    #@70f
    invoke-static {v9}, Lj/d;->g(Ljava/lang/String;)V

    #@712
    throw v1
.end method

.method public final o()V
    .registers 17

    #@0
    move-object/from16 v0, p0

    #@2
    new-instance v1, Landroid/widget/LinearLayout;

    #@4
    invoke-direct {v1, v0}, Landroid/widget/LinearLayout;-><init>(Landroid/content/Context;)V

    #@7
    const/4 v2, 0x1

    #@8
    invoke-virtual {v1, v2}, Landroid/widget/LinearLayout;->setOrientation(I)V

    #@b
    const/high16 v3, 0x41a00000    # 20.0f

    #@d
    invoke-virtual {v0, v3}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@10
    move-result v4

    #@11
    const/high16 v5, 0x41000000    # 8.0f

    #@13
    invoke-virtual {v0, v5}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@16
    move-result v6

    #@17
    invoke-virtual {v0, v3}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@1a
    move-result v7

    #@1b
    const/4 v8, 0x0

    #@1c
    invoke-virtual {v1, v4, v6, v7, v8}, Landroid/view/View;->setPadding(IIII)V

    #@1f
    new-instance v4, Landroid/app/AlertDialog$Builder;

    #@21
    invoke-direct {v4, v0}, Landroid/app/AlertDialog$Builder;-><init>(Landroid/content/Context;)V

    #@24
    const v6, 0x7f080007

    #@27
    invoke-virtual {v4, v6}, Landroid/app/AlertDialog$Builder;->setTitle(I)Landroid/app/AlertDialog$Builder;

    #@2a
    move-result-object v4

    #@2b
    new-instance v6, Landroid/widget/ScrollView;

    #@2d
    invoke-direct {v6, v0}, Landroid/widget/ScrollView;-><init>(Landroid/content/Context;)V

    #@30
    invoke-virtual {v6, v1}, Landroid/widget/ScrollView;->addView(Landroid/view/View;)V

    #@33
    invoke-virtual {v4, v6}, Landroid/app/AlertDialog$Builder;->setView(Landroid/view/View;)Landroid/app/AlertDialog$Builder;

    #@36
    move-result-object v4

    #@37
    const/high16 v6, 0x1040000

    #@39
    const/4 v7, 0x0

    #@3a
    invoke-virtual {v4, v6, v7}, Landroid/app/AlertDialog$Builder;->setNegativeButton(ILandroid/content/DialogInterface$OnClickListener;)Landroid/app/AlertDialog$Builder;

    #@3d
    move-result-object v4

    #@3e
    invoke-virtual {v4}, Landroid/app/AlertDialog$Builder;->create()Landroid/app/AlertDialog;

    #@41
    move-result-object v4

    #@42
    iget-object v6, v0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@44
    if-eqz v6, :cond_160

    #@46
    invoke-virtual {v6}, Lb/y0;->a()Lb/a;

    #@49
    move-result-object v6

    #@4a
    new-instance v7, Ld/e;

    #@4c
    sget-object v9, Lb/a;->a:Lb/a;

    #@4e
    const v10, 0x7f080008

    #@51
    invoke-static {v10}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@54
    move-result-object v10

    #@55
    const v11, 0x7f080009

    #@58
    invoke-static {v11}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@5b
    move-result-object v11

    #@5c
    invoke-direct {v7, v9, v10, v11}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@5f
    new-instance v9, Ld/e;

    #@61
    sget-object v10, Lb/a;->b:Lb/a;

    #@63
    const v11, 0x7f080005

    #@66
    invoke-static {v11}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@69
    move-result-object v11

    #@6a
    const v12, 0x7f080006

    #@6d
    invoke-static {v12}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@70
    move-result-object v12

    #@71
    invoke-direct {v9, v10, v11, v12}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@74
    new-instance v10, Ld/e;

    #@76
    sget-object v11, Lb/a;->c:Lb/a;

    #@78
    const v12, 0x7f080003

    #@7b
    invoke-static {v12}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@7e
    move-result-object v12

    #@7f
    const v13, 0x7f080004

    #@82
    invoke-static {v13}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@85
    move-result-object v13

    #@86
    invoke-direct {v10, v11, v12, v13}, Ld/e;-><init>(Ljava/lang/Object;Ljava/lang/Object;Ljava/lang/Number;)V

    #@89
    filled-new-array {v7, v9, v10}, [Ld/e;

    #@8c
    move-result-object v7

    #@8d
    invoke-static {v7}, Le/h;->o([Ljava/lang/Object;)Ljava/util/List;

    #@90
    move-result-object v7

    #@91
    invoke-interface {v7}, Ljava/util/List;->iterator()Ljava/util/Iterator;

    #@94
    move-result-object v7

    #@95
    :goto_95
    invoke-interface {v7}, Ljava/util/Iterator;->hasNext()Z

    #@98
    move-result v9

    #@99
    if-eqz v9, :cond_157

    #@9b
    invoke-interface {v7}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@9e
    move-result-object v9

    #@9f
    check-cast v9, Ld/e;

    #@a1
    iget-object v10, v9, Ld/e;->a:Ljava/lang/Object;

    #@a3
    check-cast v10, Lb/a;

    #@a5
    iget-object v11, v9, Ld/e;->b:Ljava/lang/Object;

    #@a7
    check-cast v11, Ljava/lang/Number;

    #@a9
    invoke-virtual {v11}, Ljava/lang/Number;->intValue()I

    #@ac
    move-result v11

    #@ad
    iget-object v9, v9, Ld/e;->c:Ljava/lang/Number;

    #@af
    invoke-virtual {v9}, Ljava/lang/Number;->intValue()I

    #@b2
    move-result v9

    #@b3
    if-ne v10, v6, :cond_b7

    #@b5
    move v12, v2

    #@b6
    goto :goto_b8

    #@b7
    :cond_b7
    move v12, v8

    #@b8
    :goto_b8
    new-instance v13, Landroid/widget/LinearLayout;

    #@ba
    invoke-direct {v13, v0}, Landroid/widget/LinearLayout;-><init>(Landroid/content/Context;)V

    #@bd
    invoke-virtual {v13, v2}, Landroid/widget/LinearLayout;->setOrientation(I)V

    #@c0
    const/high16 v14, 0x41900000    # 18.0f

    #@c2
    invoke-virtual {v0, v14}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@c5
    move-result v15

    #@c6
    const/high16 v2, 0x41400000    # 12.0f

    #@c8
    invoke-virtual {v0, v2}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@cb
    move-result v2

    #@cc
    invoke-virtual {v0, v14}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@cf
    move-result v14

    #@d0
    const/high16 v5, 0x41600000    # 14.0f

    #@d2
    invoke-virtual {v0, v5}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@d5
    move-result v5

    #@d6
    invoke-virtual {v13, v15, v2, v14, v5}, Landroid/view/View;->setPadding(IIII)V

    #@d9
    if-eqz v12, :cond_ed

    #@db
    sget v2, Lb/r1;->a:I

    #@dd
    sget v2, Lb/r1;->a:I

    #@df
    const v5, 0x3e23d70a    # 0.16f

    #@e2
    invoke-static {v2, v5}, Lb/r1;->q(IF)I

    #@e5
    move-result v2

    #@e6
    sget v5, Lb/r1;->a:I

    #@e8
    invoke-static {v0, v2, v5, v3}, Lb/r1;->k(Lio/github/xtratter/droidtop/MainActivity;IIF)Landroid/graphics/drawable/GradientDrawable;

    #@eb
    move-result-object v2

    #@ec
    goto :goto_f4

    #@ed
    :cond_ed
    new-instance v2, Lb/B;

    #@ef
    const/16 v5, 0xc

    #@f1
    invoke-direct {v2, v0, v3, v8, v5}, Lb/B;-><init>(Landroid/content/Context;FII)V

    #@f4
    :goto_f4
    invoke-virtual {v13, v2}, Landroid/view/View;->setBackground(Landroid/graphics/drawable/Drawable;)V

    #@f7
    const/4 v2, 0x0

    #@f8
    invoke-static {v0, v3, v2, v2}, Lb/r1;->n(Landroid/content/Context;FFF)Landroid/graphics/drawable/RippleDrawable;

    #@fb
    move-result-object v5

    #@fc
    invoke-virtual {v13, v5}, Landroid/view/View;->setForeground(Landroid/graphics/drawable/Drawable;)V

    #@ff
    new-instance v5, Landroid/widget/TextView;

    #@101
    invoke-direct {v5, v0}, Landroid/widget/TextView;-><init>(Landroid/content/Context;)V

    #@104
    invoke-virtual {v5, v11}, Landroid/widget/TextView;->setText(I)V

    #@107
    const/high16 v11, 0x41800000    # 16.0f

    #@109
    invoke-virtual {v5, v11}, Landroid/widget/TextView;->setTextSize(F)V

    #@10c
    sget-object v11, Lb/r1;->C:Landroid/graphics/Typeface;

    #@10e
    invoke-virtual {v5, v11}, Landroid/widget/TextView;->setTypeface(Landroid/graphics/Typeface;)V

    #@111
    if-eqz v12, :cond_116

    #@113
    sget v11, Lb/r1;->a:I

    #@115
    goto :goto_118

    #@116
    :cond_116
    sget v11, Lb/r1;->n:I

    #@118
    :goto_118
    invoke-virtual {v5, v11}, Landroid/widget/TextView;->setTextColor(I)V

    #@11b
    invoke-virtual {v13, v5}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@11e
    new-instance v5, Landroid/widget/TextView;

    #@120
    invoke-direct {v5, v0}, Landroid/widget/TextView;-><init>(Landroid/content/Context;)V

    #@123
    invoke-virtual {v5, v9}, Landroid/widget/TextView;->setText(I)V

    #@126
    const/high16 v9, 0x41500000    # 13.0f

    #@128
    invoke-virtual {v5, v9}, Landroid/widget/TextView;->setTextSize(F)V

    #@12b
    sget v9, Lb/r1;->o:I

    #@12d
    invoke-virtual {v5, v9}, Landroid/widget/TextView;->setTextColor(I)V

    #@130
    const v9, 0x3f8ccccd    # 1.1f

    #@133
    invoke-virtual {v5, v2, v9}, Landroid/widget/TextView;->setLineSpacing(FF)V

    #@136
    invoke-virtual {v13, v5}, Landroid/view/ViewGroup;->addView(Landroid/view/View;)V

    #@139
    new-instance v2, Lb/u;

    #@13b
    const/4 v5, 0x2

    #@13c
    invoke-direct {v2, v4, v0, v10, v5}, Lb/u;-><init>(Ljava/lang/Object;Lio/github/xtratter/droidtop/MainActivity;Ljava/lang/Object;I)V

    #@13f
    invoke-virtual {v13, v2}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@142
    new-instance v2, Landroid/widget/LinearLayout$LayoutParams;

    #@144
    const/4 v5, -0x1

    #@145
    const/4 v9, -0x2

    #@146
    invoke-direct {v2, v5, v9}, Landroid/widget/LinearLayout$LayoutParams;-><init>(II)V

    #@149
    const/high16 v5, 0x41000000    # 8.0f

    #@14b
    invoke-virtual {v0, v5}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@14e
    move-result v9

    #@14f
    iput v9, v2, Landroid/widget/LinearLayout$LayoutParams;->bottomMargin:I

    #@151
    invoke-virtual {v1, v13, v2}, Landroid/view/ViewGroup;->addView(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V

    #@154
    const/4 v2, 0x1

    #@155
    goto/16 :goto_95

    #@157
    :cond_157
    invoke-virtual {v4}, Landroid/app/Dialog;->show()V

    #@15a
    sget v1, Lb/r1;->a:I

    #@15c
    invoke-static {v4}, Lb/r1;->d(Landroid/app/AlertDialog;)V

    #@15f
    return-void

    #@160
    :cond_160
    const-string v1, "prefs"

    #@162
    invoke-static {v1}, Lj/d;->g(Ljava/lang/String;)V

    #@165
    throw v7
.end method

.method public final onCreate(Landroid/os/Bundle;)V
    .registers 6

    #@0
    new-instance v0, Lb/y0;

    #@2
    invoke-direct {v0, p0}, Lb/y0;-><init>(Landroid/content/Context;)V

    #@5
    iput-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@7
    sget v1, Lb/r1;->a:I

    #@9
    invoke-virtual {v0}, Lb/y0;->g()Lb/p1;

    #@c
    move-result-object v0

    #@d
    invoke-static {p0, v0}, Lb/r1;->f(Landroid/content/ContextWrapper;Lb/p1;)Z

    #@10
    move-result v0

    #@11
    const/4 v1, 0x0

    #@12
    const-string v2, "prefs"

    #@14
    if-nez v0, :cond_26

    #@16
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@18
    if-eqz v0, :cond_22

    #@1a
    invoke-virtual {v0}, Lb/y0;->g()Lb/p1;

    #@1d
    move-result-object v0

    #@1e
    invoke-static {p0, v0}, Lb/r1;->a(Landroid/content/ContextWrapper;Lb/p1;)V

    #@21
    goto :goto_26

    #@22
    :cond_22
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@25
    throw v1

    #@26
    :cond_26
    :goto_26
    sget-boolean v0, Lb/r1;->e:Z

    #@28
    if-eqz v0, :cond_2e

    #@2a
    const v0, 0x7f090001

    #@2d
    goto :goto_30

    #@2e
    :cond_2e
    const/high16 v0, 0x7f090000

    #@30
    :goto_30
    invoke-virtual {p0, v0}, Landroid/content/Context;->setTheme(I)V

    #@33
    invoke-super {p0, p1}, Landroid/app/Activity;->onCreate(Landroid/os/Bundle;)V

    #@36
    sget-object p1, Lb/r1;->H:Ljava/util/HashSet;

    #@38
    invoke-virtual {p1}, Ljava/util/HashSet;->clear()V

    #@3b
    sget-object p1, Lb/W0;->a:Landroid/content/Context;

    #@3d
    invoke-static {p0}, Lb/W0;->c(Landroid/content/ContextWrapper;)V

    #@40
    sget-object p1, Lc/g;->a:Lc/f;

    #@42
    const/4 p1, 0x0

    #@43
    invoke-virtual {p0, v2, p1}, Landroid/content/Context;->getSharedPreferences(Ljava/lang/String;I)Landroid/content/SharedPreferences;

    #@46
    move-result-object p1

    #@47
    const-string v0, "getSharedPreferences(...)"

    #@49
    invoke-static {p1, v0}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@4c
    invoke-virtual {p0}, Landroid/content/Context;->getApplicationContext()Landroid/content/Context;

    #@4f
    move-result-object v0

    #@50
    sput-object p1, Lc/g;->b:Landroid/content/SharedPreferences;

    #@52
    sget v2, Landroid/os/Build$VERSION;->SDK_INT:I

    #@54
    const/16 v3, 0x1f

    #@56
    if-lt v2, v3, :cond_6d

    #@58
    invoke-static {}, Lb/v;->d()Ljava/lang/Class;

    #@5b
    move-result-object v2

    #@5c
    invoke-virtual {v0, v2}, Landroid/content/Context;->getSystemService(Ljava/lang/Class;)Ljava/lang/Object;

    #@5f
    move-result-object v0

    #@60
    invoke-static {v0}, Lb/v;->c(Ljava/lang/Object;)Landroid/os/VibratorManager;

    #@63
    move-result-object v0

    #@64
    if-eqz v0, :cond_6b

    #@66
    invoke-static {v0}, Lb/v;->b(Landroid/os/VibratorManager;)Landroid/os/Vibrator;

    #@69
    move-result-object v0

    #@6a
    goto :goto_75

    #@6b
    :cond_6b
    move-object v0, v1

    #@6c
    goto :goto_75

    #@6d
    :cond_6d
    const-class v2, Landroid/os/Vibrator;

    #@6f
    invoke-virtual {v0, v2}, Landroid/content/Context;->getSystemService(Ljava/lang/Class;)Ljava/lang/Object;

    #@72
    move-result-object v0

    #@73
    check-cast v0, Landroid/os/Vibrator;

    #@75
    :goto_75
    sput-object v0, Lc/g;->c:Landroid/os/Vibrator;

    #@77
    :try_start_77
    const-string v0, "haptics"

    #@79
    invoke-interface {p1, v0, v1}, Landroid/content/SharedPreferences;->getString(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;

    #@7c
    move-result-object v0

    #@7d
    invoke-static {v0}, Lj/d;->b(Ljava/lang/Object;)V

    #@80
    invoke-static {v0}, Lc/f;->valueOf(Ljava/lang/String;)Lc/f;

    #@83
    move-result-object v0
    :try_end_84
    .catchall {:try_start_77 .. :try_end_84} :catchall_85

    #@84
    goto :goto_8c

    #@85
    :catchall_85
    move-exception v0

    #@86
    new-instance v2, Ld/c;

    #@88
    invoke-direct {v2, v0}, Ld/c;-><init>(Ljava/lang/Throwable;)V

    #@8b
    move-object v0, v2

    #@8c
    :goto_8c
    nop

    #@8d
    instance-of v2, v0, Ld/c;

    #@8f
    if-eqz v2, :cond_93

    #@91
    sget-object v0, Lc/g;->a:Lc/f;

    #@93
    :cond_93
    check-cast v0, Lc/f;

    #@95
    sput-object v0, Lc/g;->d:Lc/f;

    #@97
    :try_start_97
    const-string v0, "haptics_engine"

    #@99
    invoke-interface {p1, v0, v1}, Landroid/content/SharedPreferences;->getString(Ljava/lang/String;Ljava/lang/String;)Ljava/lang/String;

    #@9c
    move-result-object p1

    #@9d
    invoke-static {p1}, Lj/d;->b(Ljava/lang/Object;)V

    #@a0
    invoke-static {p1}, Lc/d;->valueOf(Ljava/lang/String;)Lc/d;

    #@a3
    move-result-object p1
    :try_end_a4
    .catchall {:try_start_97 .. :try_end_a4} :catchall_a5

    #@a4
    goto :goto_ac

    #@a5
    :catchall_a5
    move-exception p1

    #@a6
    new-instance v0, Ld/c;

    #@a8
    invoke-direct {v0, p1}, Ld/c;-><init>(Ljava/lang/Throwable;)V

    #@ab
    move-object p1, v0

    #@ac
    :goto_ac
    sget-object v0, Lc/d;->a:Lc/d;

    #@ae
    instance-of v1, p1, Ld/c;

    #@b0
    if-eqz v1, :cond_b3

    #@b2
    move-object p1, v0

    #@b3
    :cond_b3
    check-cast p1, Lc/d;

    #@b5
    sput-object p1, Lc/g;->e:Lc/d;

    #@b7
    new-instance p1, Lb/h;

    #@b9
    const/16 v0, 0xc

    #@bb
    invoke-direct {p1, v0}, Lb/h;-><init>(I)V

    #@be
    sput-object p1, Lc/i;->a:Li/a;

    #@c0
    invoke-virtual {p0}, Lio/github/xtratter/droidtop/MainActivity;->h()V

    #@c3
    return-void
.end method

.method public final onResume()V
    .registers 2

    #@0
    invoke-super {p0}, Landroid/app/Activity;->onResume()V

    #@3
    iget-boolean v0, p0, Lio/github/xtratter/droidtop/MainActivity;->F:Z

    #@5
    if-eqz v0, :cond_13

    #@7
    const/4 v0, 0x0

    #@8
    iput-boolean v0, p0, Lio/github/xtratter/droidtop/MainActivity;->F:Z

    #@a
    invoke-static {p0}, Landroid/provider/Settings;->canDrawOverlays(Landroid/content/Context;)Z

    #@d
    move-result v0

    #@e
    if-eqz v0, :cond_13

    #@10
    invoke-virtual {p0}, Lio/github/xtratter/droidtop/MainActivity;->q()V

    #@13
    :cond_13
    invoke-virtual {p0}, Lio/github/xtratter/droidtop/MainActivity;->t()V

    #@16
    return-void
.end method

.method public final onStart()V
    .registers 3

    #@0
    invoke-super {p0}, Landroid/app/Activity;->onStart()V

    #@3
    new-instance v0, Lb/f;

    #@5
    const/4 v1, 0x1

    #@6
    invoke-direct {v0, p0, v1}, Lb/f;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@9
    sput-object v0, Lb/r1;->I:Lb/f;

    #@b
    sget-object v0, Lb/W0;->a:Landroid/content/Context;

    #@d
    invoke-static {p0}, Lb/W0;->a(Lb/T0;)V

    #@10
    return-void
.end method

.method public final onStop()V
    .registers 2

    #@0
    sget-object v0, Lb/W0;->a:Landroid/content/Context;

    #@2
    invoke-static {p0}, Lb/W0;->f(Lb/T0;)V

    #@5
    const/4 v0, 0x0

    #@6
    sput-object v0, Lb/r1;->I:Lb/f;

    #@8
    invoke-super {p0}, Landroid/app/Activity;->onStop()V

    #@b
    return-void
.end method

.method public final p(Z)V
    .registers 7

    #@0
    const-class v0, Landroid/view/inputmethod/InputMethodManager;

    #@2
    invoke-virtual {p0, v0}, Landroid/content/Context;->getSystemService(Ljava/lang/Class;)Ljava/lang/Object;

    #@5
    move-result-object v0

    #@6
    check-cast v0, Landroid/view/inputmethod/InputMethodManager;

    #@8
    iget-object v1, p0, Lio/github/xtratter/droidtop/MainActivity;->i:Landroid/view/View;

    #@a
    const/4 v2, 0x0

    #@b
    if-eqz v1, :cond_4f

    #@d
    const/4 v3, 0x0

    #@e
    if-eqz p1, :cond_12

    #@10
    move v4, v3

    #@11
    goto :goto_14

    #@12
    :cond_12
    const/16 v4, 0x8

    #@14
    :goto_14
    invoke-virtual {v1, v4}, Landroid/view/View;->setVisibility(I)V

    #@17
    const-string v1, "searchField"

    #@19
    if-eqz p1, :cond_32

    #@1b
    iget-object p1, p0, Lio/github/xtratter/droidtop/MainActivity;->j:Landroid/widget/EditText;

    #@1d
    if-eqz p1, :cond_2e

    #@1f
    invoke-virtual {p1}, Landroid/view/View;->requestFocus()Z

    #@22
    iget-object p1, p0, Lio/github/xtratter/droidtop/MainActivity;->j:Landroid/widget/EditText;

    #@24
    if-eqz p1, :cond_2a

    #@26
    invoke-virtual {v0, p1, v3}, Landroid/view/inputmethod/InputMethodManager;->showSoftInput(Landroid/view/View;I)Z

    #@29
    goto :goto_46

    #@2a
    :cond_2a
    invoke-static {v1}, Lj/d;->g(Ljava/lang/String;)V

    #@2d
    throw v2

    #@2e
    :cond_2e
    invoke-static {v1}, Lj/d;->g(Ljava/lang/String;)V

    #@31
    throw v2

    #@32
    :cond_32
    iget-object p1, p0, Lio/github/xtratter/droidtop/MainActivity;->j:Landroid/widget/EditText;

    #@34
    if-eqz p1, :cond_4b

    #@36
    const-string v4, ""

    #@38
    invoke-virtual {p1, v4}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@3b
    iget-object p1, p0, Lio/github/xtratter/droidtop/MainActivity;->j:Landroid/widget/EditText;

    #@3d
    if-eqz p1, :cond_47

    #@3f
    invoke-virtual {p1}, Landroid/view/View;->getWindowToken()Landroid/os/IBinder;

    #@42
    move-result-object p1

    #@43
    invoke-virtual {v0, p1, v3}, Landroid/view/inputmethod/InputMethodManager;->hideSoftInputFromWindow(Landroid/os/IBinder;I)Z

    #@46
    :goto_46
    return-void

    #@47
    :cond_47
    invoke-static {v1}, Lj/d;->g(Ljava/lang/String;)V

    #@4a
    throw v2

    #@4b
    :cond_4b
    invoke-static {v1}, Lj/d;->g(Ljava/lang/String;)V

    #@4e
    throw v2

    #@4f
    :cond_4f
    const-string p1, "searchBox"

    #@51
    invoke-static {p1}, Lj/d;->g(Ljava/lang/String;)V

    #@54
    throw v2
.end method

.method public final q()V
    .registers 4

    #@0
    const/4 v0, 0x0

    #@1
    invoke-static {p0}, Landroid/provider/Settings;->canDrawOverlays(Landroid/content/Context;)Z

    #@4
    move-result v1

    #@5
    if-nez v1, :cond_3a

    #@7
    new-instance v1, Landroid/app/AlertDialog$Builder;

    #@9
    invoke-direct {v1, p0}, Landroid/app/AlertDialog$Builder;-><init>(Landroid/content/Context;)V

    #@c
    const v2, 0x7f0800bf

    #@f
    invoke-virtual {v1, v2}, Landroid/app/AlertDialog$Builder;->setTitle(I)Landroid/app/AlertDialog$Builder;

    #@12
    move-result-object v1

    #@13
    const v2, 0x7f0800c2

    #@16
    invoke-virtual {v1, v2}, Landroid/app/AlertDialog$Builder;->setMessage(I)Landroid/app/AlertDialog$Builder;

    #@19
    move-result-object v1

    #@1a
    new-instance v2, Lb/X;

    #@1c
    invoke-direct {v2, v0, p0}, Lb/X;-><init>(ILjava/lang/Object;)V

    #@1f
    const v0, 0x7f08009f

    #@22
    invoke-virtual {v1, v0, v2}, Landroid/app/AlertDialog$Builder;->setPositiveButton(ILandroid/content/DialogInterface$OnClickListener;)Landroid/app/AlertDialog$Builder;

    #@25
    move-result-object v0

    #@26
    const/high16 v1, 0x1040000

    #@28
    const/4 v2, 0x0

    #@29
    invoke-virtual {v0, v1, v2}, Landroid/app/AlertDialog$Builder;->setNegativeButton(ILandroid/content/DialogInterface$OnClickListener;)Landroid/app/AlertDialog$Builder;

    #@2c
    move-result-object v0

    #@2d
    invoke-virtual {v0}, Landroid/app/AlertDialog$Builder;->show()Landroid/app/AlertDialog;

    #@30
    move-result-object v0

    #@31
    sget v1, Lb/r1;->a:I

    #@33
    invoke-static {v0}, Lj/d;->b(Ljava/lang/Object;)V

    #@36
    invoke-static {v0}, Lb/r1;->d(Landroid/app/AlertDialog;)V

    #@39
    return-void

    #@3a
    :cond_3a
    sget v1, Landroid/os/Build$VERSION;->SDK_INT:I

    #@3c
    const/16 v2, 0x21

    #@3e
    if-lt v1, v2, :cond_50

    #@40
    const-string v1, "android.permission.POST_NOTIFICATIONS"

    #@42
    invoke-virtual {p0, v1}, Landroid/content/Context;->checkSelfPermission(Ljava/lang/String;)I

    #@45
    move-result v2

    #@46
    if-eqz v2, :cond_50

    #@48
    filled-new-array {v1}, [Ljava/lang/String;

    #@4b
    move-result-object v1

    #@4c
    const/4 v2, 0x1

    #@4d
    invoke-virtual {p0, v1, v2}, Landroid/app/Activity;->requestPermissions([Ljava/lang/String;I)V

    #@50
    :cond_50
    sget-object v1, Lio/github/xtratter/droidtop/OverlayService;->h:Lio/github/xtratter/droidtop/OverlayService;

    #@52
    new-instance v1, Landroid/content/Intent;

    #@54
    const-class v2, Lio/github/xtratter/droidtop/OverlayService;

    #@56
    invoke-direct {v1, p0, v2}, Landroid/content/Intent;-><init>(Landroid/content/Context;Ljava/lang/Class;)V

    #@59
    invoke-virtual {p0, v1}, Landroid/content/Context;->startForegroundService(Landroid/content/Intent;)Landroid/content/ComponentName;

    #@5c
    const v1, 0x7f0800c3

    #@5f
    invoke-static {p0, v1, v0}, Landroid/widget/Toast;->makeText(Landroid/content/Context;II)Landroid/widget/Toast;

    #@62
    move-result-object v0

    #@63
    invoke-virtual {v0}, Landroid/widget/Toast;->show()V

    #@66
    return-void
.end method

.method public final r(Lb/p1;)V
    .registers 5

    #@0
    invoke-virtual {p0}, Landroid/content/Context;->getApplicationContext()Landroid/content/Context;

    #@3
    move-result-object v0

    #@4
    iget v1, p1, Lb/p1;->a:I

    #@6
    invoke-virtual {p0, v1}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@9
    move-result-object v1

    #@a
    filled-new-array {v1}, [Ljava/lang/Object;

    #@d
    move-result-object v1

    #@e
    const v2, 0x7f080118

    #@11
    invoke-virtual {p0, v2, v1}, Landroid/content/Context;->getString(I[Ljava/lang/Object;)Ljava/lang/String;

    #@14
    move-result-object v1

    #@15
    const/4 v2, 0x0

    #@16
    invoke-static {v0, v1, v2}, Landroid/widget/Toast;->makeText(Landroid/content/Context;Ljava/lang/CharSequence;I)Landroid/widget/Toast;

    #@19
    move-result-object v0

    #@1a
    invoke-virtual {v0}, Landroid/widget/Toast;->show()V

    #@1d
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@1f
    if-eqz v0, :cond_31

    #@21
    invoke-virtual {v0}, Lb/y0;->g()Lb/p1;

    #@24
    move-result-object v0

    #@25
    if-eq p1, v0, :cond_30

    #@27
    new-instance v0, Lb/d0;

    #@29
    const/4 v1, 0x0

    #@2a
    invoke-direct {v0, p0, p1, v1}, Lb/d0;-><init>(Lio/github/xtratter/droidtop/MainActivity;Lb/p1;I)V

    #@2d
    invoke-virtual {p0, v0}, Lio/github/xtratter/droidtop/MainActivity;->e(Li/a;)V

    #@30
    :cond_30
    return-void

    #@31
    :cond_31
    const-string p1, "prefs"

    #@33
    invoke-static {p1}, Lj/d;->g(Ljava/lang/String;)V

    #@36
    const/4 p1, 0x0

    #@37
    throw p1
.end method

.method public final s()V
    .registers 7

    #@0
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->A:Lb/F;

    #@2
    const/4 v1, 0x0

    #@3
    const-string v2, "header"

    #@5
    if-eqz v0, :cond_9c

    #@7
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@9
    const-string v4, "prefs"

    #@b
    if-eqz v3, :cond_98

    #@d
    invoke-virtual {v3}, Lb/y0;->f()Lb/k1;

    #@10
    move-result-object v3

    #@11
    invoke-virtual {v0, v3}, Lb/F;->setSort(Lb/k1;)V

    #@14
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->A:Lb/F;

    #@16
    if-eqz v0, :cond_94

    #@18
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@1a
    if-eqz v3, :cond_90

    #@1c
    invoke-virtual {v3}, Lb/y0;->d()Z

    #@1f
    move-result v3

    #@20
    invoke-virtual {v0, v3}, Lb/F;->setAsc(Z)V

    #@23
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->A:Lb/F;

    #@25
    if-eqz v0, :cond_8c

    #@27
    invoke-virtual {v0}, Landroid/view/View;->invalidate()V

    #@2a
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->z:Lb/l1;

    #@2c
    const-string v2, "sortBar"

    #@2e
    if-eqz v0, :cond_88

    #@30
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@32
    if-eqz v3, :cond_84

    #@34
    invoke-virtual {v3}, Lb/y0;->f()Lb/k1;

    #@37
    move-result-object v3

    #@38
    invoke-virtual {v0, v3}, Lb/l1;->setSort(Lb/k1;)V

    #@3b
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->z:Lb/l1;

    #@3d
    if-eqz v0, :cond_80

    #@3f
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@41
    if-eqz v3, :cond_7c

    #@43
    invoke-virtual {v3}, Lb/y0;->d()Z

    #@46
    move-result v3

    #@47
    invoke-virtual {v0, v3}, Lb/l1;->setAsc(Z)V

    #@4a
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->z:Lb/l1;

    #@4c
    if-eqz v0, :cond_78

    #@4e
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->a:Lb/y0;

    #@50
    if-eqz v3, :cond_74

    #@52
    sget-object v4, Lb/y0;->x:[Lj/f;

    #@54
    const/16 v5, 0xb

    #@56
    aget-object v4, v4, v5

    #@58
    iget-object v3, v3, Lb/y0;->m:Lb/w0;

    #@5a
    invoke-virtual {v3, v4}, Lb/w0;->b(Lj/f;)Ljava/lang/Boolean;

    #@5d
    move-result-object v3

    #@5e
    invoke-virtual {v3}, Ljava/lang/Boolean;->booleanValue()Z

    #@61
    move-result v3

    #@62
    invoke-virtual {v0, v3}, Lb/l1;->setTree(Z)V

    #@65
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->z:Lb/l1;

    #@67
    if-eqz v0, :cond_70

    #@69
    invoke-virtual {v0}, Landroid/view/View;->requestLayout()V

    #@6c
    invoke-virtual {v0}, Landroid/view/View;->invalidate()V

    #@6f
    return-void

    #@70
    :cond_70
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@73
    throw v1

    #@74
    :cond_74
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@77
    throw v1

    #@78
    :cond_78
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@7b
    throw v1

    #@7c
    :cond_7c
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@7f
    throw v1

    #@80
    :cond_80
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@83
    throw v1

    #@84
    :cond_84
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@87
    throw v1

    #@88
    :cond_88
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@8b
    throw v1

    #@8c
    :cond_8c
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@8f
    throw v1

    #@90
    :cond_90
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@93
    throw v1

    #@94
    :cond_94
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@97
    throw v1

    #@98
    :cond_98
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@9b
    throw v1

    #@9c
    :cond_9c
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@9f
    throw v1
.end method

.method public final t()V
    .registers 7

    #@0
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->g:Landroid/widget/ImageButton;

    #@2
    const/4 v1, 0x0

    #@3
    const-string v2, "btnPause"

    #@5
    if-eqz v0, :cond_7e

    #@7
    iget-boolean v3, p0, Lio/github/xtratter/droidtop/MainActivity;->D:Z

    #@9
    if-eqz v3, :cond_f

    #@b
    const v3, 0x7f020005

    #@e
    goto :goto_12

    #@f
    :cond_f
    const v3, 0x7f020004

    #@12
    :goto_12
    invoke-virtual {v0, v3}, Landroid/widget/ImageView;->setImageResource(I)V

    #@15
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->g:Landroid/widget/ImageButton;

    #@17
    if-eqz v0, :cond_7a

    #@19
    iget-boolean v2, p0, Lio/github/xtratter/droidtop/MainActivity;->D:Z

    #@1b
    if-eqz v2, :cond_21

    #@1d
    const v2, 0x7f0800da

    #@20
    goto :goto_24

    #@21
    :cond_21
    const v2, 0x7f0800ca

    #@24
    :goto_24
    invoke-virtual {p0, v2}, Landroid/content/Context;->getString(I)Ljava/lang/String;

    #@27
    move-result-object v2

    #@28
    invoke-virtual {v0, v2}, Landroid/view/View;->setContentDescription(Ljava/lang/CharSequence;)V

    #@2b
    sget-object v0, Lio/github/xtratter/droidtop/OverlayService;->h:Lio/github/xtratter/droidtop/OverlayService;

    #@2d
    const/4 v2, 0x0

    #@2e
    if-eqz v0, :cond_32

    #@30
    const/4 v0, 0x1

    #@31
    goto :goto_33

    #@32
    :cond_32
    move v0, v2

    #@33
    :goto_33
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->h:Landroid/widget/ImageButton;

    #@35
    const-string v4, "btnOverlay"

    #@37
    if-eqz v3, :cond_76

    #@39
    if-eqz v0, :cond_3e

    #@3b
    sget v5, Lb/r1;->q:I

    #@3d
    goto :goto_40

    #@3e
    :cond_3e
    sget v5, Lb/r1;->n:I

    #@40
    :goto_40
    invoke-static {v5}, Landroid/content/res/ColorStateList;->valueOf(I)Landroid/content/res/ColorStateList;

    #@43
    move-result-object v5

    #@44
    invoke-virtual {v3, v5}, Landroid/widget/ImageView;->setImageTintList(Landroid/content/res/ColorStateList;)V

    #@47
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->h:Landroid/widget/ImageButton;

    #@49
    if-eqz v3, :cond_72

    #@4b
    if-eqz v0, :cond_56

    #@4d
    sget v0, Lb/r1;->a:I

    #@4f
    const/16 v1, 0xc

    #@51
    invoke-static {p0, v0, v2, v1}, Lb/r1;->l(Lio/github/xtratter/droidtop/MainActivity;III)Landroid/graphics/drawable/GradientDrawable;

    #@54
    move-result-object v0

    #@55
    goto :goto_6e

    #@56
    :cond_56
    const v0, 0x101045c

    #@59
    filled-new-array {v0}, [I

    #@5c
    move-result-object v0

    #@5d
    invoke-virtual {p0, v0}, Landroid/content/Context;->obtainStyledAttributes([I)Landroid/content/res/TypedArray;

    #@60
    move-result-object v0

    #@61
    const-string v1, "obtainStyledAttributes(...)"

    #@63
    invoke-static {v0, v1}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@66
    invoke-virtual {v0, v2}, Landroid/content/res/TypedArray;->getDrawable(I)Landroid/graphics/drawable/Drawable;

    #@69
    move-result-object v1

    #@6a
    invoke-virtual {v0}, Landroid/content/res/TypedArray;->recycle()V

    #@6d
    move-object v0, v1

    #@6e
    :goto_6e
    invoke-virtual {v3, v0}, Landroid/view/View;->setBackground(Landroid/graphics/drawable/Drawable;)V

    #@71
    return-void

    #@72
    :cond_72
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@75
    throw v1

    #@76
    :cond_76
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@79
    throw v1

    #@7a
    :cond_7a
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@7d
    throw v1

    #@7e
    :cond_7e
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@81
    throw v1
.end method

.method public final u()V
    .registers 7

    #@0
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->l:Lc/b;

    #@2
    const/4 v1, 0x0

    #@3
    const-string v2, "edges"

    #@5
    if-eqz v0, :cond_d4

    #@7
    iget-object v3, p0, Lio/github/xtratter/droidtop/MainActivity;->d:Landroid/view/View;

    #@9
    const-string v4, "topBar"

    #@b
    if-eqz v3, :cond_d0

    #@d
    invoke-virtual {v3}, Landroid/view/View;->getHeight()I

    #@10
    move-result v3

    #@11
    const/high16 v5, 0x42200000    # 40.0f

    #@13
    invoke-virtual {p0, v5}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@16
    move-result v5

    #@17
    add-int/2addr v5, v3

    #@18
    invoke-virtual {v0, v5}, Lc/b;->setTopBand(I)V

    #@1b
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->l:Lc/b;

    #@1d
    if-eqz v0, :cond_cc

    #@1f
    const/high16 v3, 0x42600000    # 56.0f

    #@21
    invoke-virtual {p0, v3}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@24
    move-result v3

    #@25
    invoke-virtual {v0, v3}, Lc/b;->setTopRamp(I)V

    #@28
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->l:Lc/b;

    #@2a
    if-eqz v0, :cond_c8

    #@2c
    iget v3, p0, Lio/github/xtratter/droidtop/MainActivity;->H:I

    #@2e
    const/high16 v5, 0x42400000    # 48.0f

    #@30
    invoke-virtual {p0, v5}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@33
    move-result v5

    #@34
    add-int/2addr v5, v3

    #@35
    invoke-virtual {v0, v5}, Lc/b;->setBottomBand(I)V

    #@38
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->l:Lc/b;

    #@3a
    if-eqz v0, :cond_c4

    #@3c
    invoke-virtual {v0}, Landroid/view/View;->invalidate()V

    #@3f
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->d:Landroid/view/View;

    #@41
    if-eqz v0, :cond_c0

    #@43
    invoke-virtual {v0}, Landroid/view/View;->getHeight()I

    #@46
    move-result v0

    #@47
    const/high16 v2, 0x41e00000    # 28.0f

    #@49
    invoke-virtual {p0, v2}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@4c
    move-result v2

    #@4d
    add-int/2addr v2, v0

    #@4e
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->k:Landroid/view/View;

    #@50
    const-string v3, "topScrim"

    #@52
    if-eqz v0, :cond_bc

    #@54
    invoke-virtual {v0}, Landroid/view/View;->getLayoutParams()Landroid/view/ViewGroup$LayoutParams;

    #@57
    move-result-object v0

    #@58
    iget v0, v0, Landroid/view/ViewGroup$LayoutParams;->height:I

    #@5a
    if-eq v0, v2, :cond_6d

    #@5c
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->k:Landroid/view/View;

    #@5e
    if-eqz v0, :cond_69

    #@60
    new-instance v3, Lb/f0;

    #@62
    invoke-direct {v3, p0, v2}, Lb/f0;-><init>(Lio/github/xtratter/droidtop/MainActivity;I)V

    #@65
    invoke-virtual {v0, v3}, Landroid/view/View;->post(Ljava/lang/Runnable;)Z

    #@68
    goto :goto_6d

    #@69
    :cond_69
    invoke-static {v3}, Lj/d;->g(Ljava/lang/String;)V

    #@6c
    throw v1

    #@6d
    :cond_6d
    :goto_6d
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->d:Landroid/view/View;

    #@6f
    if-eqz v0, :cond_b8

    #@71
    invoke-virtual {v0}, Landroid/view/View;->getHeight()I

    #@74
    move-result v0

    #@75
    const/high16 v2, 0x41200000    # 10.0f

    #@77
    invoke-virtual {p0, v2}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@7a
    move-result v2

    #@7b
    add-int/2addr v2, v0

    #@7c
    iget v0, p0, Lio/github/xtratter/droidtop/MainActivity;->H:I

    #@7e
    const/high16 v3, 0x41800000    # 16.0f

    #@80
    invoke-virtual {p0, v3}, Lio/github/xtratter/droidtop/MainActivity;->j(F)I

    #@83
    move-result v3

    #@84
    add-int/2addr v3, v0

    #@85
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->e:Landroid/widget/LinearLayout;

    #@87
    if-eqz v0, :cond_b2

    #@89
    invoke-virtual {v0}, Landroid/view/View;->getPaddingTop()I

    #@8c
    move-result v0

    #@8d
    const-string v4, "list"

    #@8f
    if-ne v0, v2, :cond_a0

    #@91
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->c:Landroid/widget/ListView;

    #@93
    if-eqz v0, :cond_9c

    #@95
    invoke-virtual {v0}, Landroid/view/View;->getPaddingBottom()I

    #@98
    move-result v0

    #@99
    if-eq v0, v3, :cond_ad

    #@9b
    goto :goto_a0

    #@9c
    :cond_9c
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@9f
    throw v1

    #@a0
    :cond_a0
    :goto_a0
    iget-object v0, p0, Lio/github/xtratter/droidtop/MainActivity;->c:Landroid/widget/ListView;

    #@a2
    if-eqz v0, :cond_ae

    #@a4
    new-instance v1, Lb/g0;

    #@a6
    const/4 v4, 0x0

    #@a7
    invoke-direct {v1, p0, v2, v3, v4}, Lb/g0;-><init>(Ljava/lang/Object;III)V

    #@aa
    invoke-virtual {v0, v1}, Landroid/view/View;->post(Ljava/lang/Runnable;)Z

    #@ad
    :cond_ad
    return-void

    #@ae
    :cond_ae
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@b1
    throw v1

    #@b2
    :cond_b2
    const-string v0, "headerBox"

    #@b4
    invoke-static {v0}, Lj/d;->g(Ljava/lang/String;)V

    #@b7
    throw v1

    #@b8
    :cond_b8
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@bb
    throw v1

    #@bc
    :cond_bc
    invoke-static {v3}, Lj/d;->g(Ljava/lang/String;)V

    #@bf
    throw v1

    #@c0
    :cond_c0
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@c3
    throw v1

    #@c4
    :cond_c4
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@c7
    throw v1

    #@c8
    :cond_c8
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@cb
    throw v1

    #@cc
    :cond_cc
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@cf
    throw v1

    #@d0
    :cond_d0
    invoke-static {v4}, Lj/d;->g(Ljava/lang/String;)V

    #@d3
    throw v1

    #@d4
    :cond_d4
    invoke-static {v2}, Lj/d;->g(Ljava/lang/String;)V

    #@d7
    throw v1
.end method
