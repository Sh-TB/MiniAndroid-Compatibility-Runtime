.class public Lcom/willie/mancala/MainActivity;
.super Le/j;
.source "r8-map-id-b8c8160b7f2f65214d84fe70144bd99b46f3b306f8b7c888fc47139bef1e68ed"


# static fields
.field public static final synthetic G:I


# instance fields
.field public A:I

.field public B:B

.field public C:B

.field public D:B

.field public E:B

.field public F:Ljava/util/ArrayList;

.field public v:Landroid/widget/TextView;

.field public w:Landroid/widget/EditText;

.field public x:I

.field public y:I

.field public z:I


# direct methods
.method public constructor <init>()V
    .registers 2

    #@0
    .line 1
    invoke-direct {p0}, Le/j;-><init>()V

    .line 2
    .line 3
    #@3
    .line 4
    const/4 v0, 0x0

    #@4
    .line 5
    iput-byte v0, p0, Lcom/willie/mancala/MainActivity;->B:B

    .line 6
    #@6
    .line 7
    iput-byte v0, p0, Lcom/willie/mancala/MainActivity;->C:B

    .line 8
    #@8
    .line 9
    iput-byte v0, p0, Lcom/willie/mancala/MainActivity;->D:B

    .line 10
    #@a
    .line 11
    iput-byte v0, p0, Lcom/willie/mancala/MainActivity;->E:B

    .line 12
    #@c
    .line 13
    return-void
.end method


# virtual methods
.method public final onCreate(Landroid/os/Bundle;)V
    .registers 3

    #@0
    .line 1
    invoke-super {p0, p1}, Le/j;->onCreate(Landroid/os/Bundle;)V

    .line 2
    .line 3
    #@3
    .line 4
    const p1, 0x7f0b001c

    .line 5
    .line 6
    #@6
    .line 7
    invoke-virtual {p0, p1}, Le/j;->setContentView(I)V

    .line 8
    .line 9
    #@9
    .line 10
    const p1, 0x7f08014f

    .line 11
    .line 12
    #@c
    .line 13
    invoke-virtual {p0, p1}, Le/j;->findViewById(I)Landroid/view/View;

    .line 14
    .line 15
    #@f
    .line 16
    move-result-object p1

    #@10
    .line 17
    check-cast p1, Landroid/widget/TextView;

    .line 18
    #@12
    .line 19
    iput-object p1, p0, Lcom/willie/mancala/MainActivity;->v:Landroid/widget/TextView;

    .line 20
    #@14
    .line 21
    const p1, 0x7f0800de

    .line 22
    .line 23
    #@17
    .line 24
    invoke-virtual {p0, p1}, Le/j;->findViewById(I)Landroid/view/View;

    .line 25
    .line 26
    #@1a
    .line 27
    move-result-object p1

    #@1b
    .line 28
    check-cast p1, Landroid/widget/EditText;

    .line 29
    #@1d
    .line 30
    iput-object p1, p0, Lcom/willie/mancala/MainActivity;->w:Landroid/widget/EditText;

    .line 31
    #@1f
    .line 32
    const-string p1, "Type \'rule\' to view the rules, \'info\' to view the information, or \'exit\' to quit and optionally start another game anytime.\n\n"

    .line 33
    #@21
    .line 34
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 35
    .line 36
    #@24
    .line 37
    const-string p1, "Enter the number of pits each player has: "

    .line 38
    #@26
    .line 39
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 40
    .line 41
    #@29
    .line 42
    iget-object p1, p0, Lcom/willie/mancala/MainActivity;->w:Landroid/widget/EditText;

    .line 43
    #@2b
    .line 44
    new-instance v0, Lg2/a;

    .line 45
    #@2d
    .line 46
    invoke-direct {v0, p0}, Lg2/a;-><init>(Lcom/willie/mancala/MainActivity;)V

    .line 47
    .line 48
    #@30
    .line 49
    invoke-virtual {p1, v0}, Landroid/widget/TextView;->setOnEditorActionListener(Landroid/widget/TextView$OnEditorActionListener;)V

    .line 50
    .line 51
    #@33
    .line 52
    return-void
.end method

.method public final s(Ljava/lang/String;)V
    .registers 3

    #@0
    .line 1
    iget-object v0, p0, Lcom/willie/mancala/MainActivity;->v:Landroid/widget/TextView;

    .line 2
    #@2
    .line 3
    invoke-virtual {v0, p1}, Landroid/widget/TextView;->append(Ljava/lang/CharSequence;)V

    .line 4
    .line 5
    #@5
    .line 6
    return-void
.end method

