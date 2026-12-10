.class public abstract Le/o;
.super Ljava/lang/Object;
.source "SourceFile"


# static fields
.field public static final a:Le/m;

.field public static final b:I

.field public static c:LE/g;

.field public static d:LE/g;

.field public static e:Ljava/lang/Boolean;

.field public static f:Z

.field public static final g:Lo/c;

.field public static final h:Ljava/lang/Object;

.field public static final i:Ljava/lang/Object;


# direct methods
.method static constructor <clinit>()V
    .registers 2

    #@0
    .line 1
    new-instance v0, Le/m;

    .line 2
    #@2
    .line 3
    new-instance v1, Le/n;

    .line 4
    #@4
    .line 5
    invoke-direct {v1}, Ljava/lang/Object;-><init>()V

    .line 6
    .line 7
    #@7
    .line 8
    invoke-direct {v0, v1}, Le/m;-><init>(Le/n;)V

    .line 9
    .line 10
    #@a
    .line 11
    sput-object v0, Le/o;->a:Le/m;

    .line 12
    #@c
    .line 13
    const/16 v0, -0x64

    .line 14
    #@e
    .line 15
    sput v0, Le/o;->b:I

    .line 16
    #@10
    .line 17
    const/4 v0, 0x0

    #@11
    .line 18
    sput-object v0, Le/o;->c:LE/g;

    .line 19
    #@13
    .line 20
    sput-object v0, Le/o;->d:LE/g;

    .line 21
    #@15
    .line 22
    sput-object v0, Le/o;->e:Ljava/lang/Boolean;

    .line 23
    #@17
    .line 24
    const/4 v0, 0x0

    #@18
    .line 25
    sput-boolean v0, Le/o;->f:Z

    .line 26
    #@1a
    .line 27
    new-instance v1, Lo/c;

    .line 28
    #@1c
    .line 29
    invoke-direct {v1, v0}, Lo/c;-><init>(I)V

    .line 30
    .line 31
    #@1f
    .line 32
    sput-object v1, Le/o;->g:Lo/c;

    .line 33
    #@21
    .line 34
    new-instance v0, Ljava/lang/Object;

    .line 35
    #@23
    .line 36
    invoke-direct {v0}, Ljava/lang/Object;-><init>()V

    .line 37
    .line 38
    #@26
    .line 39
    sput-object v0, Le/o;->h:Ljava/lang/Object;

    .line 40
    #@28
    .line 41
    new-instance v0, Ljava/lang/Object;

    .line 42
    #@2a
    .line 43
    invoke-direct {v0}, Ljava/lang/Object;-><init>()V

    .line 44
    .line 45
    #@2d
    .line 46
    sput-object v0, Le/o;->i:Ljava/lang/Object;

    .line 47
    #@2f
    .line 48
    return-void
.end method

