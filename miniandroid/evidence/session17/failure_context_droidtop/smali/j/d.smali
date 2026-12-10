.class public abstract Lj/d;
.super Ljava/lang/Object;
.source "SourceFile"


# static fields
.field public static final a:[Ljava/lang/Object;


# direct methods
.method static constructor <clinit>()V
    .registers 1

    #@0
    const/4 v0, 0x0

    #@1
    new-array v0, v0, [Ljava/lang/Object;

    #@3
    sput-object v0, Lj/d;->a:[Ljava/lang/Object;

    #@5
    return-void
.end method

.method public static a(Ljava/lang/Object;Ljava/lang/Object;)Z
    .registers 2

    #@0
    if-nez p0, :cond_8

    #@2
    if-nez p1, :cond_6

    #@4
    const/4 p0, 0x1

    #@5
    goto :goto_c

    #@6
    :cond_6
    const/4 p0, 0x0

    #@7
    goto :goto_c

    #@8
    :cond_8
    invoke-virtual {p0, p1}, Ljava/lang/Object;->equals(Ljava/lang/Object;)Z

    #@b
    move-result p0

    #@c
    :goto_c
    return p0
.end method

.method public static b(Ljava/lang/Object;)V
    .registers 1

    #@0
    if-eqz p0, :cond_3

    #@2
    return-void

    #@3
    :cond_3
    new-instance p0, Ljava/lang/NullPointerException;

    #@5
    invoke-direct {p0}, Ljava/lang/NullPointerException;-><init>()V

    #@8
    invoke-static {p0}, Lj/d;->f(Ljava/lang/RuntimeException;)V

    #@b
    throw p0
.end method

.method public static c(Ljava/lang/Object;Ljava/lang/String;)V
    .registers 2

    #@0
    if-eqz p0, :cond_3

    #@2
    return-void

    #@3
    :cond_3
    new-instance p0, Ljava/lang/NullPointerException;

    #@5
    invoke-direct {p0, p1}, Ljava/lang/NullPointerException;-><init>(Ljava/lang/String;)V

    #@8
    invoke-static {p0}, Lj/d;->f(Ljava/lang/RuntimeException;)V

    #@b
    throw p0
.end method

.method public static d(Ljava/lang/Object;Ljava/lang/String;)V
    .registers 3

    #@0
    if-eqz p0, :cond_3

    #@2
    return-void

    #@3
    :cond_3
    new-instance p0, Ljava/lang/NullPointerException;

    #@5
    const-string v0, " must not be null"

    #@7
    invoke-virtual {p1, v0}, Ljava/lang/String;->concat(Ljava/lang/String;)Ljava/lang/String;

    #@a
    move-result-object p1

    #@b
    invoke-direct {p0, p1}, Ljava/lang/NullPointerException;-><init>(Ljava/lang/String;)V

    #@e
    invoke-static {p0}, Lj/d;->f(Ljava/lang/RuntimeException;)V

    #@11
    throw p0
.end method

.method public static e(Ljava/lang/Object;Ljava/lang/String;)V
    .registers 6

    #@0
    if-nez p0, :cond_60

    #@2
    new-instance p0, Ljava/lang/NullPointerException;

    #@4
    invoke-static {}, Ljava/lang/Thread;->currentThread()Ljava/lang/Thread;

    #@7
    move-result-object v0

    #@8
    invoke-virtual {v0}, Ljava/lang/Thread;->getStackTrace()[Ljava/lang/StackTraceElement;

    #@b
    move-result-object v0

    #@c
    const-class v1, Lj/d;

    #@e
    invoke-virtual {v1}, Ljava/lang/Class;->getName()Ljava/lang/String;

    #@11
    move-result-object v1

    #@12
    const/4 v2, 0x0

    #@13
    :goto_13
    aget-object v3, v0, v2

    #@15
    invoke-virtual {v3}, Ljava/lang/StackTraceElement;->getClassName()Ljava/lang/String;

    #@18
    move-result-object v3

    #@19
    invoke-virtual {v3, v1}, Ljava/lang/String;->equals(Ljava/lang/Object;)Z

    #@1c
    move-result v3

    #@1d
    if-nez v3, :cond_22

    #@1f
    add-int/lit8 v2, v2, 0x1

    #@21
    goto :goto_13

    #@22
    :cond_22
    :goto_22
    aget-object v3, v0, v2

    #@24
    invoke-virtual {v3}, Ljava/lang/StackTraceElement;->getClassName()Ljava/lang/String;

    #@27
    move-result-object v3

    #@28
    invoke-virtual {v3, v1}, Ljava/lang/String;->equals(Ljava/lang/Object;)Z

    #@2b
    move-result v3

    #@2c
    if-eqz v3, :cond_31

    #@2e
    add-int/lit8 v2, v2, 0x1

    #@30
    goto :goto_22

    #@31
    :cond_31
    aget-object v0, v0, v2

    #@33
    invoke-virtual {v0}, Ljava/lang/StackTraceElement;->getClassName()Ljava/lang/String;

    #@36
    move-result-object v1

    #@37
    invoke-virtual {v0}, Ljava/lang/StackTraceElement;->getMethodName()Ljava/lang/String;

    #@3a
    move-result-object v0

    #@3b
    new-instance v2, Ljava/lang/StringBuilder;

    #@3d
    const-string v3, "Parameter specified as non-null is null: method "

    #@3f
    invoke-direct {v2, v3}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    #@42
    invoke-virtual {v2, v1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@45
    const-string v1, "."

    #@47
    invoke-virtual {v2, v1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@4a
    invoke-virtual {v2, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@4d
    const-string v0, ", parameter "

    #@4f
    invoke-virtual {v2, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@52
    invoke-virtual {v2, p1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@55
    invoke-virtual {v2}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@58
    move-result-object p1

    #@59
    invoke-direct {p0, p1}, Ljava/lang/NullPointerException;-><init>(Ljava/lang/String;)V

    #@5c
    invoke-static {p0}, Lj/d;->f(Ljava/lang/RuntimeException;)V

    #@5f
    throw p0

    #@60
    :cond_60
    return-void
.end method

.method public static f(Ljava/lang/RuntimeException;)V
    .registers 7

    #@0
    const-class v0, Lj/d;

    #@2
    invoke-virtual {v0}, Ljava/lang/Class;->getName()Ljava/lang/String;

    #@5
    move-result-object v0

    #@6
    invoke-virtual {p0}, Ljava/lang/Throwable;->getStackTrace()[Ljava/lang/StackTraceElement;

    #@9
    move-result-object v1

    #@a
    array-length v2, v1

    #@b
    const/4 v3, -0x1

    #@c
    const/4 v4, 0x0

    #@d
    :goto_d
    if-ge v4, v2, :cond_1f

    #@f
    aget-object v5, v1, v4

    #@11
    invoke-virtual {v5}, Ljava/lang/StackTraceElement;->getClassName()Ljava/lang/String;

    #@14
    move-result-object v5

    #@15
    invoke-virtual {v0, v5}, Ljava/lang/String;->equals(Ljava/lang/Object;)Z

    #@18
    move-result v5

    #@19
    if-eqz v5, :cond_1c

    #@1b
    move v3, v4

    #@1c
    :cond_1c
    add-int/lit8 v4, v4, 0x1

    #@1e
    goto :goto_d

    #@1f
    :cond_1f
    add-int/lit8 v3, v3, 0x1

    #@21
    invoke-static {v1, v3, v2}, Ljava/util/Arrays;->copyOfRange([Ljava/lang/Object;II)[Ljava/lang/Object;

    #@24
    move-result-object v0

    #@25
    check-cast v0, [Ljava/lang/StackTraceElement;

    #@27
    invoke-virtual {p0, v0}, Ljava/lang/Throwable;->setStackTrace([Ljava/lang/StackTraceElement;)V

    #@2a
    return-void
.end method

.method public static g(Ljava/lang/String;)V
    .registers 3

    #@0
    new-instance v0, Ljava/lang/StringBuilder;

    #@2
    const-string v1, "lateinit property "

    #@4
    invoke-direct {v0, v1}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    #@7
    invoke-virtual {v0, p0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@a
    const-string p0, " has not been initialized"

    #@c
    invoke-virtual {v0, p0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@f
    invoke-virtual {v0}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@12
    move-result-object p0

    #@13
    new-instance v0, Ld/a;

    #@15
    invoke-direct {v0, p0}, Ljava/lang/RuntimeException;-><init>(Ljava/lang/String;)V

    #@18
    invoke-static {v0}, Lj/d;->f(Ljava/lang/RuntimeException;)V

    #@1b
    throw v0
.end method

.method public static final h(Ljava/util/Collection;)[Ljava/lang/Object;
    .registers 6

    #@0
    invoke-interface {p0}, Ljava/util/Collection;->size()I

    #@3
    move-result v0

    #@4
    sget-object v1, Lj/d;->a:[Ljava/lang/Object;

    #@6
    if-nez v0, :cond_9

    #@8
    goto :goto_58

    #@9
    :cond_9
    invoke-interface {p0}, Ljava/util/Collection;->iterator()Ljava/util/Iterator;

    #@c
    move-result-object p0

    #@d
    invoke-interface {p0}, Ljava/util/Iterator;->hasNext()Z

    #@10
    move-result v2

    #@11
    if-nez v2, :cond_14

    #@13
    goto :goto_58

    #@14
    :cond_14
    new-array v0, v0, [Ljava/lang/Object;

    #@16
    const/4 v1, 0x0

    #@17
    move v4, v1

    #@18
    move-object v1, v0

    #@19
    move v0, v4

    #@1a
    :goto_1a
    add-int/lit8 v2, v0, 0x1

    #@1c
    invoke-interface {p0}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@1f
    move-result-object v3

    #@20
    aput-object v3, v1, v0

    #@22
    array-length v0, v1

    #@23
    const-string v3, "copyOf(...)"

    #@25
    if-lt v2, v0, :cond_4b

    #@27
    invoke-interface {p0}, Ljava/util/Iterator;->hasNext()Z

    #@2a
    move-result v0

    #@2b
    if-nez v0, :cond_2e

    #@2d
    goto :goto_58

    #@2e
    :cond_2e
    mul-int/lit8 v0, v2, 0x3

    #@30
    add-int/lit8 v0, v0, 0x1

    #@32
    ushr-int/lit8 v0, v0, 0x1

    #@34
    if-gt v0, v2, :cond_42

    #@36
    const v0, 0x7ffffffd

    #@39
    if-ge v2, v0, :cond_3c

    #@3b
    goto :goto_42

    #@3c
    :cond_3c
    new-instance p0, Ljava/lang/OutOfMemoryError;

    #@3e
    invoke-direct {p0}, Ljava/lang/OutOfMemoryError;-><init>()V

    #@41
    throw p0

    #@42
    :cond_42
    :goto_42
    invoke-static {v1, v0}, Ljava/util/Arrays;->copyOf([Ljava/lang/Object;I)[Ljava/lang/Object;

    #@45
    move-result-object v1

    #@46
    invoke-static {v1, v3}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@49
    :cond_49
    move v0, v2

    #@4a
    goto :goto_1a

    #@4b
    :cond_4b
    invoke-interface {p0}, Ljava/util/Iterator;->hasNext()Z

    #@4e
    move-result v0

    #@4f
    if-nez v0, :cond_49

    #@51
    invoke-static {v1, v2}, Ljava/util/Arrays;->copyOf([Ljava/lang/Object;I)[Ljava/lang/Object;

    #@54
    move-result-object v1

    #@55
    invoke-static {v1, v3}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@58
    :goto_58
    return-object v1
.end method

.method public static final i(Ljava/util/Collection;[Ljava/lang/Object;)[Ljava/lang/Object;
    .registers 7

    #@0
    invoke-virtual {p1}, Ljava/lang/Object;->getClass()Ljava/lang/Class;

    #@3
    invoke-interface {p0}, Ljava/util/Collection;->size()I

    #@6
    move-result v0

    #@7
    const/4 v1, 0x0

    #@8
    const/4 v2, 0x0

    #@9
    if-nez v0, :cond_12

    #@b
    array-length p0, p1

    #@c
    if-lez p0, :cond_7e

    #@e
    aput-object v1, p1, v2

    #@10
    goto/16 :goto_7e

    #@12
    :cond_12
    invoke-interface {p0}, Ljava/util/Collection;->iterator()Ljava/util/Iterator;

    #@15
    move-result-object p0

    #@16
    invoke-interface {p0}, Ljava/util/Iterator;->hasNext()Z

    #@19
    move-result v3

    #@1a
    if-nez v3, :cond_22

    #@1c
    array-length p0, p1

    #@1d
    if-lez p0, :cond_7e

    #@1f
    aput-object v1, p1, v2

    #@21
    goto :goto_7e

    #@22
    :cond_22
    array-length v3, p1

    #@23
    if-gt v0, v3, :cond_27

    #@25
    move-object v0, p1

    #@26
    goto :goto_3a

    #@27
    :cond_27
    invoke-virtual {p1}, Ljava/lang/Object;->getClass()Ljava/lang/Class;

    #@2a
    move-result-object v3

    #@2b
    invoke-virtual {v3}, Ljava/lang/Class;->getComponentType()Ljava/lang/Class;

    #@2e
    move-result-object v3

    #@2f
    invoke-static {v3, v0}, Ljava/lang/reflect/Array;->newInstance(Ljava/lang/Class;I)Ljava/lang/Object;

    #@32
    move-result-object v0

    #@33
    const-string v3, "null cannot be cast to non-null type kotlin.Array<kotlin.Any?>"

    #@35
    invoke-static {v0, v3}, Lj/d;->c(Ljava/lang/Object;Ljava/lang/String;)V

    #@38
    check-cast v0, [Ljava/lang/Object;

    #@3a
    :goto_3a
    add-int/lit8 v3, v2, 0x1

    #@3c
    invoke-interface {p0}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@3f
    move-result-object v4

    #@40
    aput-object v4, v0, v2

    #@42
    array-length v2, v0

    #@43
    const-string v4, "copyOf(...)"

    #@45
    if-lt v3, v2, :cond_6c

    #@47
    invoke-interface {p0}, Ljava/util/Iterator;->hasNext()Z

    #@4a
    move-result v2

    #@4b
    if-nez v2, :cond_4f

    #@4d
    move-object p1, v0

    #@4e
    goto :goto_7e

    #@4f
    :cond_4f
    mul-int/lit8 v2, v3, 0x3

    #@51
    add-int/lit8 v2, v2, 0x1

    #@53
    ushr-int/lit8 v2, v2, 0x1

    #@55
    if-gt v2, v3, :cond_63

    #@57
    const v2, 0x7ffffffd

    #@5a
    if-ge v3, v2, :cond_5d

    #@5c
    goto :goto_63

    #@5d
    :cond_5d
    new-instance p0, Ljava/lang/OutOfMemoryError;

    #@5f
    invoke-direct {p0}, Ljava/lang/OutOfMemoryError;-><init>()V

    #@62
    throw p0

    #@63
    :cond_63
    :goto_63
    invoke-static {v0, v2}, Ljava/util/Arrays;->copyOf([Ljava/lang/Object;I)[Ljava/lang/Object;

    #@66
    move-result-object v0

    #@67
    invoke-static {v0, v4}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@6a
    :cond_6a
    move v2, v3

    #@6b
    goto :goto_3a

    #@6c
    :cond_6c
    invoke-interface {p0}, Ljava/util/Iterator;->hasNext()Z

    #@6f
    move-result v2

    #@70
    if-nez v2, :cond_6a

    #@72
    if-ne v0, p1, :cond_77

    #@74
    aput-object v1, p1, v3

    #@76
    goto :goto_7e

    #@77
    :cond_77
    invoke-static {v0, v3}, Ljava/util/Arrays;->copyOf([Ljava/lang/Object;I)[Ljava/lang/Object;

    #@7a
    move-result-object p1

    #@7b
    invoke-static {p1, v4}, Lj/d;->d(Ljava/lang/Object;Ljava/lang/String;)V

    #@7e
    :cond_7e
    :goto_7e
    return-object p1
.end method