.method public final t()B
    .registers 9

    #@0
    .line 1
    const/4 v0, 0x0

    #@1
    .line 2
    invoke-static {v0}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    .line 3
    .line 4
    #@4
    .line 5
    move-result-object v1

    #@5
    .line 6
    const/4 v2, 0x0

    #@6
    .line 7
    const/4 v3, 0x0

    #@7
    .line 8
    const/4 v4, 0x0

    #@8
    .line 9
    :goto_8
    iget v5, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 10
    #@a
    .line 11
    const/4 v6, 0x1

    #@b
    .line 12
    if-ge v2, v5, :cond_2e

    .line 13
    #@d
    .line 14
    iget-object v5, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 15
    #@f
    .line 16
    invoke-virtual {v5, v2}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 17
    .line 18
    #@12
    .line 19
    move-result-object v5

    #@13
    .line 20
    check-cast v5, Ljava/lang/Integer;

    .line 21
    #@15
    .line 22
    invoke-virtual {v5}, Ljava/lang/Integer;->intValue()I

    .line 23
    .line 24
    #@18
    .line 25
    move-result v5

    #@19
    .line 26
    add-int/2addr v4, v5

    #@1a
    .line 27
    iget-object v5, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 28
    #@1c
    .line 29
    iget v7, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 30
    #@1e
    .line 31
    add-int/2addr v7, v6

    #@1f
    .line 32
    add-int/2addr v7, v2

    #@20
    .line 33
    invoke-virtual {v5, v7}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 34
    .line 35
    #@23
    .line 36
    move-result-object v5

    #@24
    .line 37
    check-cast v5, Ljava/lang/Integer;

    .line 38
    #@26
    .line 39
    invoke-virtual {v5}, Ljava/lang/Integer;->intValue()I

    .line 40
    .line 41
    #@29
    .line 42
    move-result v5

    #@2a
    .line 43
    add-int/2addr v3, v5

    #@2b
    .line 44
    add-int/lit8 v2, v2, 0x1

    .line 45
    #@2d
    .line 46
    goto :goto_8

    #@2e
    .line 47
    :cond_2e
    if-nez v3, :cond_5c

    .line 48
    #@30
    .line 49
    :goto_30
    iget v2, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 50
    #@32
    .line 51
    if-ge v0, v2, :cond_8c

    .line 52
    #@34
    .line 53
    iget-object v3, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 54
    #@36
    .line 55
    invoke-virtual {v3, v2}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 56
    .line 57
    #@39
    .line 58
    move-result-object v4

    #@3a
    .line 59
    check-cast v4, Ljava/lang/Integer;

    .line 60
    #@3c
    .line 61
    invoke-virtual {v4}, Ljava/lang/Integer;->intValue()I

    .line 62
    .line 63
    #@3f
    .line 64
    move-result v4

    #@40
    .line 65
    iget-object v5, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 66
    #@42
    .line 67
    invoke-virtual {v5, v0}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 68
    .line 69
    #@45
    .line 70
    move-result-object v5

    #@46
    .line 71
    check-cast v5, Ljava/lang/Integer;

    .line 72
    #@48
    .line 73
    invoke-virtual {v5}, Ljava/lang/Integer;->intValue()I

    .line 74
    .line 75
    #@4b
    .line 76
    move-result v5

    #@4c
    .line 77
    add-int/2addr v5, v4

    #@4d
    .line 78
    invoke-static {v5}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    .line 79
    .line 80
    #@50
    .line 81
    move-result-object v4

    #@51
    .line 82
    invoke-virtual {v3, v2, v4}, Ljava/util/ArrayList;->set(ILjava/lang/Object;)Ljava/lang/Object;

    .line 83
    .line 84
    #@54
    .line 85
    iget-object v2, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 86
    #@56
    .line 87
    invoke-virtual {v2, v0, v1}, Ljava/util/ArrayList;->set(ILjava/lang/Object;)Ljava/lang/Object;

    .line 88
    .line 89
    #@59
    .line 90
    add-int/lit8 v0, v0, 0x1

    .line 91
    #@5b
    .line 92
    goto :goto_30

    #@5c
    .line 93
    :cond_5c
    if-nez v4, :cond_8d

    .line 94
    #@5e
    .line 95
    add-int/2addr v5, v6

    #@5f
    .line 96
    :goto_5f
    iget v0, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 97
    #@61
    .line 98
    sub-int/2addr v0, v6

    #@62
    .line 99
    if-ge v5, v0, :cond_8c

    .line 100
    #@64
    .line 101
    iget-object v2, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 102
    #@66
    .line 103
    invoke-virtual {v2, v0}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 104
    .line 105
    #@69
    .line 106
    move-result-object v3

    #@6a
    .line 107
    check-cast v3, Ljava/lang/Integer;

    .line 108
    #@6c
    .line 109
    invoke-virtual {v3}, Ljava/lang/Integer;->intValue()I

    .line 110
    .line 111
    #@6f
    .line 112
    move-result v3

    #@70
    .line 113
    iget-object v4, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 114
    #@72
    .line 115
    invoke-virtual {v4, v5}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 116
    .line 117
    #@75
    .line 118
    move-result-object v4

    #@76
    .line 119
    check-cast v4, Ljava/lang/Integer;

    .line 120
    #@78
    .line 121
    invoke-virtual {v4}, Ljava/lang/Integer;->intValue()I

    .line 122
    .line 123
    #@7b
    .line 124
    move-result v4

    #@7c
    .line 125
    add-int/2addr v4, v3

    #@7d
    .line 126
    invoke-static {v4}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    .line 127
    .line 128
    #@80
    .line 129
    move-result-object v3

    #@81
    .line 130
    invoke-virtual {v2, v0, v3}, Ljava/util/ArrayList;->set(ILjava/lang/Object;)Ljava/lang/Object;

    .line 131
    .line 132
    #@84
    .line 133
    iget-object v0, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 134
    #@86
    .line 135
    invoke-virtual {v0, v5, v1}, Ljava/util/ArrayList;->set(ILjava/lang/Object;)Ljava/lang/Object;

    .line 136
    .line 137
    #@89
    .line 138
    add-int/lit8 v5, v5, 0x1

    .line 139
    #@8b
    .line 140
    goto :goto_5f

    #@8c
    .line 141
    :cond_8c
    return v6

    #@8d
    .line 142
    :cond_8d
    return v0
.end method