.method public static c(Landroid/content/Context;)Z
    .registers 5

    #@0
    .line 1
    sget-object v0, Le/o;->e:Ljava/lang/Boolean;

    .line 2
    #@2
    .line 3
    if-nez v0, :cond_40

    .line 4
    #@4
    .line 5
    :try_start_4
    sget v0, Landroidx/appcompat/app/AppLocalesMetadataHolderService;->a:I

    .line 6
    #@6
    .line 7
    sget v0, Landroid/os/Build$VERSION;->SDK_INT:I

    .line 8
    #@8
    .line 9
    const/16 v1, 0x18

    .line 10
    #@a
    .line 11
    if-lt v0, v1, :cond_13

    .line 12
    #@c
    .line 13
    invoke-static {}, Le/E;->a()I

    .line 14
    .line 15
    #@f
    .line 16
    move-result v0

    #@10
    .line 17
    or-int/lit16 v0, v0, 0x80

    .line 18
    #@12
    .line 19
    goto :goto_15

    #@13
    .line 20
    :cond_13
    const/16 v0, 0x280

    .line 21
    #@15
    .line 22
    :goto_15
    invoke-virtual {p0}, Landroid/content/Context;->getPackageManager()Landroid/content/pm/PackageManager;

    .line 23
    .line 24
    #@18
    .line 25
    move-result-object v1

    #@19
    .line 26
    new-instance v2, Landroid/content/ComponentName;

    .line 27
    #@1b
    .line 28
    const-class v3, Landroidx/appcompat/app/AppLocalesMetadataHolderService;

    .line 29
    #@1d
    .line 30
    invoke-direct {v2, p0, v3}, Landroid/content/ComponentName;-><init>(Landroid/content/Context;Ljava/lang/Class;)V

    .line 31
    .line 32
    #@20
    .line 33
    invoke-virtual {v1, v2, v0}, Landroid/content/pm/PackageManager;->getServiceInfo(Landroid/content/ComponentName;I)Landroid/content/pm/ServiceInfo;

    .line 34
    .line 35
    #@23
    .line 36
    move-result-object p0

    #@24
    .line 37
    iget-object p0, p0, Landroid/content/pm/ServiceInfo;->metaData:Landroid/os/Bundle;

    .line 38
    #@26
    .line 39
    if-eqz p0, :cond_40

    .line 40
    #@28
    .line 41
    const-string v0, "autoStoreLocales"

    .line 42
    #@2a
    .line 43
    invoke-virtual {p0, v0}, Landroid/os/BaseBundle;->getBoolean(Ljava/lang/String;)Z

    .line 44
    .line 45
    #@2d
    .line 46
    move-result p0

    #@2e
    .line 47
    invoke-static {p0}, Ljava/lang/Boolean;->valueOf(Z)Ljava/lang/Boolean;

    .line 48
    .line 49
    #@31
    .line 50
    move-result-object p0

    #@32
    .line 51
    sput-object p0, Le/o;->e:Ljava/lang/Boolean;
    :try_end_34
    .catch Landroid/content/pm/PackageManager$NameNotFoundException; {:try_start_4 .. :try_end_34} :catch_35

    .line 52
    #@34
    .line 53
    goto :goto_40

    #@35
    .line 54
    :catch_35
    const-string p0, "AppCompatDelegate"

    .line 55
    #@37
    .line 56
    const-string v0, "Checking for metadata for AppLocalesMetadataHolderService : Service not found"

    .line 57
    #@39
    .line 58
    invoke-static {p0, v0}, Landroid/util/Log;->d(Ljava/lang/String;Ljava/lang/String;)I

    .line 59
    .line 60
    #@3c
    .line 61
    sget-object p0, Ljava/lang/Boolean;->FALSE:Ljava/lang/Boolean;

    .line 62
    #@3e
    .line 63
    sput-object p0, Le/o;->e:Ljava/lang/Boolean;

    .line 64
    #@40
    .line 65
    :cond_40
    :goto_40
    sget-object p0, Le/o;->e:Ljava/lang/Boolean;

    .line 66
    #@42
    .line 67
    invoke-virtual {p0}, Ljava/lang/Boolean;->booleanValue()Z

    .line 68
    .line 69
    #@45
    .line 70
    move-result p0

    #@46
    .line 71
    return p0
.end method

.method public static f(Le/o;)V
    .registers 4

    #@0
    .line 1
    sget-object v0, Le/o;->h:Ljava/lang/Object;

    .line 2
    #@2
    .line 3
    monitor-enter v0

    #@3
    .line 4
    :try_start_3
    sget-object v1, Le/o;->g:Lo/c;

    .line 5
    #@5
    .line 6
    invoke-virtual {v1}, Lo/c;->iterator()Ljava/util/Iterator;

    .line 7
    .line 8
    #@8
    .line 9
    move-result-object v1

    #@9
    .line 10
    :cond_9
    :goto_9
    invoke-interface {v1}, Ljava/util/Iterator;->hasNext()Z

    .line 11
    .line 12
    #@c
    .line 13
    move-result v2

    #@d
    .line 14
    if-eqz v2, :cond_25

    .line 15
    #@f
    .line 16
    invoke-interface {v1}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    .line 17
    .line 18
    #@12
    .line 19
    move-result-object v2

    #@13
    .line 20
    check-cast v2, Ljava/lang/ref/WeakReference;

    .line 21
    #@15
    .line 22
    invoke-virtual {v2}, Ljava/lang/ref/Reference;->get()Ljava/lang/Object;

    .line 23
    .line 24
    #@18
    .line 25
    move-result-object v2

    #@19
    .line 26
    check-cast v2, Le/o;

    .line 27
    #@1b
    .line 28
    if-eq v2, p0, :cond_1f

    .line 29
    #@1d
    .line 30
    if-nez v2, :cond_9

    .line 31
    #@1f
    .line 32
    :cond_1f
    invoke-interface {v1}, Ljava/util/Iterator;->remove()V

    .line 33
    .line 34
    #@22
    .line 35
    goto :goto_9

    #@23
    .line 36
    :catchall_23
    move-exception p0

    #@24
    .line 37
    goto :goto_27

    #@25
    .line 38
    :cond_25
    monitor-exit v0

    #@26
    .line 39
    return-void

    #@27
    .line 40
    :goto_27
    monitor-exit v0
    :try_end_28
    .catchall {:try_start_3 .. :try_end_28} :catchall_23

    #@28
    .line 41
    throw p0
.end method


# virtual methods
.method public abstract a()V
.end method

.method public abstract b()V
.end method

.method public abstract d()V
.end method

.method public abstract e()V
.end method

.method public abstract g(I)Z
.end method

.method public abstract h(I)V
.end method

.method public abstract i(Landroid/view/View;)V
.end method

.method public abstract j(Landroid/view/View;Landroid/view/ViewGroup$LayoutParams;)V
.end method

.method public abstract k(Ljava/lang/CharSequence;)V
.end method