.method public final u()V
    .registers 5

    #@0
    .line 1
    iget-object v0, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 2
    #@2
    .line 3
    iget v1, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 4
    #@4
    .line 5
    invoke-virtual {v0, v1}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 6
    .line 7
    #@7
    .line 8
    move-result-object v0

    #@8
    .line 9
    check-cast v0, Ljava/lang/Integer;

    .line 10
    #@a
    .line 11
    invoke-virtual {v0}, Ljava/lang/Integer;->intValue()I

    .line 12
    .line 13
    #@d
    .line 14
    move-result v0

    #@e
    .line 15
    iget-object v1, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 16
    #@10
    .line 17
    iget v2, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 18
    #@12
    .line 19
    add-int/lit8 v2, v2, -0x1

    .line 20
    #@14
    .line 21
    invoke-virtual {v1, v2}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 22
    .line 23
    #@17
    .line 24
    move-result-object v1

    #@18
    .line 25
    check-cast v1, Ljava/lang/Integer;

    .line 26
    #@1a
    .line 27
    invoke-virtual {v1}, Ljava/lang/Integer;->intValue()I

    .line 28
    .line 29
    #@1d
    .line 30
    move-result v1

    #@1e
    .line 31
    const-string v2, " seeds!\n\n"

    .line 32
    #@20
    .line 33
    if-le v0, v1, :cond_37

    .line 34
    #@22
    .line 35
    new-instance v1, Ljava/lang/StringBuilder;

    .line 36
    #@24
    .line 37
    const-string v3, "Player 1 wins with "

    .line 38
    #@26
    .line 39
    invoke-direct {v1, v3}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    .line 40
    .line 41
    #@29
    .line 42
    invoke-virtual {v1, v0}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    .line 43
    .line 44
    #@2c
    .line 45
    invoke-virtual {v1, v2}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    .line 46
    .line 47
    #@2f
    .line 48
    invoke-virtual {v1}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    .line 49
    .line 50
    #@32
    .line 51
    move-result-object v0

    #@33
    .line 52
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 53
    .line 54
    #@36
    .line 55
    return-void

    #@37
    .line 56
    :cond_37
    if-le v1, v0, :cond_4e

    .line 57
    #@39
    .line 58
    new-instance v0, Ljava/lang/StringBuilder;

    .line 59
    #@3b
    .line 60
    const-string v3, "Player 2 wins with "

    .line 61
    #@3d
    .line 62
    invoke-direct {v0, v3}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    .line 63
    .line 64
    #@40
    .line 65
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    .line 66
    .line 67
    #@43
    .line 68
    invoke-virtual {v0, v2}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    .line 69
    .line 70
    #@46
    .line 71
    invoke-virtual {v0}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    .line 72
    .line 73
    #@49
    .line 74
    move-result-object v0

    #@4a
    .line 75
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 76
    .line 77
    #@4d
    .line 78
    return-void

    #@4e
    .line 79
    :cond_4e
    const-string v0, "It\'s a tie!\n\n"

    .line 80
    #@50
    .line 81
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 82
    .line 83
    #@53
    .line 84
    return-void
.end method

.method public final v()B
    .registers 10

    #@0
    .line 1
    const/4 v0, 0x0

    #@1
    .line 2
    invoke-static {v0}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    .line 3
    .line 4
    #@4
    .line 5
    move-result-object v1

    #@5
    .line 6
    iget-byte v2, p0, Lcom/willie/mancala/MainActivity;->E:B

    .line 7
    #@7
    .line 8
    const/4 v3, 0x1

    #@8
    .line 9
    if-nez v2, :cond_c

    .line 10
    #@a
    .line 11
    const/4 v2, 0x0

    #@b
    .line 12
    goto :goto_f

    #@c
    .line 13
    :cond_c
    iget v2, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 14
    #@e
    .line 15
    add-int/2addr v2, v3

    #@f
    .line 16
    :goto_f
    iget v4, p0, Lcom/willie/mancala/MainActivity;->A:I

    .line 17
    #@11
    .line 18
    add-int/2addr v2, v4

    #@12
    .line 19
    iget-object v4, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 20
    #@14
    .line 21
    invoke-virtual {v4, v2}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 22
    .line 23
    #@17
    .line 24
    move-result-object v4

    #@18
    .line 25
    check-cast v4, Ljava/lang/Integer;

    .line 26
    #@1a
    .line 27
    invoke-virtual {v4}, Ljava/lang/Integer;->intValue()I

    .line 28
    .line 29
    #@1d
    .line 30
    move-result v4

    #@1e
    .line 31
    if-nez v4, :cond_21

    .line 32
    #@20
    .line 33
    return v3

    #@21
    .line 34
    :cond_21
    iget-object v5, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 35
    #@23
    .line 36
    invoke-virtual {v5, v2, v1}, Ljava/util/ArrayList;->set(ILjava/lang/Object;)Ljava/lang/Object;

    .line 37
    .line 38
    #@26
    .line 39
    :goto_26
    if-lez v4, :cond_50

    .line 40
    #@28
    .line 41
    add-int/lit8 v2, v2, 0x1

    .line 42
    #@2a
    .line 43
    iget v5, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 44
    #@2c
    .line 45
    rem-int/2addr v2, v5

    #@2d
    .line 46
    iget-byte v6, p0, Lcom/willie/mancala/MainActivity;->E:B

    .line 47
    #@2f
    .line 48
    if-nez v6, :cond_34

    .line 49
    #@31
    .line 50
    add-int/lit8 v5, v5, -0x1

    .line 51
    #@33
    .line 52
    goto :goto_36

    #@34
    .line 53
    :cond_34
    iget v5, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 54
    #@36
    .line 55
    :goto_36
    if-ne v2, v5, :cond_39

    .line 56
    #@38
    .line 57
    goto :goto_26

    #@39
    .line 58
    :cond_39
    iget-object v5, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 59
    #@3b
    .line 60
    invoke-virtual {v5, v2}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 61
    .line 62
    #@3e
    .line 63
    move-result-object v6

    #@3f
    .line 64
    check-cast v6, Ljava/lang/Integer;

    .line 65
    #@41
    .line 66
    invoke-virtual {v6}, Ljava/lang/Integer;->intValue()I

    .line 67
    .line 68
    #@44
    .line 69
    move-result v6

    #@45
    .line 70
    add-int/2addr v6, v3

    #@46
    .line 71
    invoke-static {v6}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    .line 72
    .line 73
    #@49
    .line 74
    move-result-object v6

    #@4a
    .line 75
    invoke-virtual {v5, v2, v6}, Ljava/util/ArrayList;->set(ILjava/lang/Object;)Ljava/lang/Object;

    .line 76
    .line 77
    #@4d
    .line 78
    add-int/lit8 v4, v4, -0x1

    .line 79
    #@4f
    .line 80
    goto :goto_26

    #@50
    .line 81
    :cond_50
    iget v4, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 82
    #@52
    .line 83
    if-eq v2, v4, :cond_be

    .line 84
    #@54
    .line 85
    iget v5, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 86
    #@56
    .line 87
    sub-int/2addr v5, v3

    #@57
    .line 88
    if-eq v2, v5, :cond_be

    .line 89
    #@59
    .line 90
    iget-byte v5, p0, Lcom/willie/mancala/MainActivity;->E:B

    .line 91
    #@5b
    .line 92
    add-int/2addr v4, v3

    #@5c
    .line 93
    div-int v4, v2, v4

    .line 94
    #@5e
    .line 95
    if-ne v5, v4, :cond_be

    .line 96
    #@60
    .line 97
    iget-object v4, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 98
    #@62
    .line 99
    invoke-virtual {v4, v2}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 100
    .line 101
    #@65
    .line 102
    move-result-object v4

    #@66
    .line 103
    check-cast v4, Ljava/lang/Integer;

    .line 104
    #@68
    .line 105
    invoke-virtual {v4}, Ljava/lang/Integer;->intValue()I

    .line 106
    .line 107
    #@6b
    .line 108
    move-result v4

    #@6c
    .line 109
    if-ne v4, v3, :cond_be

    .line 110
    #@6e
    .line 111
    iget v4, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 112
    #@70
    .line 113
    add-int/lit8 v4, v4, -0x2

    .line 114
    #@72
    .line 115
    sub-int/2addr v4, v2

    #@73
    .line 116
    iget-object v5, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 117
    #@75
    .line 118
    invoke-virtual {v5, v4}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 119
    .line 120
    #@78
    .line 121
    move-result-object v5

    #@79
    .line 122
    check-cast v5, Ljava/lang/Integer;

    .line 123
    #@7b
    .line 124
    invoke-virtual {v5}, Ljava/lang/Integer;->intValue()I

    .line 125
    .line 126
    #@7e
    .line 127
    move-result v5

    #@7f
    .line 128
    if-lez v5, :cond_be

    .line 129
    #@81
    .line 130
    iget-object v5, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 131
    #@83
    .line 132
    iget-byte v6, p0, Lcom/willie/mancala/MainActivity;->E:B

    .line 133
    #@85
    .line 134
    if-nez v6, :cond_8a

    .line 135
    #@87
    .line 136
    iget v7, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 137
    #@89
    .line 138
    goto :goto_8d

    #@8a
    .line 139
    :cond_8a
    iget v7, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 140
    #@8c
    .line 141
    sub-int/2addr v7, v3

    #@8d
    .line 142
    :goto_8d
    if-nez v6, :cond_92

    .line 143
    #@8f
    .line 144
    iget v6, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 145
    #@91
    .line 146
    goto :goto_95

    #@92
    .line 147
    :cond_92
    iget v6, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 148
    #@94
    .line 149
    sub-int/2addr v6, v3

    #@95
    .line 150
    :goto_95
    invoke-virtual {v5, v6}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 151
    .line 152
    #@98
    .line 153
    move-result-object v6

    #@99
    .line 154
    check-cast v6, Ljava/lang/Integer;

    .line 155
    #@9b
    .line 156
    invoke-virtual {v6}, Ljava/lang/Integer;->intValue()I

    .line 157
    .line 158
    #@9e
    .line 159
    move-result v6

    #@9f
    .line 160
    iget-object v8, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 161
    #@a1
    .line 162
    invoke-virtual {v8, v4}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 163
    .line 164
    #@a4
    .line 165
    move-result-object v8

    #@a5
    .line 166
    check-cast v8, Ljava/lang/Integer;

    .line 167
    #@a7
    .line 168
    invoke-virtual {v8}, Ljava/lang/Integer;->intValue()I

    .line 169
    .line 170
    #@aa
    .line 171
    move-result v8

    #@ab
    .line 172
    add-int/2addr v8, v6

    #@ac
    .line 173
    add-int/2addr v8, v3

    #@ad
    .line 174
    invoke-static {v8}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    .line 175
    .line 176
    #@b0
    .line 177
    move-result-object v6

    #@b1
    .line 178
    invoke-virtual {v5, v7, v6}, Ljava/util/ArrayList;->set(ILjava/lang/Object;)Ljava/lang/Object;

    .line 179
    .line 180
    #@b4
    .line 181
    iget-object v5, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 182
    #@b6
    .line 183
    invoke-virtual {v5, v4, v1}, Ljava/util/ArrayList;->set(ILjava/lang/Object;)Ljava/lang/Object;

    .line 184
    .line 185
    #@b9
    .line 186
    iget-object v4, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 187
    #@bb
    .line 188
    invoke-virtual {v4, v2, v1}, Ljava/util/ArrayList;->set(ILjava/lang/Object;)Ljava/lang/Object;

    .line 189
    .line 190
    #@be
    .line 191
    :cond_be
    iget-byte v1, p0, Lcom/willie/mancala/MainActivity;->E:B

    .line 192
    #@c0
    .line 193
    if-nez v1, :cond_c6

    .line 194
    #@c2
    .line 195
    iget v4, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 196
    #@c4
    .line 197
    if-eq v2, v4, :cond_cd

    .line 198
    #@c6
    .line 199
    :cond_c6
    if-ne v1, v3, :cond_ce

    .line 200
    #@c8
    .line 201
    iget v1, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 202
    #@ca
    .line 203
    sub-int/2addr v1, v3

    #@cb
    .line 204
    if-ne v2, v1, :cond_ce

    .line 205
    #@cd
    .line 206
    :cond_cd
    const/4 v0, 0x1

    #@ce
    .line 207
    :cond_ce
    int-to-byte v0, v0

    #@cf
    .line 208
    return v0
.end method

.method public final w()V
    .registers 5

    #@0
    .line 1
    iget v0, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 2
    #@2
    .line 3
    mul-int/lit8 v0, v0, 0x2

    .line 4
    #@4
    .line 5
    add-int/lit8 v0, v0, 0x2

    .line 6
    #@6
    .line 7
    iput v0, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 8
    #@8
    .line 9
    new-instance v0, Ljava/util/ArrayList;

    .line 10
    #@a
    .line 11
    iget v1, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 12
    #@c
    .line 13
    invoke-direct {v0, v1}, Ljava/util/ArrayList;-><init>(I)V

    .line 14
    .line 15
    #@f
    .line 16
    iput-object v0, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 17
    #@11
    .line 18
    const/4 v0, 0x0

    #@12
    .line 19
    invoke-static {v0}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    .line 20
    .line 21
    #@15
    .line 22
    move-result-object v1

    #@16
    .line 23
    :goto_16
    iget v2, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 24
    #@18
    .line 25
    if-ge v0, v2, :cond_28

    .line 26
    #@1a
    .line 27
    iget-object v2, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 28
    #@1c
    .line 29
    iget v3, p0, Lcom/willie/mancala/MainActivity;->y:I

    .line 30
    #@1e
    .line 31
    invoke-static {v3}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    .line 32
    .line 33
    #@21
    .line 34
    move-result-object v3

    #@22
    .line 35
    invoke-virtual {v2, v3}, Ljava/util/ArrayList;->add(Ljava/lang/Object;)Z

    .line 36
    .line 37
    #@25
    .line 38
    add-int/lit8 v0, v0, 0x1

    .line 39
    #@27
    .line 40
    goto :goto_16

    #@28
    .line 41
    :cond_28
    iget-object v0, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 42
    #@2a
    .line 43
    iget v2, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 44
    #@2c
    .line 45
    invoke-virtual {v0, v2, v1}, Ljava/util/ArrayList;->set(ILjava/lang/Object;)Ljava/lang/Object;

    .line 46
    .line 47
    #@2f
    .line 48
    iget-object v0, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 49
    #@31
    .line 50
    iget v2, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 51
    #@33
    .line 52
    add-int/lit8 v2, v2, -0x1

    .line 53
    #@35
    .line 54
    invoke-virtual {v0, v2, v1}, Ljava/util/ArrayList;->set(ILjava/lang/Object;)Ljava/lang/Object;

    .line 55
    .line 56
    #@38
    .line 57
    const-string v0, "\nGame setup:\n"

    .line 58
    #@3a
    .line 59
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 60
    .line 61
    #@3d
    .line 62
    const-string v0, "  - Player 1\'s pits start on the left side of the board.\n"

    .line 63
    #@3f
    .line 64
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 65
    .line 66
    #@42
    .line 67
    const-string v0, "  - Player 2\'s pits start on the right side of the board.\n"

    .line 68
    #@44
    .line 69
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 70
    .line 71
    #@47
    .line 72
    const-string v0, "  - Player 1\'s store is at the right end of the board.\n"

    .line 73
    #@49
    .line 74
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 75
    .line 76
    #@4c
    .line 77
    const-string v0, "  - Player 2\'s store is at the left end of the board.\n"

    .line 78
    #@4e
    .line 79
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 80
    .line 81
    #@51
    .line 82
    const-string v0, "  - The pits and stores are arranged in a line, with Player 1\'s pits followed by Player 1\'s store, then Player 2\'s pits and Player 2\'s store.\n"

    .line 83
    #@53
    .line 84
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 85
    .line 86
    #@56
    .line 87
    new-instance v0, Ljava/lang/StringBuilder;

    .line 88
    #@58
    .line 89
    const-string v1, "  - Each player has "

    .line 90
    #@5a
    .line 91
    invoke-direct {v0, v1}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    .line 92
    .line 93
    #@5d
    .line 94
    iget v1, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 95
    #@5f
    .line 96
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    .line 97
    .line 98
    #@62
    .line 99
    const-string v1, " pits and "

    .line 100
    #@64
    .line 101
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    .line 102
    .line 103
    #@67
    .line 104
    iget v1, p0, Lcom/willie/mancala/MainActivity;->y:I

    .line 105
    #@69
    .line 106
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    .line 107
    .line 108
    #@6c
    .line 109
    const-string v1, " seeds in each pit initially.\n"

    .line 110
    #@6e
    .line 111
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    .line 112
    .line 113
    #@71
    .line 114
    invoke-virtual {v0}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    .line 115
    .line 116
    #@74
    .line 117
    move-result-object v0

    #@75
    .line 118
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 119
    .line 120
    #@78
    .line 121
    const-string v0, "Type \'rule\' to view the rules, \'info\' to view the information, or \'exit\' to quit and optionally start another game anytime.\n\n"

    .line 122
    #@7a
    .line 123
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 124
    .line 125
    #@7d
    .line 126
    invoke-virtual {p0}, Lcom/willie/mancala/MainActivity;->y()V

    .line 127
    .line 128
    #@80
    .line 129
    new-instance v0, Ljava/lang/StringBuilder;

    .line 130
    #@82
    .line 131
    const-string v1, "Player "

    .line 132
    #@84
    .line 133
    invoke-direct {v0, v1}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    .line 134
    .line 135
    #@87
    .line 136
    iget-byte v1, p0, Lcom/willie/mancala/MainActivity;->E:B

    .line 137
    #@89
    .line 138
    add-int/lit8 v1, v1, 0x1

    .line 139
    #@8b
    .line 140
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    .line 141
    .line 142
    #@8e
    .line 143
    const-string v1, ", choose a pit (1-"

    .line 144
    #@90
    .line 145
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    .line 146
    .line 147
    #@93
    .line 148
    iget v1, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 149
    #@95
    .line 150
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    .line 151
    .line 152
    #@98
    .line 153
    const-string v1, ") : "

    .line 154
    #@9a
    .line 155
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    .line 156
    .line 157
    #@9d
    .line 158
    invoke-virtual {v0}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    .line 159
    .line 160
    #@a0
    .line 161
    move-result-object v0

    #@a1
    .line 162
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 163
    .line 164
    #@a4
    .line 165
    return-void
.end method

.method public final x(Ljava/lang/String;)Z
    .registers 4

    #@0
    .line 1
    const-string v0, "exit"

    .line 2
    #@2
    .line 3
    invoke-virtual {p1, v0}, Ljava/lang/String;->equals(Ljava/lang/Object;)Z

    .line 4
    .line 5
    #@5
    .line 6
    move-result v0

    #@6
    .line 7
    const/4 v1, 0x1

    #@7
    .line 8
    if-eqz v0, :cond_16

    .line 9
    #@9
    .line 10
    const-string p1, "Are you sure you want to quit? (y/n): "

    .line 11
    #@b
    .line 12
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 13
    .line 14
    #@e
    .line 15
    iget-byte p1, p0, Lcom/willie/mancala/MainActivity;->B:B

    .line 16
    #@10
    .line 17
    iput-byte p1, p0, Lcom/willie/mancala/MainActivity;->C:B

    .line 18
    #@12
    .line 19
    const/4 p1, -0x1

    #@13
    .line 20
    iput-byte p1, p0, Lcom/willie/mancala/MainActivity;->B:B

    .line 21
    #@15
    .line 22
    return v1

    #@16
    .line 23
    :cond_16
    const-string v0, "rule"

    .line 24
    #@18
    .line 25
    invoke-virtual {p1, v0}, Ljava/lang/String;->equals(Ljava/lang/Object;)Z

    .line 26
    .line 27
    #@1b
    .line 28
    move-result v0

    #@1c
    .line 29
    if-eqz v0, :cond_77

    .line 30
    #@1e
    .line 31
    const-string p1, "\nMancala Rules:\n"

    .line 32
    #@20
    .line 33
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 34
    .line 35
    #@23
    .line 36
    const-string p1, "1. The board has two rows of pits, one for each player. Each player has a row of pits and a store.\n"

    .line 37
    #@25
    .line 38
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 39
    .line 40
    #@28
    .line 41
    const-string p1, "2. Each player has a certain number of pits (defined at the beginning of the game) and each pit starts with the same number of seeds (also defined at the beginning).\n"

    .line 42
    #@2a
    .line 43
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 44
    .line 45
    #@2d
    .line 46
    const-string p1, "3. The board setup is as follows:\n"

    .line 47
    #@2f
    .line 48
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 49
    .line 50
    #@32
    .line 51
    const-string p1, "  - Player 1\'s pits start on the left side of the board.\n"

    .line 52
    #@34
    .line 53
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 54
    .line 55
    #@37
    .line 56
    const-string p1, "  - Player 2\'s pits start on the right side of the board.\n"

    .line 57
    #@39
    .line 58
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 59
    .line 60
    #@3c
    .line 61
    const-string p1, "  - Player 1\'s store is at the right end of the board.\n"

    .line 62
    #@3e
    .line 63
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 64
    .line 65
    #@41
    .line 66
    const-string p1, "  - Player 2\'s store is at the left end of the board.\n"

    .line 67
    #@43
    .line 68
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 69
    .line 70
    #@46
    .line 71
    const-string p1, "  - The pits and stores are arranged in a line, with Player 1\'s pits followed by Player 1\'s store, then Player 2\'s pits and Player 2\'s store.\n"

    .line 72
    #@48
    .line 73
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 74
    .line 75
    #@4b
    .line 76
    const-string p1, "4. Players take turns selecting one of their pits to move the seeds. The seeds are distributed counter-clockwise around the board.\n"

    .line 77
    #@4d
    .line 78
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 79
    .line 80
    #@50
    .line 81
    const-string p1, "5. Seeds are placed one by one in each subsequent pit, including the player\'s store but excluding the opponent\'s store.\n"

    .line 82
    #@52
    .line 83
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 84
    .line 85
    #@55
    .line 86
    const-string p1, "6. If the last seed lands in the player\'s store, they get another turn.\n"

    .line 87
    #@57
    .line 88
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 89
    .line 90
    #@5a
    .line 91
    const-string p1, "7. If the last seed lands in an empty pit on the player\'s side, they capture all seeds in the opposite pit (if it contains seeds) and add them to their store.\n"

    .line 92
    #@5c
    .line 93
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 94
    .line 95
    #@5f
    .line 96
    const-string p1, "8. The game ends when all pits on one side are empty. The remaining seeds are moved to the respective stores.\n"

    .line 97
    #@61
    .line 98
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 99
    .line 100
    #@64
    .line 101
    const-string p1, "9. The player with the most seeds in their store at the end of the game wins.\n"

    .line 102
    #@66
    .line 103
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 104
    .line 105
    #@69
    .line 106
    const-string p1, "10. If both players have the same number of seeds in their stores, the game is a tie.\n"

    .line 107
    #@6b
    .line 108
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 109
    .line 110
    #@6e
    .line 111
    const-string p1, "Type \'rule\' to view the rules, \'info\' to view the information, or \'exit\' to quit and optionally start another game anytime.\n\n"

    .line 112
    #@70
    .line 113
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 114
    .line 115
    #@73
    .line 116
    invoke-virtual {p0}, Lcom/willie/mancala/MainActivity;->z()V

    .line 117
    .line 118
    #@76
    .line 119
    return v1

    #@77
    .line 120
    :cond_77
    const-string v0, "info"

    .line 121
    #@79
    .line 122
    invoke-virtual {p1, v0}, Ljava/lang/String;->equals(Ljava/lang/Object;)Z

    .line 123
    .line 124
    #@7c
    .line 125
    move-result p1

    #@7d
    .line 126
    if-eqz p1, :cond_88

    .line 127
    #@7f
    .line 128
    const-string p1, "\nThis is Mancala made by `https://github.com/Willie169`.\n\n"

    .line 129
    #@81
    .line 130
    invoke-virtual {p0, p1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 131
    .line 132
    #@84
    .line 133
    invoke-virtual {p0}, Lcom/willie/mancala/MainActivity;->z()V

    .line 134
    .line 135
    #@87
    .line 136
    return v1

    #@88
    .line 137
    :cond_88
    const/4 p1, 0x0

    #@89
    .line 138
    return p1
.end method

.method public final y()V
    .registers 7

    #@0
    .line 1
    const-string v0, "\nPlayer 2\n"

    .line 2
    #@2
    .line 3
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 4
    .line 5
    #@5
    .line 6
    const-string v0, " "

    .line 7
    #@7
    .line 8
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 9
    .line 10
    #@a
    .line 11
    iget v1, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 12
    #@c
    .line 13
    add-int/lit8 v1, v1, -0x2

    .line 14
    #@e
    .line 15
    :goto_e
    iget v2, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 16
    #@10
    .line 17
    if-le v1, v2, :cond_2d

    .line 18
    #@12
    .line 19
    new-instance v2, Ljava/lang/StringBuilder;

    .line 20
    #@14
    .line 21
    invoke-direct {v2, v0}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    .line 22
    .line 23
    #@17
    .line 24
    iget-object v3, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 25
    #@19
    .line 26
    invoke-virtual {v3, v1}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 27
    .line 28
    #@1c
    .line 29
    move-result-object v3

    #@1d
    .line 30
    invoke-virtual {v2, v3}, Ljava/lang/StringBuilder;->append(Ljava/lang/Object;)Ljava/lang/StringBuilder;

    .line 31
    .line 32
    #@20
    .line 33
    invoke-virtual {v2, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    .line 34
    .line 35
    #@23
    .line 36
    invoke-virtual {v2}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    .line 37
    .line 38
    #@26
    .line 39
    move-result-object v2

    #@27
    .line 40
    invoke-virtual {p0, v2}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 41
    .line 42
    #@2a
    .line 43
    add-int/lit8 v1, v1, -0x1

    .line 44
    #@2c
    .line 45
    goto :goto_e

    #@2d
    .line 46
    :cond_2d
    new-instance v1, Ljava/lang/StringBuilder;

    .line 47
    #@2f
    .line 48
    const-string v2, "\n "

    .line 49
    #@31
    .line 50
    invoke-direct {v1, v2}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    .line 51
    .line 52
    #@34
    .line 53
    iget-object v3, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 54
    #@36
    .line 55
    iget v4, p0, Lcom/willie/mancala/MainActivity;->z:I

    .line 56
    #@38
    .line 57
    add-int/lit8 v4, v4, -0x1

    .line 58
    #@3a
    .line 59
    invoke-virtual {v3, v4}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 60
    .line 61
    #@3d
    .line 62
    move-result-object v3

    #@3e
    .line 63
    invoke-virtual {v1, v3}, Ljava/lang/StringBuilder;->append(Ljava/lang/Object;)Ljava/lang/StringBuilder;

    .line 64
    .line 65
    #@41
    .line 66
    invoke-virtual {v1}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    .line 67
    .line 68
    #@44
    .line 69
    move-result-object v1

    #@45
    .line 70
    invoke-virtual {p0, v1}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 71
    .line 72
    #@48
    .line 73
    const/4 v1, 0x0

    #@49
    .line 74
    const/4 v3, 0x0

    #@4a
    .line 75
    :goto_4a
    iget v4, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 76
    #@4c
    .line 77
    add-int/lit8 v4, v4, 0x1

    .line 78
    #@4e
    .line 79
    if-ge v3, v4, :cond_58

    .line 80
    #@50
    .line 81
    const-string v4, "  "

    .line 82
    #@52
    .line 83
    invoke-virtual {p0, v4}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 84
    .line 85
    #@55
    .line 86
    add-int/lit8 v3, v3, 0x1

    .line 87
    #@57
    .line 88
    goto :goto_4a

    #@58
    .line 89
    :cond_58
    new-instance v3, Ljava/lang/StringBuilder;

    .line 90
    #@5a
    .line 91
    const-string v4, "   "

    .line 92
    #@5c
    .line 93
    invoke-direct {v3, v4}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    .line 94
    .line 95
    #@5f
    .line 96
    iget-object v4, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 97
    #@61
    .line 98
    iget v5, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 99
    #@63
    .line 100
    invoke-virtual {v4, v5}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 101
    .line 102
    #@66
    .line 103
    move-result-object v4

    #@67
    .line 104
    invoke-virtual {v3, v4}, Ljava/lang/StringBuilder;->append(Ljava/lang/Object;)Ljava/lang/StringBuilder;

    .line 105
    .line 106
    #@6a
    .line 107
    invoke-virtual {v3, v2}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    .line 108
    .line 109
    #@6d
    .line 110
    invoke-virtual {v3}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    .line 111
    .line 112
    #@70
    .line 113
    move-result-object v2

    #@71
    .line 114
    invoke-virtual {p0, v2}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 115
    .line 116
    #@74
    .line 117
    :goto_74
    iget v2, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 118
    #@76
    .line 119
    if-ge v1, v2, :cond_93

    .line 120
    #@78
    .line 121
    new-instance v2, Ljava/lang/StringBuilder;

    .line 122
    #@7a
    .line 123
    invoke-direct {v2, v0}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    .line 124
    .line 125
    #@7d
    .line 126
    iget-object v3, p0, Lcom/willie/mancala/MainActivity;->F:Ljava/util/ArrayList;

    .line 127
    #@7f
    .line 128
    invoke-virtual {v3, v1}, Ljava/util/ArrayList;->get(I)Ljava/lang/Object;

    .line 129
    .line 130
    #@82
    .line 131
    move-result-object v3

    #@83
    .line 132
    invoke-virtual {v2, v3}, Ljava/lang/StringBuilder;->append(Ljava/lang/Object;)Ljava/lang/StringBuilder;

    .line 133
    .line 134
    #@86
    .line 135
    invoke-virtual {v2, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    .line 136
    .line 137
    #@89
    .line 138
    invoke-virtual {v2}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    .line 139
    .line 140
    #@8c
    .line 141
    move-result-object v2

    #@8d
    .line 142
    invoke-virtual {p0, v2}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 143
    .line 144
    #@90
    .line 145
    add-int/lit8 v1, v1, 0x1

    .line 146
    #@92
    .line 147
    goto :goto_74

    #@93
    .line 148
    :cond_93
    const-string v0, "\nPlayer 1\n\n"

    .line 149
    #@95
    .line 150
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 151
    .line 152
    #@98
    .line 153
    return-void
.end method

.method public final z()V
    .registers 4

    #@0
    .line 1
    iget-byte v0, p0, Lcom/willie/mancala/MainActivity;->B:B

    .line 2
    #@2
    .line 3
    if-nez v0, :cond_a

    .line 4
    #@4
    .line 5
    const-string v0, "Enter the number of pits each player has: "

    .line 6
    #@6
    .line 7
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 8
    .line 9
    #@9
    .line 10
    return-void

    #@a
    .line 11
    :cond_a
    const/4 v1, 0x1

    #@b
    .line 12
    if-ne v0, v1, :cond_13

    .line 13
    #@d
    .line 14
    const-string v0, "Enter the number of seeds per pit: "

    .line 15
    #@f
    .line 16
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 17
    .line 18
    #@12
    .line 19
    return-void

    #@13
    .line 20
    :cond_13
    const/4 v2, 0x2

    #@14
    .line 21
    if-ne v0, v2, :cond_3c

    .line 22
    #@16
    .line 23
    invoke-virtual {p0}, Lcom/willie/mancala/MainActivity;->y()V

    .line 24
    .line 25
    #@19
    .line 26
    new-instance v0, Ljava/lang/StringBuilder;

    .line 27
    #@1b
    .line 28
    const-string v2, "Player "

    .line 29
    #@1d
    .line 30
    invoke-direct {v0, v2}, Ljava/lang/StringBuilder;-><init>(Ljava/lang/String;)V

    .line 31
    .line 32
    #@20
    .line 33
    iget-byte v2, p0, Lcom/willie/mancala/MainActivity;->E:B

    .line 34
    #@22
    .line 35
    add-int/2addr v2, v1

    #@23
    .line 36
    invoke-virtual {v0, v2}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    .line 37
    .line 38
    #@26
    .line 39
    const-string v1, ", choose a pit (1-"

    .line 40
    #@28
    .line 41
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    .line 42
    .line 43
    #@2b
    .line 44
    iget v1, p0, Lcom/willie/mancala/MainActivity;->x:I

    .line 45
    #@2d
    .line 46
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    .line 47
    .line 48
    #@30
    .line 49
    const-string v1, ") : "

    .line 50
    #@32
    .line 51
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    .line 52
    .line 53
    #@35
    .line 54
    invoke-virtual {v0}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    .line 55
    .line 56
    #@38
    .line 57
    move-result-object v0

    #@39
    .line 58
    invoke-virtual {p0, v0}, Lcom/willie/mancala/MainActivity;->s(Ljava/lang/String;)V

    .line 59
    .line 60
    #@3c
    .line 61
    :cond_3c
    return-void
.end method
