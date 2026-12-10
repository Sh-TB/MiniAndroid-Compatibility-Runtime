.class public Lorg/anothermonitor/ActivityMain;
.super Landroid/app/Activity;
.source "ActivityMain.java"

# interfaces
.implements Landroidx/core/app/ActivityCompat$OnRequestPermissionsResultCallback;


# instance fields
.field private animDuration:I

.field private cached:Z

.field private canvasLocked:Z

.field private cpuAM:Z

.field private cpuTotal:Z

.field private drawRunnable:Ljava/lang/Runnable;

.field private drawRunnableGraphic:Ljava/lang/Runnable;

.field private graphicMode:I

.field private intervalRead:I

.field private intervalUpdate:I

.field private intervalWidth:I

.field private mBChooseProcess:Landroid/widget/Button;

.field private mBHide:Landroid/widget/ToggleButton;

.field private mBMemory:Landroid/widget/Button;

.field private mBRemoveAll:Landroid/widget/Button;

.field private mCloseSettings:Landroid/widget/FrameLayout;

.field private mFormat:Ljava/text/DecimalFormat;

.field private mFormatPercent:Ljava/text/DecimalFormat;

.field private mFormatTime:Ljava/text/DecimalFormat;

.field private mHandler:Landroid/os/Handler;

.field private mHandlerVG:Landroid/os/Handler;

.field private mLButtonMenu:Landroid/widget/ImageView;

.field private mLButtonRecord:Landroid/widget/ImageView;

.field private mLCPUAM:Landroid/widget/LinearLayout;

.field private mLCPUTotal:Landroid/widget/LinearLayout;

.field private mLCached:Landroid/widget/LinearLayout;

.field private mLFeedback:Landroid/widget/LinearLayout;

.field private mLGraphicSurface:Landroid/widget/FrameLayout;

.field private mLMemAvailable:Landroid/widget/LinearLayout;

.field private mLMemFree:Landroid/widget/LinearLayout;

.field private mLMemUsed:Landroid/widget/LinearLayout;

.field private mLMenu:Landroid/widget/LinearLayout;

.field private mLParent:Landroid/widget/LinearLayout;

.field private mLProcessContainer:Landroid/widget/LinearLayout;

.field private mLSettings:Landroid/widget/FrameLayout;

.field private mLThreshold:Landroid/widget/LinearLayout;

.field private mLTopBar:Landroid/widget/LinearLayout;

.field private mLWelcome:Landroid/widget/LinearLayout;

.field private mListSelected:Ljava/util/List;
    .annotation system Ldalvik/annotation/Signature;
        value = {
            "Ljava/util/List<",
            "Ljava/util/Map<",
            "Ljava/lang/String;",
            "Ljava/lang/Object;",
            ">;>;"
        }
    .end annotation
.end field

.field private mPWMenu:Landroid/widget/PopupWindow;

.field private mPrefs:Landroid/content/SharedPreferences;

.field private mSBRead:Landroid/widget/SeekBar;

.field private mSR:Lorg/anothermonitor/ServiceReader;

.field private mServiceConnection:Landroid/content/ServiceConnection;

.field private mTVCPUAMP:Landroid/widget/TextView;

.field private mTVCPUTotalP:Landroid/widget/TextView;

.field private mTVCached:Landroid/widget/TextView;

.field private mTVCachedP:Landroid/widget/TextView;

.field private mTVMemAvailable:Landroid/widget/TextView;

.field private mTVMemAvailableP:Landroid/widget/TextView;

.field private mTVMemFree:Landroid/widget/TextView;

.field private mTVMemFreeP:Landroid/widget/TextView;

.field private mTVMemTotal:Landroid/widget/TextView;

.field private mTVMemUsed:Landroid/widget/TextView;

.field private mTVMemUsedP:Landroid/widget/TextView;

.field private mTVMemoryAM:Landroid/widget/TextView;

.field private mTVThreshold:Landroid/widget/TextView;

.field private mTVThresholdP:Landroid/widget/TextView;

.field private mThread:Ljava/lang/Thread;

.field private mVG:Lorg/anothermonitor/ViewGraphic;

.field private memAvailable:Z

.field private memFree:Z

.field private memUsed:Z

.field private navigationBarHeight:I

.field private orientation:I

.field private orientationChanged:Z

.field private processesMode:I

.field private receiverDeadProcess:Landroid/content/BroadcastReceiver;

.field private receiverFinish:Landroid/content/BroadcastReceiver;

.field private receiverSetIconRecord:Landroid/content/BroadcastReceiver;

.field private res:Landroid/content/res/Resources;

.field private sD:F

.field private settingsHeight:I

.field private settingsShown:Z

.field private statusBarHeight:I

.field private tempIntent:Landroid/content/Intent;

.field private threshold:Z


# direct methods
.method public constructor <init>()V
    .registers 3

    #@0
    .line 61
    invoke-direct {p0}, Landroid/app/Activity;-><init>()V

    #@3
    const/16 v0, 0xc8

    #@5
    .line 66
    iput v0, p0, Lorg/anothermonitor/ActivityMain;->animDuration:I

    #@7
    .line 78
    new-instance v0, Ljava/text/DecimalFormat;

    #@9
    const-string v1, "##,###,##0"

    #@b
    invoke-direct {v0, v1}, Ljava/text/DecimalFormat;-><init>(Ljava/lang/String;)V

    #@e
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->mFormat:Ljava/text/DecimalFormat;

    #@10
    new-instance v0, Ljava/text/DecimalFormat;

    #@12
    const-string v1, "##0.0"

    #@14
    invoke-direct {v0, v1}, Ljava/text/DecimalFormat;-><init>(Ljava/lang/String;)V

    #@17
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->mFormatPercent:Ljava/text/DecimalFormat;

    #@19
    new-instance v0, Ljava/text/DecimalFormat;

    #@1b
    const-string v1, "0.#"

    #@1d
    invoke-direct {v0, v1}, Ljava/text/DecimalFormat;-><init>(Ljava/lang/String;)V

    #@20
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->mFormatTime:Ljava/text/DecimalFormat;

    #@22
    .line 91
    new-instance v0, Landroid/os/Handler;

    #@24
    invoke-direct {v0}, Landroid/os/Handler;-><init>()V

    #@27
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->mHandler:Landroid/os/Handler;

    #@29
    new-instance v0, Landroid/os/Handler;

    #@2b
    invoke-direct {v0}, Landroid/os/Handler;-><init>()V

    #@2e
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->mHandlerVG:Landroid/os/Handler;

    #@30
    .line 93
    new-instance v0, Lorg/anothermonitor/ActivityMain$1;

    #@32
    invoke-direct {v0, p0}, Lorg/anothermonitor/ActivityMain$1;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@35
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->drawRunnable:Ljava/lang/Runnable;

    #@37
    new-instance v0, Lorg/anothermonitor/ActivityMain$2;

    #@39
    invoke-direct {v0, p0}, Lorg/anothermonitor/ActivityMain$2;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@3c
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->drawRunnableGraphic:Ljava/lang/Runnable;

    #@3e
    .line 166
    new-instance v0, Lorg/anothermonitor/ActivityMain$3;

    #@40
    invoke-direct {v0, p0}, Lorg/anothermonitor/ActivityMain$3;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@43
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->mServiceConnection:Landroid/content/ServiceConnection;

    #@45
    .line 225
    new-instance v0, Lorg/anothermonitor/ActivityMain$4;

    #@47
    invoke-direct {v0, p0}, Lorg/anothermonitor/ActivityMain$4;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@4a
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->receiverSetIconRecord:Landroid/content/BroadcastReceiver;

    #@4c
    new-instance v0, Lorg/anothermonitor/ActivityMain$5;

    #@4e
    invoke-direct {v0, p0}, Lorg/anothermonitor/ActivityMain$5;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@51
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->receiverDeadProcess:Landroid/content/BroadcastReceiver;

    #@53
    new-instance v0, Lorg/anothermonitor/ActivityMain$6;

    #@55
    invoke-direct {v0, p0}, Lorg/anothermonitor/ActivityMain$6;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@58
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->receiverFinish:Landroid/content/BroadcastReceiver;

    #@5a
    return-void
.end method

.method static synthetic access$000(Lorg/anothermonitor/ActivityMain;)I
    .registers 1

    #@0
    .line 61
    iget p0, p0, Lorg/anothermonitor/ActivityMain;->intervalUpdate:I

    #@2
    return p0
.end method

.method static synthetic access$002(Lorg/anothermonitor/ActivityMain;I)I
    .registers 2

    #@0
    .line 61
    iput p1, p0, Lorg/anothermonitor/ActivityMain;->intervalUpdate:I

    #@2
    return p1
.end method

.method static synthetic access$100(Lorg/anothermonitor/ActivityMain;)Landroid/os/Handler;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mHandler:Landroid/os/Handler;

    #@2
    return-object p0
.end method

.method static synthetic access$1000(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVMemUsedP:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$1100(Lorg/anothermonitor/ActivityMain;Landroid/widget/TextView;Landroid/widget/TextView;Ljava/util/List;)V
    .registers 4

    #@0
    .line 61
    invoke-direct {p0, p1, p2, p3}, Lorg/anothermonitor/ActivityMain;->setTextLabelMemory(Landroid/widget/TextView;Landroid/widget/TextView;Ljava/util/List;)V

    #@3
    return-void
.end method

.method static synthetic access$1200(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVMemAvailable:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$1300(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVMemAvailableP:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$1400(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVMemFree:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$1500(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVMemFreeP:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$1600(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVCached:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$1700(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVCachedP:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$1800(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVThreshold:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$1900(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVThresholdP:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$200(Lorg/anothermonitor/ActivityMain;)Lorg/anothermonitor/ServiceReader;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@2
    return-object p0
.end method

.method static synthetic access$2000(Lorg/anothermonitor/ActivityMain;)Landroid/widget/LinearLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLProcessContainer:Landroid/widget/LinearLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$202(Lorg/anothermonitor/ActivityMain;Lorg/anothermonitor/ServiceReader;)Lorg/anothermonitor/ServiceReader;
    .registers 2

    #@0
    .line 61
    iput-object p1, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@2
    return-object p1
.end method

.method static synthetic access$2100(Lorg/anothermonitor/ActivityMain;Landroid/widget/LinearLayout;)V
    .registers 2

    #@0
    .line 61
    invoke-direct {p0, p1}, Lorg/anothermonitor/ActivityMain;->setTextLabelCPUProcess(Landroid/widget/LinearLayout;)V

    #@3
    return-void
.end method

.method static synthetic access$2200(Lorg/anothermonitor/ActivityMain;Landroid/widget/LinearLayout;)V
    .registers 2

    #@0
    .line 61
    invoke-direct {p0, p1}, Lorg/anothermonitor/ActivityMain;->setTextLabelMemoryProcesses(Landroid/widget/LinearLayout;)V

    #@3
    return-void
.end method

.method static synthetic access$2300(Lorg/anothermonitor/ActivityMain;)Ljava/lang/Thread;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mThread:Ljava/lang/Thread;

    #@2
    return-object p0
.end method

.method static synthetic access$2302(Lorg/anothermonitor/ActivityMain;Ljava/lang/Thread;)Ljava/lang/Thread;
    .registers 2

    #@0
    .line 61
    iput-object p1, p0, Lorg/anothermonitor/ActivityMain;->mThread:Ljava/lang/Thread;

    #@2
    return-object p1
.end method

.method static synthetic access$2400(Lorg/anothermonitor/ActivityMain;)Z
    .registers 1

    #@0
    .line 61
    iget-boolean p0, p0, Lorg/anothermonitor/ActivityMain;->canvasLocked:Z

    #@2
    return p0
.end method

.method static synthetic access$2402(Lorg/anothermonitor/ActivityMain;Z)Z
    .registers 2

    #@0
    .line 61
    iput-boolean p1, p0, Lorg/anothermonitor/ActivityMain;->canvasLocked:Z

    #@2
    return p1
.end method

.method static synthetic access$2500(Lorg/anothermonitor/ActivityMain;)Lorg/anothermonitor/ViewGraphic;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mVG:Lorg/anothermonitor/ViewGraphic;

    #@2
    return-object p0
.end method

.method static synthetic access$2600(Lorg/anothermonitor/ActivityMain;)Z
    .registers 1

    #@0
    .line 61
    iget-boolean p0, p0, Lorg/anothermonitor/ActivityMain;->cpuTotal:Z

    #@2
    return p0
.end method

.method static synthetic access$2602(Lorg/anothermonitor/ActivityMain;Z)Z
    .registers 2

    #@0
    .line 61
    iput-boolean p1, p0, Lorg/anothermonitor/ActivityMain;->cpuTotal:Z

    #@2
    return p1
.end method

.method static synthetic access$2700(Lorg/anothermonitor/ActivityMain;)Z
    .registers 1

    #@0
    .line 61
    iget-boolean p0, p0, Lorg/anothermonitor/ActivityMain;->cpuAM:Z

    #@2
    return p0
.end method

.method static synthetic access$2702(Lorg/anothermonitor/ActivityMain;Z)Z
    .registers 2

    #@0
    .line 61
    iput-boolean p1, p0, Lorg/anothermonitor/ActivityMain;->cpuAM:Z

    #@2
    return p1
.end method

.method static synthetic access$2800(Lorg/anothermonitor/ActivityMain;)Z
    .registers 1

    #@0
    .line 61
    iget-boolean p0, p0, Lorg/anothermonitor/ActivityMain;->memUsed:Z

    #@2
    return p0
.end method

.method static synthetic access$2802(Lorg/anothermonitor/ActivityMain;Z)Z
    .registers 2

    #@0
    .line 61
    iput-boolean p1, p0, Lorg/anothermonitor/ActivityMain;->memUsed:Z

    #@2
    return p1
.end method

.method static synthetic access$2900(Lorg/anothermonitor/ActivityMain;)Z
    .registers 1

    #@0
    .line 61
    iget-boolean p0, p0, Lorg/anothermonitor/ActivityMain;->memAvailable:Z

    #@2
    return p0
.end method

.method static synthetic access$2902(Lorg/anothermonitor/ActivityMain;Z)Z
    .registers 2

    #@0
    .line 61
    iput-boolean p1, p0, Lorg/anothermonitor/ActivityMain;->memAvailable:Z

    #@2
    return p1
.end method

.method static synthetic access$300(Lorg/anothermonitor/ActivityMain;)Ljava/lang/Runnable;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->drawRunnableGraphic:Ljava/lang/Runnable;

    #@2
    return-object p0
.end method

.method static synthetic access$3000(Lorg/anothermonitor/ActivityMain;)Z
    .registers 1

    #@0
    .line 61
    iget-boolean p0, p0, Lorg/anothermonitor/ActivityMain;->memFree:Z

    #@2
    return p0
.end method

.method static synthetic access$3002(Lorg/anothermonitor/ActivityMain;Z)Z
    .registers 2

    #@0
    .line 61
    iput-boolean p1, p0, Lorg/anothermonitor/ActivityMain;->memFree:Z

    #@2
    return p1
.end method

.method static synthetic access$3100(Lorg/anothermonitor/ActivityMain;)Z
    .registers 1

    #@0
    .line 61
    iget-boolean p0, p0, Lorg/anothermonitor/ActivityMain;->cached:Z

    #@2
    return p0
.end method

.method static synthetic access$3102(Lorg/anothermonitor/ActivityMain;Z)Z
    .registers 2

    #@0
    .line 61
    iput-boolean p1, p0, Lorg/anothermonitor/ActivityMain;->cached:Z

    #@2
    return p1
.end method

.method static synthetic access$3200(Lorg/anothermonitor/ActivityMain;)Z
    .registers 1

    #@0
    .line 61
    iget-boolean p0, p0, Lorg/anothermonitor/ActivityMain;->threshold:Z

    #@2
    return p0
.end method

.method static synthetic access$3202(Lorg/anothermonitor/ActivityMain;Z)Z
    .registers 2

    #@0
    .line 61
    iput-boolean p1, p0, Lorg/anothermonitor/ActivityMain;->threshold:Z

    #@2
    return p1
.end method

.method static synthetic access$3300(Lorg/anothermonitor/ActivityMain;)V
    .registers 1

    #@0
    .line 61
    invoke-direct {p0}, Lorg/anothermonitor/ActivityMain;->setIconRecording()V

    #@3
    return-void
.end method

.method static synthetic access$3400(Lorg/anothermonitor/ActivityMain;)Ljava/text/DecimalFormat;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mFormat:Ljava/text/DecimalFormat;

    #@2
    return-object p0
.end method

.method static synthetic access$3500(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVMemTotal:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$3600(Lorg/anothermonitor/ActivityMain;)Landroid/widget/LinearLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLCPUTotal:Landroid/widget/LinearLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$3700(Lorg/anothermonitor/ActivityMain;ZLandroid/widget/LinearLayout;)V
    .registers 3

    #@0
    .line 61
    invoke-direct {p0, p1, p2}, Lorg/anothermonitor/ActivityMain;->switchParameter(ZLandroid/widget/LinearLayout;)V

    #@3
    return-void
.end method

.method static synthetic access$3800(Lorg/anothermonitor/ActivityMain;)Landroid/widget/LinearLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLCPUAM:Landroid/widget/LinearLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$3900(Lorg/anothermonitor/ActivityMain;)Landroid/widget/LinearLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLMemUsed:Landroid/widget/LinearLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$400(Lorg/anothermonitor/ActivityMain;)Landroid/os/Handler;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mHandlerVG:Landroid/os/Handler;

    #@2
    return-object p0
.end method

.method static synthetic access$4000(Lorg/anothermonitor/ActivityMain;)Landroid/widget/LinearLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLMemAvailable:Landroid/widget/LinearLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$4100(Lorg/anothermonitor/ActivityMain;)Landroid/widget/LinearLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLMemFree:Landroid/widget/LinearLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$4200(Lorg/anothermonitor/ActivityMain;)Landroid/widget/LinearLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLCached:Landroid/widget/LinearLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$4300(Lorg/anothermonitor/ActivityMain;)Landroid/widget/LinearLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLThreshold:Landroid/widget/LinearLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$4400(Lorg/anothermonitor/ActivityMain;)Ljava/lang/Runnable;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->drawRunnable:Ljava/lang/Runnable;

    #@2
    return-object p0
.end method

.method static synthetic access$4500(Lorg/anothermonitor/ActivityMain;)Landroid/content/Intent;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->tempIntent:Landroid/content/Intent;

    #@2
    return-object p0
.end method

.method static synthetic access$4502(Lorg/anothermonitor/ActivityMain;Landroid/content/Intent;)Landroid/content/Intent;
    .registers 2

    #@0
    .line 61
    iput-object p1, p0, Lorg/anothermonitor/ActivityMain;->tempIntent:Landroid/content/Intent;

    #@2
    return-object p1
.end method

.method static synthetic access$4600(Lorg/anothermonitor/ActivityMain;Ljava/util/Map;)V
    .registers 2

    #@0
    .line 61
    invoke-direct {p0, p1}, Lorg/anothermonitor/ActivityMain;->switchParameterForProcess(Ljava/util/Map;)V

    #@3
    return-void
.end method

.method static synthetic access$4700(Lorg/anothermonitor/ActivityMain;)I
    .registers 1

    #@0
    .line 61
    iget p0, p0, Lorg/anothermonitor/ActivityMain;->graphicMode:I

    #@2
    return p0
.end method

.method static synthetic access$4702(Lorg/anothermonitor/ActivityMain;I)I
    .registers 2

    #@0
    .line 61
    iput p1, p0, Lorg/anothermonitor/ActivityMain;->graphicMode:I

    #@2
    return p1
.end method

.method static synthetic access$4800(Lorg/anothermonitor/ActivityMain;)Landroid/content/SharedPreferences;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@2
    return-object p0
.end method

.method static synthetic access$4900(Lorg/anothermonitor/ActivityMain;)Landroid/widget/ToggleButton;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mBHide:Landroid/widget/ToggleButton;

    #@2
    return-object p0
.end method

.method static synthetic access$500(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVCPUTotalP:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$5000(Lorg/anothermonitor/ActivityMain;)Landroid/widget/Button;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mBMemory:Landroid/widget/Button;

    #@2
    return-object p0
.end method

.method static synthetic access$5100(Lorg/anothermonitor/ActivityMain;)Landroid/widget/PopupWindow;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mPWMenu:Landroid/widget/PopupWindow;

    #@2
    return-object p0
.end method

.method static synthetic access$5200(Lorg/anothermonitor/ActivityMain;)Landroid/widget/LinearLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLTopBar:Landroid/widget/LinearLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$5300(Lorg/anothermonitor/ActivityMain;)I
    .registers 1

    #@0
    .line 61
    iget p0, p0, Lorg/anothermonitor/ActivityMain;->statusBarHeight:I

    #@2
    return p0
.end method

.method static synthetic access$5400(Lorg/anothermonitor/ActivityMain;)Landroid/widget/FrameLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLSettings:Landroid/widget/FrameLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$5500(Lorg/anothermonitor/ActivityMain;)I
    .registers 1

    #@0
    .line 61
    iget p0, p0, Lorg/anothermonitor/ActivityMain;->settingsHeight:I

    #@2
    return p0
.end method

.method static synthetic access$5502(Lorg/anothermonitor/ActivityMain;I)I
    .registers 2

    #@0
    .line 61
    iput p1, p0, Lorg/anothermonitor/ActivityMain;->settingsHeight:I

    #@2
    return p1
.end method

.method static synthetic access$5600(Lorg/anothermonitor/ActivityMain;)V
    .registers 1

    #@0
    .line 61
    invoke-direct {p0}, Lorg/anothermonitor/ActivityMain;->showSettings()V

    #@3
    return-void
.end method

.method static synthetic access$5700(Lorg/anothermonitor/ActivityMain;)Landroid/widget/FrameLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLGraphicSurface:Landroid/widget/FrameLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$5800(Lorg/anothermonitor/ActivityMain;)I
    .registers 1

    #@0
    .line 61
    iget p0, p0, Lorg/anothermonitor/ActivityMain;->navigationBarHeight:I

    #@2
    return p0
.end method

.method static synthetic access$5900(Lorg/anothermonitor/ActivityMain;)Ljava/util/List;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mListSelected:Ljava/util/List;

    #@2
    return-object p0
.end method

.method static synthetic access$600(Lorg/anothermonitor/ActivityMain;Landroid/widget/TextView;Landroid/widget/TextView;Ljava/util/List;[Ljava/util/List;)V
    .registers 5

    #@0
    .line 61
    invoke-direct {p0, p1, p2, p3, p4}, Lorg/anothermonitor/ActivityMain;->setTextLabelCPU(Landroid/widget/TextView;Landroid/widget/TextView;Ljava/util/List;[Ljava/util/List;)V

    #@3
    return-void
.end method

.method static synthetic access$6000(Lorg/anothermonitor/ActivityMain;)Landroid/widget/Button;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mBRemoveAll:Landroid/widget/Button;

    #@2
    return-object p0
.end method

.method static synthetic access$6100(Lorg/anothermonitor/ActivityMain;)Landroid/widget/SeekBar;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mSBRead:Landroid/widget/SeekBar;

    #@2
    return-object p0
.end method

.method static synthetic access$6200(Lorg/anothermonitor/ActivityMain;)Ljava/text/DecimalFormat;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mFormatTime:Ljava/text/DecimalFormat;

    #@2
    return-object p0
.end method

.method static synthetic access$6300(Lorg/anothermonitor/ActivityMain;)V
    .registers 1

    #@0
    .line 61
    invoke-direct {p0}, Lorg/anothermonitor/ActivityMain;->hideSettings()V

    #@3
    return-void
.end method

.method static synthetic access$6400(Lorg/anothermonitor/ActivityMain;)I
    .registers 1

    #@0
    .line 61
    iget p0, p0, Lorg/anothermonitor/ActivityMain;->intervalRead:I

    #@2
    return p0
.end method

.method static synthetic access$6402(Lorg/anothermonitor/ActivityMain;I)I
    .registers 2

    #@0
    .line 61
    iput p1, p0, Lorg/anothermonitor/ActivityMain;->intervalRead:I

    #@2
    return p1
.end method

.method static synthetic access$6502(Lorg/anothermonitor/ActivityMain;I)I
    .registers 2

    #@0
    .line 61
    iput p1, p0, Lorg/anothermonitor/ActivityMain;->intervalWidth:I

    #@2
    return p1
.end method

.method static synthetic access$6600(Lorg/anothermonitor/ActivityMain;)F
    .registers 1

    #@0
    .line 61
    iget p0, p0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@2
    return p0
.end method

.method static synthetic access$6700(Lorg/anothermonitor/ActivityMain;)Landroid/widget/LinearLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$6702(Lorg/anothermonitor/ActivityMain;Landroid/widget/LinearLayout;)Landroid/widget/LinearLayout;
    .registers 2

    #@0
    .line 61
    iput-object p1, p0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@2
    return-object p1
.end method

.method static synthetic access$6800(Lorg/anothermonitor/ActivityMain;)I
    .registers 1

    #@0
    .line 61
    iget p0, p0, Lorg/anothermonitor/ActivityMain;->animDuration:I

    #@2
    return p0
.end method

.method static synthetic access$6900(Lorg/anothermonitor/ActivityMain;)Landroid/content/res/Resources;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@2
    return-object p0
.end method

.method static synthetic access$700(Lorg/anothermonitor/ActivityMain;)I
    .registers 1

    #@0
    .line 61
    iget p0, p0, Lorg/anothermonitor/ActivityMain;->processesMode:I

    #@2
    return p0
.end method

.method static synthetic access$7000(Lorg/anothermonitor/ActivityMain;)Landroid/widget/LinearLayout;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mLFeedback:Landroid/widget/LinearLayout;

    #@2
    return-object p0
.end method

.method static synthetic access$7002(Lorg/anothermonitor/ActivityMain;Landroid/widget/LinearLayout;)Landroid/widget/LinearLayout;
    .registers 2

    #@0
    .line 61
    iput-object p1, p0, Lorg/anothermonitor/ActivityMain;->mLFeedback:Landroid/widget/LinearLayout;

    #@2
    return-object p1
.end method

.method static synthetic access$702(Lorg/anothermonitor/ActivityMain;I)I
    .registers 2

    #@0
    .line 61
    iput p1, p0, Lorg/anothermonitor/ActivityMain;->processesMode:I

    #@2
    return p1
.end method

.method static synthetic access$800(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVCPUAMP:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method static synthetic access$900(Lorg/anothermonitor/ActivityMain;)Landroid/widget/TextView;
    .registers 1

    #@0
    .line 61
    iget-object p0, p0, Lorg/anothermonitor/ActivityMain;->mTVMemUsed:Landroid/widget/TextView;

    #@2
    return-object p0
.end method

.method private getColourForProcess(I)I
    .registers 3

    #@0
    if-nez p1, :cond_c

    #@2
    .line 1141
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@4
    const v0, 0x7f05011c

    #@7
    invoke-virtual {p1, v0}, Landroid/content/res/Resources;->getColor(I)I

    #@a
    move-result p1

    #@b
    return p1

    #@c
    :cond_c
    const/4 v0, 0x1

    #@d
    if-ne p1, v0, :cond_19

    #@f
    .line 1143
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@11
    const v0, 0x7f05011d

    #@14
    invoke-virtual {p1, v0}, Landroid/content/res/Resources;->getColor(I)I

    #@17
    move-result p1

    #@18
    return p1

    #@19
    :cond_19
    const/4 v0, 0x2

    #@1a
    if-ne p1, v0, :cond_26

    #@1c
    .line 1145
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@1e
    const v0, 0x7f05011e

    #@21
    invoke-virtual {p1, v0}, Landroid/content/res/Resources;->getColor(I)I

    #@24
    move-result p1

    #@25
    return p1

    #@26
    :cond_26
    const/4 v0, 0x3

    #@27
    if-ne p1, v0, :cond_33

    #@29
    .line 1147
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@2b
    const v0, 0x7f05011f

    #@2e
    invoke-virtual {p1, v0}, Landroid/content/res/Resources;->getColor(I)I

    #@31
    move-result p1

    #@32
    return p1

    #@33
    :cond_33
    const/4 v0, 0x4

    #@34
    if-ne p1, v0, :cond_40

    #@36
    .line 1149
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@38
    const v0, 0x7f050120

    #@3b
    invoke-virtual {p1, v0}, Landroid/content/res/Resources;->getColor(I)I

    #@3e
    move-result p1

    #@3f
    return p1

    #@40
    :cond_40
    const/4 v0, 0x5

    #@41
    if-ne p1, v0, :cond_4d

    #@43
    .line 1151
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@45
    const v0, 0x7f050121

    #@48
    invoke-virtual {p1, v0}, Landroid/content/res/Resources;->getColor(I)I

    #@4b
    move-result p1

    #@4c
    return p1

    #@4d
    :cond_4d
    const/4 v0, 0x6

    #@4e
    if-ne p1, v0, :cond_5a

    #@50
    .line 1153
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@52
    const v0, 0x7f05011a

    #@55
    invoke-virtual {p1, v0}, Landroid/content/res/Resources;->getColor(I)I

    #@58
    move-result p1

    #@59
    return p1

    #@5a
    :cond_5a
    const/4 v0, 0x7

    #@5b
    if-ne p1, v0, :cond_67

    #@5d
    .line 1155
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@5f
    const v0, 0x7f05011b

    #@62
    invoke-virtual {p1, v0}, Landroid/content/res/Resources;->getColor(I)I

    #@65
    move-result p1

    #@66
    return p1

    #@67
    :cond_67
    add-int/lit8 p1, p1, -0x8

    #@69
    .line 1157
    invoke-direct {p0, p1}, Lorg/anothermonitor/ActivityMain;->getColourForProcess(I)I

    #@6c
    move-result p1

    #@6d
    return p1
.end method

.method private hideSettings()V
    .registers 5

    #@0
    const/4 v0, 0x0

    #@1
    .line 977
    iput-boolean v0, p0, Lorg/anothermonitor/ActivityMain;->settingsShown:Z

    #@3
    .line 978
    iget-object v1, p0, Lorg/anothermonitor/ActivityMain;->mLGraphicSurface:Landroid/widget/FrameLayout;

    #@5
    const/4 v2, 0x1

    #@6
    invoke-virtual {v1, v2}, Landroid/widget/FrameLayout;->setEnabled(Z)V

    #@9
    const/4 v1, 0x2

    #@a
    new-array v1, v1, [I

    #@c
    .line 980
    iget v3, p0, Lorg/anothermonitor/ActivityMain;->settingsHeight:I

    #@e
    aput v3, v1, v0

    #@10
    aput v0, v1, v2

    #@12
    invoke-static {v1}, Landroid/animation/ValueAnimator;->ofInt([I)Landroid/animation/ValueAnimator;

    #@15
    move-result-object v0

    #@16
    .line 981
    iget v1, p0, Lorg/anothermonitor/ActivityMain;->animDuration:I

    #@18
    int-to-long v1, v1

    #@19
    invoke-virtual {v0, v1, v2}, Landroid/animation/ValueAnimator;->setDuration(J)Landroid/animation/ValueAnimator;

    #@1c
    .line 982
    new-instance v1, Lorg/anothermonitor/ActivityMain$41;

    #@1e
    invoke-direct {v1, p0}, Lorg/anothermonitor/ActivityMain$41;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@21
    invoke-virtual {v0, v1}, Landroid/animation/ValueAnimator;->addUpdateListener(Landroid/animation/ValueAnimator$AnimatorUpdateListener;)V

    #@24
    .line 990
    invoke-virtual {v0}, Landroid/animation/ValueAnimator;->start()V

    #@27
    return-void
.end method

.method private setIconRecording()V
    .registers 3

    #@0
    .line 1122
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@2
    if-nez v0, :cond_5

    #@4
    return-void

    #@5
    .line 1124
    :cond_5
    invoke-virtual {v0}, Lorg/anothermonitor/ServiceReader;->isRecording()Z

    #@8
    move-result v0

    #@9
    if-eqz v0, :cond_1f

    #@b
    .line 1125
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mSBRead:Landroid/widget/SeekBar;

    #@d
    const/4 v1, 0x0

    #@e
    invoke-virtual {v0, v1}, Landroid/widget/SeekBar;->setEnabled(Z)V

    #@11
    .line 1126
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mBChooseProcess:Landroid/widget/Button;

    #@13
    invoke-virtual {v0, v1}, Landroid/widget/Button;->setEnabled(Z)V

    #@16
    .line 1127
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mLButtonRecord:Landroid/widget/ImageView;

    #@18
    const v1, 0x7f070066

    #@1b
    invoke-virtual {v0, v1}, Landroid/widget/ImageView;->setImageResource(I)V

    #@1e
    goto :goto_32

    #@1f
    .line 1129
    :cond_1f
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mSBRead:Landroid/widget/SeekBar;

    #@21
    const/4 v1, 0x1

    #@22
    invoke-virtual {v0, v1}, Landroid/widget/SeekBar;->setEnabled(Z)V

    #@25
    .line 1130
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mBChooseProcess:Landroid/widget/Button;

    #@27
    invoke-virtual {v0, v1}, Landroid/widget/Button;->setEnabled(Z)V

    #@2a
    .line 1131
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mLButtonRecord:Landroid/widget/ImageView;

    #@2c
    const v1, 0x7f070065

    #@2f
    invoke-virtual {v0, v1}, Landroid/widget/ImageView;->setImageResource(I)V

    #@32
    :goto_32
    return-void
.end method

.method private varargs setTextLabelCPU(Landroid/widget/TextView;Landroid/widget/TextView;Ljava/util/List;[Ljava/util/List;)V
    .registers 9
    .annotation system Ldalvik/annotation/Signature;
        value = {
            "(",
            "Landroid/widget/TextView;",
            "Landroid/widget/TextView;",
            "Ljava/util/List<",
            "Ljava/lang/Float;",
            ">;[",
            "Ljava/util/List<",
            "Ljava/lang/Integer;",
            ">;)V"
        }
    .end annotation

    #@0
    .line 1060
    array-length p1, p4

    #@1
    const-string v0, "%"

    #@3
    const/4 v1, 0x0

    #@4
    const/4 v2, 0x1

    #@5
    if-ne p1, v2, :cond_5f

    #@7
    .line 1061
    new-instance p1, Ljava/lang/StringBuilder;

    #@9
    invoke-direct {p1}, Ljava/lang/StringBuilder;-><init>()V

    #@c
    iget-object p3, p0, Lorg/anothermonitor/ActivityMain;->mFormatPercent:Ljava/text/DecimalFormat;

    #@e
    aget-object v2, p4, v1

    #@10
    invoke-interface {v2, v1}, Ljava/util/List;->get(I)Ljava/lang/Object;

    #@13
    move-result-object v2

    #@14
    check-cast v2, Ljava/lang/Integer;

    #@16
    invoke-virtual {v2}, Ljava/lang/Integer;->intValue()I

    #@19
    move-result v2

    #@1a
    mul-int/lit8 v2, v2, 0x64

    #@1c
    int-to-float v2, v2

    #@1d
    iget-object v3, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@1f
    invoke-virtual {v3}, Lorg/anothermonitor/ServiceReader;->getMemTotal()I

    #@22
    move-result v3

    #@23
    int-to-float v3, v3

    #@24
    div-float/2addr v2, v3

    #@25
    float-to-double v2, v2

    #@26
    invoke-virtual {p3, v2, v3}, Ljava/text/DecimalFormat;->format(D)Ljava/lang/String;

    #@29
    move-result-object p3

    #@2a
    invoke-virtual {p1, p3}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@2d
    invoke-virtual {p1, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@30
    invoke-virtual {p1}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@33
    move-result-object p1

    #@34
    invoke-virtual {p2, p1}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@37
    .line 1062
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->mTVMemoryAM:Landroid/widget/TextView;

    #@39
    invoke-virtual {p1, v1}, Landroid/widget/TextView;->setVisibility(I)V

    #@3c
    .line 1063
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->mTVMemoryAM:Landroid/widget/TextView;

    #@3e
    new-instance p2, Ljava/lang/StringBuilder;

    #@40
    invoke-direct {p2}, Ljava/lang/StringBuilder;-><init>()V

    #@43
    iget-object p3, p0, Lorg/anothermonitor/ActivityMain;->mFormat:Ljava/text/DecimalFormat;

    #@45
    aget-object p4, p4, v1

    #@47
    invoke-interface {p4, v1}, Ljava/util/List;->get(I)Ljava/lang/Object;

    #@4a
    move-result-object p4

    #@4b
    invoke-virtual {p3, p4}, Ljava/text/DecimalFormat;->format(Ljava/lang/Object;)Ljava/lang/String;

    #@4e
    move-result-object p3

    #@4f
    invoke-virtual {p2, p3}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@52
    const-string p3, "kB"

    #@54
    invoke-virtual {p2, p3}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@57
    invoke-virtual {p2}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@5a
    move-result-object p2

    #@5b
    invoke-virtual {p1, p2}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@5e
    goto :goto_87

    #@5f
    .line 1064
    :cond_5f
    invoke-interface {p3}, Ljava/util/List;->isEmpty()Z

    #@62
    move-result p1

    #@63
    if-nez p1, :cond_87

    #@65
    .line 1065
    new-instance p1, Ljava/lang/StringBuilder;

    #@67
    invoke-direct {p1}, Ljava/lang/StringBuilder;-><init>()V

    #@6a
    iget-object p4, p0, Lorg/anothermonitor/ActivityMain;->mFormatPercent:Ljava/text/DecimalFormat;

    #@6c
    invoke-interface {p3, v1}, Ljava/util/List;->get(I)Ljava/lang/Object;

    #@6f
    move-result-object p3

    #@70
    invoke-virtual {p4, p3}, Ljava/text/DecimalFormat;->format(Ljava/lang/Object;)Ljava/lang/String;

    #@73
    move-result-object p3

    #@74
    invoke-virtual {p1, p3}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@77
    invoke-virtual {p1, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@7a
    invoke-virtual {p1}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@7d
    move-result-object p1

    #@7e
    invoke-virtual {p2, p1}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@81
    .line 1066
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->mTVMemoryAM:Landroid/widget/TextView;

    #@83
    const/4 p2, 0x4

    #@84
    invoke-virtual {p1, p2}, Landroid/widget/TextView;->setVisibility(I)V

    #@87
    :cond_87
    :goto_87
    return-void
.end method

.method private setTextLabelCPUProcess(Landroid/widget/LinearLayout;)V
    .registers 9

    #@0
    .line 1087
    invoke-virtual {p1}, Landroid/widget/LinearLayout;->getTag()Ljava/lang/Object;

    #@3
    move-result-object v0

    #@4
    check-cast v0, Ljava/util/Map;

    #@6
    if-eqz v0, :cond_a5

    #@8
    const-string v1, "finalValue"

    #@a
    .line 1089
    invoke-interface {v0, v1}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@d
    move-result-object v2

    #@e
    if-eqz v2, :cond_a5

    #@10
    invoke-interface {v0, v1}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@13
    move-result-object v2

    #@14
    check-cast v2, Ljava/util/List;

    #@16
    invoke-interface {v2}, Ljava/util/List;->size()I

    #@19
    move-result v2

    #@1a
    if-eqz v2, :cond_a5

    #@1c
    const-string v2, "pPTD"

    #@1e
    .line 1090
    invoke-interface {v0, v2}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@21
    move-result-object v3

    #@22
    if-eqz v3, :cond_a5

    #@24
    invoke-interface {v0, v2}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@27
    move-result-object v3

    #@28
    check-cast v3, Ljava/util/List;

    #@2a
    invoke-interface {v3}, Ljava/util/List;->isEmpty()Z

    #@2d
    move-result v3

    #@2e
    if-nez v3, :cond_a5

    #@30
    const-string v3, "pDead"

    #@32
    .line 1091
    invoke-interface {v0, v3}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@35
    move-result-object v3

    #@36
    if-nez v3, :cond_a5

    #@38
    .line 1092
    iget v3, p0, Lorg/anothermonitor/ActivityMain;->processesMode:I

    #@3a
    const-string v4, "%"

    #@3c
    const/4 v5, 0x0

    #@3d
    const v6, 0x7f080059

    #@40
    if-nez v3, :cond_6b

    #@42
    .line 1093
    invoke-virtual {p1, v6}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@45
    move-result-object p1

    #@46
    check-cast p1, Landroid/widget/TextView;

    #@48
    new-instance v2, Ljava/lang/StringBuilder;

    #@4a
    invoke-direct {v2}, Ljava/lang/StringBuilder;-><init>()V

    #@4d
    iget-object v3, p0, Lorg/anothermonitor/ActivityMain;->mFormatPercent:Ljava/text/DecimalFormat;

    #@4f
    invoke-interface {v0, v1}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@52
    move-result-object v0

    #@53
    check-cast v0, Ljava/util/List;

    #@55
    invoke-interface {v0, v5}, Ljava/util/List;->get(I)Ljava/lang/Object;

    #@58
    move-result-object v0

    #@59
    invoke-virtual {v3, v0}, Ljava/text/DecimalFormat;->format(Ljava/lang/Object;)Ljava/lang/String;

    #@5c
    move-result-object v0

    #@5d
    invoke-virtual {v2, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@60
    invoke-virtual {v2, v4}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@63
    invoke-virtual {v2}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@66
    move-result-object v0

    #@67
    invoke-virtual {p1, v0}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@6a
    goto :goto_a5

    #@6b
    .line 1094
    :cond_6b
    invoke-virtual {p1, v6}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@6e
    move-result-object p1

    #@6f
    check-cast p1, Landroid/widget/TextView;

    #@71
    new-instance v1, Ljava/lang/StringBuilder;

    #@73
    invoke-direct {v1}, Ljava/lang/StringBuilder;-><init>()V

    #@76
    iget-object v3, p0, Lorg/anothermonitor/ActivityMain;->mFormatPercent:Ljava/text/DecimalFormat;

    #@78
    invoke-interface {v0, v2}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@7b
    move-result-object v0

    #@7c
    check-cast v0, Ljava/util/List;

    #@7e
    invoke-interface {v0, v5}, Ljava/util/List;->get(I)Ljava/lang/Object;

    #@81
    move-result-object v0

    #@82
    check-cast v0, Ljava/lang/Integer;

    #@84
    invoke-virtual {v0}, Ljava/lang/Integer;->intValue()I

    #@87
    move-result v0

    #@88
    mul-int/lit8 v0, v0, 0x64

    #@8a
    int-to-float v0, v0

    #@8b
    iget-object v2, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@8d
    invoke-virtual {v2}, Lorg/anothermonitor/ServiceReader;->getMemTotal()I

    #@90
    move-result v2

    #@91
    int-to-float v2, v2

    #@92
    div-float/2addr v0, v2

    #@93
    float-to-double v5, v0

    #@94
    invoke-virtual {v3, v5, v6}, Ljava/text/DecimalFormat;->format(D)Ljava/lang/String;

    #@97
    move-result-object v0

    #@98
    invoke-virtual {v1, v0}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@9b
    invoke-virtual {v1, v4}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@9e
    invoke-virtual {v1}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@a1
    move-result-object v0

    #@a2
    invoke-virtual {p1, v0}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@a5
    :cond_a5
    :goto_a5
    return-void
.end method

.method private setTextLabelMemory(Landroid/widget/TextView;Landroid/widget/TextView;Ljava/util/List;)V
    .registers 9
    .annotation system Ldalvik/annotation/Signature;
        value = {
            "(",
            "Landroid/widget/TextView;",
            "Landroid/widget/TextView;",
            "Ljava/util/List<",
            "Ljava/lang/String;",
            ">;)V"
        }
    .end annotation

    #@0
    .line 1075
    invoke-interface {p3}, Ljava/util/List;->isEmpty()Z

    #@3
    move-result v0

    #@4
    if-nez v0, :cond_5c

    #@6
    .line 1076
    new-instance v0, Ljava/lang/StringBuilder;

    #@8
    invoke-direct {v0}, Ljava/lang/StringBuilder;-><init>()V

    #@b
    iget-object v1, p0, Lorg/anothermonitor/ActivityMain;->mFormat:Ljava/text/DecimalFormat;

    #@d
    const/4 v2, 0x0

    #@e
    invoke-interface {p3, v2}, Ljava/util/List;->get(I)Ljava/lang/Object;

    #@11
    move-result-object v3

    #@12
    check-cast v3, Ljava/lang/String;

    #@14
    invoke-static {v3}, Ljava/lang/Integer;->parseInt(Ljava/lang/String;)I

    #@17
    move-result v3

    #@18
    int-to-long v3, v3

    #@19
    invoke-virtual {v1, v3, v4}, Ljava/text/DecimalFormat;->format(J)Ljava/lang/String;

    #@1c
    move-result-object v1

    #@1d
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@20
    const-string v1, "kB"

    #@22
    invoke-virtual {v0, v1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@25
    invoke-virtual {v0}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@28
    move-result-object v0

    #@29
    invoke-virtual {p1, v0}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@2c
    .line 1077
    new-instance p1, Ljava/lang/StringBuilder;

    #@2e
    invoke-direct {p1}, Ljava/lang/StringBuilder;-><init>()V

    #@31
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mFormatPercent:Ljava/text/DecimalFormat;

    #@33
    invoke-interface {p3, v2}, Ljava/util/List;->get(I)Ljava/lang/Object;

    #@36
    move-result-object p3

    #@37
    check-cast p3, Ljava/lang/String;

    #@39
    invoke-static {p3}, Ljava/lang/Integer;->parseInt(Ljava/lang/String;)I

    #@3c
    move-result p3

    #@3d
    mul-int/lit8 p3, p3, 0x64

    #@3f
    int-to-float p3, p3

    #@40
    iget-object v1, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@42
    invoke-virtual {v1}, Lorg/anothermonitor/ServiceReader;->getMemTotal()I

    #@45
    move-result v1

    #@46
    int-to-float v1, v1

    #@47
    div-float/2addr p3, v1

    #@48
    float-to-double v1, p3

    #@49
    invoke-virtual {v0, v1, v2}, Ljava/text/DecimalFormat;->format(D)Ljava/lang/String;

    #@4c
    move-result-object p3

    #@4d
    invoke-virtual {p1, p3}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@50
    const-string p3, "%"

    #@52
    invoke-virtual {p1, p3}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@55
    invoke-virtual {p1}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@58
    move-result-object p1

    #@59
    invoke-virtual {p2, p1}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@5c
    :cond_5c
    return-void
.end method

.method private setTextLabelMemoryProcesses(Landroid/widget/LinearLayout;)V
    .registers 7

    #@0
    const v0, 0x7f080056

    #@3
    .line 1103
    invoke-virtual {p1, v0}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@6
    move-result-object v0

    #@7
    check-cast v0, Landroid/widget/TextView;

    #@9
    .line 1104
    iget v1, p0, Lorg/anothermonitor/ActivityMain;->processesMode:I

    #@b
    if-nez v1, :cond_12

    #@d
    const/4 p1, 0x4

    #@e
    .line 1105
    invoke-virtual {v0, p1}, Landroid/widget/TextView;->setVisibility(I)V

    #@11
    goto :goto_5e

    #@12
    .line 1107
    :cond_12
    invoke-virtual {p1}, Landroid/widget/LinearLayout;->getTag()Ljava/lang/Object;

    #@15
    move-result-object p1

    #@16
    check-cast p1, Ljava/util/Map;

    #@18
    if-eqz p1, :cond_5e

    #@1a
    const-string v1, "pPTD"

    #@1c
    .line 1109
    invoke-interface {p1, v1}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@1f
    move-result-object v2

    #@20
    if-eqz v2, :cond_5e

    #@22
    invoke-interface {p1, v1}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@25
    move-result-object v2

    #@26
    check-cast v2, Ljava/util/List;

    #@28
    invoke-interface {v2}, Ljava/util/List;->isEmpty()Z

    #@2b
    move-result v2

    #@2c
    if-nez v2, :cond_5e

    #@2e
    const-string v2, "pDead"

    #@30
    .line 1110
    invoke-interface {p1, v2}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@33
    move-result-object v2

    #@34
    if-nez v2, :cond_5e

    #@36
    const/4 v2, 0x0

    #@37
    .line 1111
    invoke-virtual {v0, v2}, Landroid/widget/TextView;->setVisibility(I)V

    #@3a
    .line 1112
    new-instance v3, Ljava/lang/StringBuilder;

    #@3c
    invoke-direct {v3}, Ljava/lang/StringBuilder;-><init>()V

    #@3f
    iget-object v4, p0, Lorg/anothermonitor/ActivityMain;->mFormat:Ljava/text/DecimalFormat;

    #@41
    invoke-interface {p1, v1}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@44
    move-result-object p1

    #@45
    check-cast p1, Ljava/util/List;

    #@47
    invoke-interface {p1, v2}, Ljava/util/List;->get(I)Ljava/lang/Object;

    #@4a
    move-result-object p1

    #@4b
    invoke-virtual {v4, p1}, Ljava/text/DecimalFormat;->format(Ljava/lang/Object;)Ljava/lang/String;

    #@4e
    move-result-object p1

    #@4f
    invoke-virtual {v3, p1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@52
    const-string p1, "kB"

    #@54
    invoke-virtual {v3, p1}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@57
    invoke-virtual {v3}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@5a
    move-result-object p1

    #@5b
    invoke-virtual {v0, p1}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@5e
    :cond_5e
    :goto_5e
    return-void
.end method

.method private showSettings()V
    .registers 4

    #@0
    const/4 v0, 0x1

    #@1
    .line 950
    iput-boolean v0, p0, Lorg/anothermonitor/ActivityMain;->settingsShown:Z

    #@3
    .line 951
    iget-object v1, p0, Lorg/anothermonitor/ActivityMain;->mLGraphicSurface:Landroid/widget/FrameLayout;

    #@5
    const/4 v2, 0x0

    #@6
    invoke-virtual {v1, v2}, Landroid/widget/FrameLayout;->setEnabled(Z)V

    #@9
    const/4 v1, 0x2

    #@a
    new-array v1, v1, [I

    #@c
    aput v2, v1, v2

    #@e
    .line 959
    iget v2, p0, Lorg/anothermonitor/ActivityMain;->settingsHeight:I

    #@10
    aput v2, v1, v0

    #@12
    invoke-static {v1}, Landroid/animation/ValueAnimator;->ofInt([I)Landroid/animation/ValueAnimator;

    #@15
    move-result-object v0

    #@16
    .line 960
    iget v1, p0, Lorg/anothermonitor/ActivityMain;->animDuration:I

    #@18
    int-to-long v1, v1

    #@19
    invoke-virtual {v0, v1, v2}, Landroid/animation/ValueAnimator;->setDuration(J)Landroid/animation/ValueAnimator;

    #@1c
    .line 961
    new-instance v1, Lorg/anothermonitor/ActivityMain$40;

    #@1e
    invoke-direct {v1, p0}, Lorg/anothermonitor/ActivityMain$40;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@21
    invoke-virtual {v0, v1}, Landroid/animation/ValueAnimator;->addUpdateListener(Landroid/animation/ValueAnimator$AnimatorUpdateListener;)V

    #@24
    .line 969
    invoke-virtual {v0}, Landroid/animation/ValueAnimator;->start()V

    #@27
    return-void
.end method

.method private switchParameter(ZLandroid/widget/LinearLayout;)V
    .registers 12

    #@0
    .line 998
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@2
    if-nez v0, :cond_5

    #@4
    return-void

    #@5
    .line 1001
    :cond_5
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@7
    invoke-interface {v0}, Landroid/content/SharedPreferences;->edit()Landroid/content/SharedPreferences$Editor;

    #@a
    move-result-object v0

    #@b
    iget-boolean v1, p0, Lorg/anothermonitor/ActivityMain;->cpuTotal:Z

    #@d
    const-string v2, "cpuTotalD"

    #@f
    .line 1002
    invoke-interface {v0, v2, v1}, Landroid/content/SharedPreferences$Editor;->putBoolean(Ljava/lang/String;Z)Landroid/content/SharedPreferences$Editor;

    #@12
    move-result-object v0

    #@13
    iget-boolean v1, p0, Lorg/anothermonitor/ActivityMain;->cpuAM:Z

    #@15
    const-string v2, "cpuAMD"

    #@17
    .line 1003
    invoke-interface {v0, v2, v1}, Landroid/content/SharedPreferences$Editor;->putBoolean(Ljava/lang/String;Z)Landroid/content/SharedPreferences$Editor;

    #@1a
    move-result-object v0

    #@1b
    iget-boolean v1, p0, Lorg/anothermonitor/ActivityMain;->memUsed:Z

    #@1d
    const-string v2, "memUsedD"

    #@1f
    .line 1005
    invoke-interface {v0, v2, v1}, Landroid/content/SharedPreferences$Editor;->putBoolean(Ljava/lang/String;Z)Landroid/content/SharedPreferences$Editor;

    #@22
    move-result-object v0

    #@23
    iget-boolean v1, p0, Lorg/anothermonitor/ActivityMain;->memAvailable:Z

    #@25
    const-string v2, "memAvailableD"

    #@27
    .line 1006
    invoke-interface {v0, v2, v1}, Landroid/content/SharedPreferences$Editor;->putBoolean(Ljava/lang/String;Z)Landroid/content/SharedPreferences$Editor;

    #@2a
    move-result-object v0

    #@2b
    iget-boolean v1, p0, Lorg/anothermonitor/ActivityMain;->memFree:Z

    #@2d
    const-string v2, "memFreeD"

    #@2f
    .line 1007
    invoke-interface {v0, v2, v1}, Landroid/content/SharedPreferences$Editor;->putBoolean(Ljava/lang/String;Z)Landroid/content/SharedPreferences$Editor;

    #@32
    move-result-object v0

    #@33
    iget-boolean v1, p0, Lorg/anothermonitor/ActivityMain;->cached:Z

    #@35
    const-string v2, "cachedD"

    #@37
    .line 1008
    invoke-interface {v0, v2, v1}, Landroid/content/SharedPreferences$Editor;->putBoolean(Ljava/lang/String;Z)Landroid/content/SharedPreferences$Editor;

    #@3a
    move-result-object v0

    #@3b
    iget-boolean v1, p0, Lorg/anothermonitor/ActivityMain;->threshold:Z

    #@3d
    const-string v2, "thresholdD"

    #@3f
    .line 1009
    invoke-interface {v0, v2, v1}, Landroid/content/SharedPreferences$Editor;->putBoolean(Ljava/lang/String;Z)Landroid/content/SharedPreferences$Editor;

    #@42
    move-result-object v0

    #@43
    .line 1011
    invoke-interface {v0}, Landroid/content/SharedPreferences$Editor;->apply()V

    #@46
    .line 1013
    iget-object v1, p0, Lorg/anothermonitor/ActivityMain;->mVG:Lorg/anothermonitor/ViewGraphic;

    #@48
    iget-boolean v2, p0, Lorg/anothermonitor/ActivityMain;->cpuTotal:Z

    #@4a
    iget-boolean v3, p0, Lorg/anothermonitor/ActivityMain;->cpuAM:Z

    #@4c
    iget-boolean v4, p0, Lorg/anothermonitor/ActivityMain;->memUsed:Z

    #@4e
    iget-boolean v5, p0, Lorg/anothermonitor/ActivityMain;->memAvailable:Z

    #@50
    iget-boolean v6, p0, Lorg/anothermonitor/ActivityMain;->memFree:Z

    #@52
    iget-boolean v7, p0, Lorg/anothermonitor/ActivityMain;->cached:Z

    #@54
    iget-boolean v8, p0, Lorg/anothermonitor/ActivityMain;->threshold:Z

    #@56
    invoke-virtual/range {v1 .. v8}, Lorg/anothermonitor/ViewGraphic;->setParameters(ZZZZZZZ)V

    #@59
    const/4 v0, 0x0

    #@5a
    .line 1015
    invoke-virtual {p2, v0}, Landroid/widget/LinearLayout;->getChildAt(I)Landroid/view/View;

    #@5d
    move-result-object p2

    #@5e
    check-cast p2, Landroid/widget/ImageView;

    #@60
    if-eqz p1, :cond_69

    #@62
    const p1, 0x7f070077

    #@65
    .line 1017
    invoke-virtual {p2, p1}, Landroid/widget/ImageView;->setImageResource(I)V

    #@68
    goto :goto_6f

    #@69
    :cond_69
    const p1, 0x7f070076

    #@6c
    .line 1018
    invoke-virtual {p2, p1}, Landroid/widget/ImageView;->setImageResource(I)V

    #@6f
    .line 1020
    :goto_6f
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->mHandlerVG:Landroid/os/Handler;

    #@71
    iget-object p2, p0, Lorg/anothermonitor/ActivityMain;->drawRunnableGraphic:Ljava/lang/Runnable;

    #@73
    invoke-virtual {p1, p2}, Landroid/os/Handler;->post(Ljava/lang/Runnable;)Z

    #@76
    return-void
.end method

.method private switchParameterForProcess(Ljava/util/Map;)V
    .registers 7
    .annotation system Ldalvik/annotation/Signature;
        value = {
            "(",
            "Ljava/util/Map<",
            "Ljava/lang/String;",
            "Ljava/lang/Object;",
            ">;)V"
        }
    .end annotation

    #@0
    const/4 v0, 0x0

    #@1
    const/4 v1, 0x0

    #@2
    move-object v2, v1

    #@3
    const/4 v1, 0x0

    #@4
    .line 1030
    :goto_4
    iget-object v3, p0, Lorg/anothermonitor/ActivityMain;->mLProcessContainer:Landroid/widget/LinearLayout;

    #@6
    invoke-virtual {v3}, Landroid/widget/LinearLayout;->getChildCount()I

    #@9
    move-result v3

    #@a
    if-ge v1, v3, :cond_2e

    #@c
    .line 1031
    iget-object v2, p0, Lorg/anothermonitor/ActivityMain;->mLProcessContainer:Landroid/widget/LinearLayout;

    #@e
    invoke-virtual {v2, v1}, Landroid/widget/LinearLayout;->getChildAt(I)Landroid/view/View;

    #@11
    move-result-object v2

    #@12
    check-cast v2, Landroid/widget/LinearLayout;

    #@14
    .line 1032
    invoke-virtual {v2}, Landroid/widget/LinearLayout;->getTag()Ljava/lang/Object;

    #@17
    move-result-object v3

    #@18
    check-cast v3, Ljava/util/Map;

    #@1a
    const-string v4, "pId"

    #@1c
    invoke-interface {v3, v4}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@1f
    move-result-object v3

    #@20
    invoke-interface {p1, v4}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@23
    move-result-object v4

    #@24
    invoke-virtual {v3, v4}, Ljava/lang/Object;->equals(Ljava/lang/Object;)Z

    #@27
    move-result v3

    #@28
    if-eqz v3, :cond_2b

    #@2a
    goto :goto_2e

    #@2b
    :cond_2b
    add-int/lit8 v1, v1, 0x1

    #@2d
    goto :goto_4

    #@2e
    .line 1035
    :cond_2e
    :goto_2e
    invoke-virtual {v2, v0}, Landroid/widget/LinearLayout;->getChildAt(I)Landroid/view/View;

    #@31
    move-result-object v0

    #@32
    check-cast v0, Landroid/widget/ImageView;

    #@34
    const-string v1, "pDead"

    #@36
    .line 1037
    invoke-interface {p1, v1}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@39
    move-result-object v3

    #@3a
    if-eqz v3, :cond_72

    #@3c
    const v3, 0x7f080059

    #@3f
    .line 1038
    invoke-virtual {v2, v3}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@42
    move-result-object v3

    #@43
    check-cast v3, Landroid/widget/TextView;

    #@45
    const v4, 0x7f0c006e

    #@48
    invoke-virtual {p0, v4}, Lorg/anothermonitor/ActivityMain;->getString(I)Ljava/lang/String;

    #@4b
    move-result-object v4

    #@4c
    invoke-virtual {v3, v4}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@4f
    const v3, 0x7f080058

    #@52
    .line 1039
    invoke-virtual {v2, v3}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@55
    move-result-object v3

    #@56
    const v4, 0x3e4ccccd    # 0.2f

    #@59
    invoke-virtual {v3, v4}, Landroid/view/View;->setAlpha(F)V

    #@5c
    const v3, 0x7f080056

    #@5f
    .line 1040
    invoke-virtual {v2, v3}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@62
    move-result-object v3

    #@63
    const/4 v4, 0x4

    #@64
    invoke-virtual {v3, v4}, Landroid/view/View;->setVisibility(I)V

    #@67
    const/4 v3, 0x1

    #@68
    .line 1041
    invoke-virtual {v2, v3}, Landroid/widget/LinearLayout;->getChildAt(I)Landroid/view/View;

    #@6b
    move-result-object v3

    #@6c
    const v4, 0x3e99999a    # 0.3f

    #@6f
    invoke-virtual {v3, v4}, Landroid/view/View;->setAlpha(F)V

    #@72
    :cond_72
    const-string v3, "pSelected"

    #@74
    .line 1044
    invoke-interface {p1, v3}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@77
    move-result-object v3

    #@78
    check-cast v3, Ljava/lang/Boolean;

    #@7a
    invoke-virtual {v3}, Ljava/lang/Boolean;->booleanValue()Z

    #@7d
    move-result v3

    #@7e
    if-eqz v3, :cond_90

    #@80
    const v3, 0x7f070077

    #@83
    .line 1045
    invoke-virtual {v0, v3}, Landroid/widget/ImageView;->setImageResource(I)V

    #@86
    .line 1046
    invoke-interface {p1, v1}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@89
    move-result-object p1

    #@8a
    if-nez p1, :cond_96

    #@8c
    .line 1047
    invoke-direct {p0, v2}, Lorg/anothermonitor/ActivityMain;->setTextLabelCPUProcess(Landroid/widget/LinearLayout;)V

    #@8f
    goto :goto_96

    #@90
    :cond_90
    const p1, 0x7f070076

    #@93
    .line 1049
    invoke-virtual {v0, p1}, Landroid/widget/ImageView;->setImageResource(I)V

    #@96
    .line 1052
    :cond_96
    :goto_96
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->mHandlerVG:Landroid/os/Handler;

    #@98
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->drawRunnableGraphic:Ljava/lang/Runnable;

    #@9a
    invoke-virtual {p1, v0}, Landroid/os/Handler;->post(Ljava/lang/Runnable;)Z

    #@9d
    return-void
.end method


# virtual methods
.method public onActivityResult(IILandroid/content/Intent;)V
    .registers 12

    #@0
    const/4 v0, 0x1

    #@1
    const/4 v1, 0x0

    #@2
    if-ne p1, v0, :cond_1c1

    #@4
    if-ne p2, v0, :cond_1c1

    #@6
    if-eqz p3, :cond_64

    #@8
    const-string p1, "listSelected"

    #@a
    .line 1181
    invoke-virtual {p3, p1}, Landroid/content/Intent;->getSerializableExtra(Ljava/lang/String;)Ljava/io/Serializable;

    #@d
    move-result-object p1

    #@e
    check-cast p1, Ljava/util/List;

    #@10
    if-nez p1, :cond_13

    #@12
    return-void

    #@13
    .line 1187
    :cond_13
    iget-object p2, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@15
    if-nez p2, :cond_1a

    #@17
    .line 1188
    iput-object p3, p0, Lorg/anothermonitor/ActivityMain;->tempIntent:Landroid/content/Intent;

    #@19
    return-void

    #@1a
    .line 1192
    :cond_1a
    invoke-interface {p1}, Ljava/util/List;->iterator()Ljava/util/Iterator;

    #@1d
    move-result-object p2

    #@1e
    :goto_1e
    invoke-interface {p2}, Ljava/util/Iterator;->hasNext()Z

    #@21
    move-result v2

    #@22
    if-eqz v2, :cond_51

    #@24
    invoke-interface {p2}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@27
    move-result-object v2

    #@28
    check-cast v2, Ljava/util/Map;

    #@2a
    .line 1193
    iget-object v3, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@2c
    invoke-virtual {v3}, Lorg/anothermonitor/ServiceReader;->getProcesses()Ljava/util/List;

    #@2f
    move-result-object v3

    #@30
    if-eqz v3, :cond_3d

    #@32
    iget-object v3, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@34
    invoke-virtual {v3}, Lorg/anothermonitor/ServiceReader;->getProcesses()Ljava/util/List;

    #@37
    move-result-object v3

    #@38
    invoke-interface {v3}, Ljava/util/List;->size()I

    #@3b
    move-result v3

    #@3c
    goto :goto_3e

    #@3d
    :cond_3d
    const/4 v3, 0x0

    #@3e
    :goto_3e
    invoke-direct {p0, v3}, Lorg/anothermonitor/ActivityMain;->getColourForProcess(I)I

    #@41
    move-result v3

    #@42
    invoke-static {v3}, Ljava/lang/Integer;->valueOf(I)Ljava/lang/Integer;

    #@45
    move-result-object v3

    #@46
    const-string v4, "pColour"

    #@48
    invoke-interface {v2, v4, v3}, Ljava/util/Map;->put(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;

    #@4b
    .line 1194
    iget-object v3, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@4d
    invoke-virtual {v3, v2}, Lorg/anothermonitor/ServiceReader;->addProcess(Ljava/util/Map;)V

    #@50
    goto :goto_1e

    #@51
    .line 1197
    :cond_51
    iget-object p2, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@53
    invoke-virtual {p2}, Lorg/anothermonitor/ServiceReader;->getProcesses()Ljava/util/List;

    #@56
    move-result-object p2

    #@57
    iput-object p2, p0, Lorg/anothermonitor/ActivityMain;->mListSelected:Ljava/util/List;

    #@59
    const-string p2, "screenRotated"

    #@5b
    .line 1199
    invoke-virtual {p3, p2, v1}, Landroid/content/Intent;->getBooleanExtra(Ljava/lang/String;Z)Z

    #@5e
    move-result p2

    #@5f
    if-eqz p2, :cond_6e

    #@61
    .line 1200
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->mListSelected:Ljava/util/List;

    #@63
    goto :goto_6e

    #@64
    .line 1203
    :cond_64
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->mSR:Lorg/anothermonitor/ServiceReader;

    #@66
    invoke-virtual {p1}, Lorg/anothermonitor/ServiceReader;->getProcesses()Ljava/util/List;

    #@69
    move-result-object p1

    #@6a
    iput-object p1, p0, Lorg/anothermonitor/ActivityMain;->mListSelected:Ljava/util/List;

    #@6c
    .line 1204
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->mListSelected:Ljava/util/List;

    #@6e
    :cond_6e
    :goto_6e
    if-nez p1, :cond_71

    #@70
    return-void

    #@71
    .line 1210
    :cond_71
    iget-object p2, p0, Lorg/anothermonitor/ActivityMain;->mBRemoveAll:Landroid/widget/Button;

    #@73
    const/high16 p3, 0x3f800000    # 1.0f

    #@75
    invoke-virtual {p2, p3}, Landroid/widget/Button;->setAlpha(F)V

    #@78
    .line 1211
    iget-object p2, p0, Lorg/anothermonitor/ActivityMain;->mBRemoveAll:Landroid/widget/Button;

    #@7a
    invoke-virtual {p2, v1}, Landroid/widget/Button;->setVisibility(I)V

    #@7d
    .line 1213
    iget-object p2, p0, Lorg/anothermonitor/ActivityMain;->mListSelected:Ljava/util/List;

    #@7f
    monitor-enter p2

    #@80
    .line 1214
    :try_start_80
    invoke-interface {p1}, Ljava/util/List;->iterator()Ljava/util/Iterator;

    #@83
    move-result-object p1

    #@84
    :cond_84
    :goto_84
    invoke-interface {p1}, Ljava/util/Iterator;->hasNext()Z

    #@87
    move-result v2

    #@88
    if-eqz v2, :cond_1bc

    #@8a
    invoke-interface {p1}, Ljava/util/Iterator;->next()Ljava/lang/Object;

    #@8d
    move-result-object v2

    #@8e
    check-cast v2, Ljava/util/Map;

    #@90
    const-string v3, "pSelected"

    #@92
    .line 1215
    invoke-interface {v2, v3}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@95
    move-result-object v3

    #@96
    if-nez v3, :cond_9f

    #@98
    const-string v3, "pSelected"

    #@9a
    .line 1216
    sget-object v4, Ljava/lang/Boolean;->TRUE:Ljava/lang/Boolean;

    #@9c
    invoke-interface {v2, v3, v4}, Ljava/util/Map;->put(Ljava/lang/Object;Ljava/lang/Object;)Ljava/lang/Object;

    #@9f
    .line 1218
    :cond_9f
    invoke-virtual {p0}, Lorg/anothermonitor/ActivityMain;->getLayoutInflater()Landroid/view/LayoutInflater;

    #@a2
    move-result-object v3

    #@a3
    const v4, 0x7f0b0028

    #@a6
    const/4 v5, 0x0

    #@a7
    invoke-virtual {v3, v4, v5}, Landroid/view/LayoutInflater;->inflate(ILandroid/view/ViewGroup;)Landroid/view/View;

    #@aa
    move-result-object v3

    #@ab
    check-cast v3, Landroid/widget/LinearLayout;

    #@ad
    .line 1219
    invoke-virtual {v3, v2}, Landroid/widget/LinearLayout;->setTag(Ljava/lang/Object;)V

    #@b0
    .line 1220
    new-instance v4, Lorg/anothermonitor/ActivityMain$42;

    #@b2
    invoke-direct {v4, p0, v2, v3}, Lorg/anothermonitor/ActivityMain$42;-><init>(Lorg/anothermonitor/ActivityMain;Ljava/util/Map;Landroid/widget/LinearLayout;)V

    #@b5
    invoke-virtual {v3, v4}, Landroid/widget/LinearLayout;->setOnLongClickListener(Landroid/view/View$OnLongClickListener;)V

    #@b8
    .line 1231
    new-instance v4, Lorg/anothermonitor/ActivityMain$43;

    #@ba
    invoke-direct {v4, p0, v2}, Lorg/anothermonitor/ActivityMain$43;-><init>(Lorg/anothermonitor/ActivityMain;Ljava/util/Map;)V

    #@bd
    invoke-virtual {v3, v4}, Landroid/widget/LinearLayout;->setOnClickListener(Landroid/view/View$OnClickListener;)V
    :try_end_c0
    .catchall {:try_start_80 .. :try_end_c0} :catchall_1be

    #@c0
    .line 1259
    :try_start_c0
    invoke-virtual {p0}, Lorg/anothermonitor/ActivityMain;->getPackageManager()Landroid/content/pm/PackageManager;

    #@c3
    move-result-object v4

    #@c4
    const-string v6, "pPackage"

    #@c6
    invoke-interface {v2, v6}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@c9
    move-result-object v6

    #@ca
    check-cast v6, Ljava/lang/String;

    #@cc
    invoke-virtual {v4, v6}, Landroid/content/pm/PackageManager;->getApplicationIcon(Ljava/lang/String;)Landroid/graphics/drawable/Drawable;

    #@cf
    move-result-object v5
    :try_end_d0
    .catch Landroid/content/pm/PackageManager$NameNotFoundException; {:try_start_c0 .. :try_end_d0} :catch_d0
    .catchall {:try_start_c0 .. :try_end_d0} :catchall_1be

    #@d0
    .line 1263
    :catch_d0
    :try_start_d0
    invoke-virtual {v3, v0}, Landroid/widget/LinearLayout;->getChildAt(I)Landroid/view/View;

    #@d3
    move-result-object v4

    #@d4
    check-cast v4, Landroid/widget/ImageView;

    #@d6
    .line 1264
    invoke-virtual {v4, v5}, Landroid/widget/ImageView;->setImageDrawable(Landroid/graphics/drawable/Drawable;)V

    #@d9
    const-string v4, "pColour"

    #@db
    .line 1266
    invoke-interface {v2, v4}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@de
    move-result-object v4

    #@df
    check-cast v4, Ljava/lang/Integer;

    #@e1
    invoke-virtual {v4}, Ljava/lang/Integer;->intValue()I

    #@e4
    move-result v4

    #@e5
    const v5, 0x7f080057

    #@e8
    .line 1268
    invoke-virtual {v3, v5}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@eb
    move-result-object v5

    #@ec
    check-cast v5, Landroid/widget/TextView;

    #@ee
    const-string v6, "pAppName"

    #@f0
    .line 1269
    invoke-interface {v2, v6}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@f3
    move-result-object v6

    #@f4
    check-cast v6, Ljava/lang/String;

    #@f6
    invoke-virtual {v5, v6}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@f9
    .line 1270
    invoke-virtual {v5, v4}, Landroid/widget/TextView;->setTextColor(I)V

    #@fc
    const v5, 0x7f080058

    #@ff
    .line 1272
    invoke-virtual {v3, v5}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@102
    move-result-object v5

    #@103
    check-cast v5, Landroid/widget/TextView;

    #@105
    .line 1273
    new-instance v6, Ljava/lang/StringBuilder;

    #@107
    invoke-direct {v6}, Ljava/lang/StringBuilder;-><init>()V

    #@10a
    const-string v7, "Pid: "

    #@10c
    invoke-virtual {v6, v7}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@10f
    const-string v7, "pId"

    #@111
    invoke-interface {v2, v7}, Ljava/util/Map;->get(Ljava/lang/Object;)Ljava/lang/Object;

    #@114
    move-result-object v7

    #@115
    invoke-virtual {v6, v7}, Ljava/lang/StringBuilder;->append(Ljava/lang/Object;)Ljava/lang/StringBuilder;

    #@118
    invoke-virtual {v6}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@11b
    move-result-object v6

    #@11c
    invoke-virtual {v5, v6}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@11f
    const v5, 0x7f080059

    #@122
    .line 1275
    invoke-virtual {v3, v5}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@125
    move-result-object v5

    #@126
    check-cast v5, Landroid/widget/TextView;

    #@128
    .line 1276
    invoke-virtual {v5, v4}, Landroid/widget/TextView;->setTextColor(I)V

    #@12b
    .line 1278
    iget-object v4, p0, Lorg/anothermonitor/ActivityMain;->mLProcessContainer:Landroid/widget/LinearLayout;

    #@12d
    invoke-virtual {v4, v3}, Landroid/widget/LinearLayout;->addView(Landroid/view/View;)V

    #@130
    .line 1279
    invoke-direct {p0, v2}, Lorg/anothermonitor/ActivityMain;->switchParameterForProcess(Ljava/util/Map;)V

    #@133
    .line 1282
    iget-object v2, p0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@135
    const-string v3, "firstTimeProcesses"

    #@137
    invoke-interface {v2, v3, v0}, Landroid/content/SharedPreferences;->getBoolean(Ljava/lang/String;Z)Z

    #@13a
    move-result v2

    #@13b
    if-eqz v2, :cond_84

    #@13d
    const v2, 0x7f08005c

    #@140
    .line 1283
    invoke-virtual {p0, v2}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@143
    move-result-object v2

    #@144
    check-cast v2, Landroid/view/ViewStub;

    #@146
    if-eqz v2, :cond_84

    #@148
    .line 1285
    invoke-virtual {v2}, Landroid/view/ViewStub;->inflate()Landroid/view/View;

    #@14b
    move-result-object v2

    #@14c
    check-cast v2, Landroid/widget/LinearLayout;

    #@14e
    iput-object v2, p0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@150
    .line 1286
    iget-object v2, p0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@152
    const v3, 0x7f080045

    #@155
    invoke-virtual {v2, v3}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@158
    move-result-object v2

    #@159
    check-cast v2, Landroid/widget/TextView;

    #@15b
    const v3, 0x7f0c0071

    #@15e
    invoke-virtual {p0, v3}, Lorg/anothermonitor/ActivityMain;->getString(I)Ljava/lang/String;

    #@161
    move-result-object v3

    #@162
    invoke-virtual {v2, v3}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@165
    .line 1289
    sget v2, Landroid/os/Build$VERSION;->SDK_INT:I

    #@167
    const/16 v3, 0x13

    #@169
    if-lt v2, v3, :cond_16e

    #@16b
    .line 1290
    iget v2, p0, Lorg/anothermonitor/ActivityMain;->navigationBarHeight:I

    #@16d
    goto :goto_16f

    #@16e
    :cond_16e
    const/4 v2, 0x0

    #@16f
    .line 1291
    :goto_16f
    iget-object v3, p0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@171
    invoke-virtual {v3}, Landroid/widget/LinearLayout;->getLayoutParams()Landroid/view/ViewGroup$LayoutParams;

    #@174
    move-result-object v3

    #@175
    check-cast v3, Landroid/widget/FrameLayout$LayoutParams;

    #@177
    const/high16 v4, 0x420c0000    # 35.0f

    #@179
    iget v5, p0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@17b
    mul-float v5, v5, v4

    #@17d
    float-to-int v4, v5

    #@17e
    add-int/2addr v4, v2

    #@17f
    invoke-virtual {v3, v1, v1, v1, v4}, Landroid/widget/FrameLayout$LayoutParams;->setMargins(IIII)V

    #@182
    .line 1293
    iget-object v2, p0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@184
    const v3, 0x7f080008

    #@187
    invoke-virtual {v2, v3}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@18a
    move-result-object v2

    #@18b
    new-instance v3, Lorg/anothermonitor/ActivityMain$44;

    #@18d
    invoke-direct {v3, p0}, Lorg/anothermonitor/ActivityMain$44;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@190
    invoke-virtual {v2, v3}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@193
    .line 1307
    iget v2, p0, Lorg/anothermonitor/ActivityMain;->animDuration:I

    #@195
    const/16 v3, 0x258

    #@197
    .line 1309
    iget-boolean v4, p0, Lorg/anothermonitor/ActivityMain;->orientationChanged:Z

    #@199
    if-eqz v4, :cond_19d

    #@19b
    const/4 v2, 0x0

    #@19c
    const/4 v3, 0x0

    #@19d
    .line 1313
    :cond_19d
    iget-object v4, p0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@19f
    invoke-virtual {v4}, Landroid/widget/LinearLayout;->animate()Landroid/view/ViewPropertyAnimator;

    #@1a2
    move-result-object v4

    #@1a3
    int-to-long v5, v3

    #@1a4
    invoke-virtual {v4, v5, v6}, Landroid/view/ViewPropertyAnimator;->setStartDelay(J)Landroid/view/ViewPropertyAnimator;

    #@1a7
    move-result-object v3

    #@1a8
    int-to-long v4, v2

    #@1a9
    invoke-virtual {v3, v4, v5}, Landroid/view/ViewPropertyAnimator;->setDuration(J)Landroid/view/ViewPropertyAnimator;

    #@1ac
    move-result-object v2

    #@1ad
    invoke-virtual {v2, p3}, Landroid/view/ViewPropertyAnimator;->alpha(F)Landroid/view/ViewPropertyAnimator;

    #@1b0
    move-result-object v2

    #@1b1
    const/high16 v3, 0x41700000    # 15.0f

    #@1b3
    iget v4, p0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@1b5
    mul-float v4, v4, v3

    #@1b7
    invoke-virtual {v2, v4}, Landroid/view/ViewPropertyAnimator;->translationYBy(F)Landroid/view/ViewPropertyAnimator;

    #@1ba
    goto/16 :goto_84

    #@1bc
    .line 1317
    :cond_1bc
    monitor-exit p2

    #@1bd
    goto :goto_1c1

    #@1be
    :catchall_1be
    move-exception p1

    #@1bf
    monitor-exit p2
    :try_end_1c0
    .catchall {:try_start_d0 .. :try_end_1c0} :catchall_1be

    #@1c0
    throw p1

    #@1c1
    .line 1320
    :cond_1c1
    :goto_1c1
    iput-boolean v1, p0, Lorg/anothermonitor/ActivityMain;->orientationChanged:Z

    #@1c3
    return-void
.end method

.method public onBackPressed()V
    .registers 9

    #@0
    .line 1414
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mLFeedback:Landroid/widget/LinearLayout;

    #@2
    const/high16 v1, -0x3e900000    # -15.0f

    #@4
    const-wide/16 v2, 0x0

    #@6
    const/4 v4, 0x0

    #@7
    if-eqz v0, :cond_63

    #@9
    invoke-virtual {v0}, Landroid/widget/LinearLayout;->getAlpha()F

    #@c
    move-result v0

    #@d
    cmpl-float v0, v0, v4

    #@f
    if-eqz v0, :cond_63

    #@11
    .line 1415
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@13
    invoke-interface {v0}, Landroid/content/SharedPreferences;->edit()Landroid/content/SharedPreferences$Editor;

    #@16
    move-result-object v0

    #@17
    const-string v5, "Europe/London"

    #@19
    invoke-static {v5}, Ljava/util/TimeZone;->getTimeZone(Ljava/lang/String;)Ljava/util/TimeZone;

    #@1c
    move-result-object v5

    #@1d
    invoke-static {v5}, Ljava/util/Calendar;->getInstance(Ljava/util/TimeZone;)Ljava/util/Calendar;

    #@20
    move-result-object v5

    #@21
    invoke-virtual {v5}, Ljava/util/Calendar;->getTimeInMillis()J

    #@24
    move-result-wide v5

    #@25
    const-string v7, "firstTimeDate"

    #@27
    invoke-interface {v0, v7, v5, v6}, Landroid/content/SharedPreferences$Editor;->putLong(Ljava/lang/String;J)Landroid/content/SharedPreferences$Editor;

    #@2a
    move-result-object v0

    #@2b
    invoke-interface {v0}, Landroid/content/SharedPreferences$Editor;->apply()V

    #@2e
    const v0, 0x7f0c0060

    #@31
    .line 1416
    invoke-virtual {p0, v0}, Lorg/anothermonitor/ActivityMain;->getString(I)Ljava/lang/String;

    #@34
    move-result-object v0

    #@35
    const/4 v5, 0x1

    #@36
    invoke-static {p0, v0, v5}, Landroid/widget/Toast;->makeText(Landroid/content/Context;Ljava/lang/CharSequence;I)Landroid/widget/Toast;

    #@39
    move-result-object v0

    #@3a
    invoke-virtual {v0}, Landroid/widget/Toast;->show()V

    #@3d
    .line 1417
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mLFeedback:Landroid/widget/LinearLayout;

    #@3f
    invoke-virtual {v0}, Landroid/widget/LinearLayout;->animate()Landroid/view/ViewPropertyAnimator;

    #@42
    move-result-object v0

    #@43
    iget v5, p0, Lorg/anothermonitor/ActivityMain;->animDuration:I

    #@45
    int-to-long v5, v5

    #@46
    invoke-virtual {v0, v5, v6}, Landroid/view/ViewPropertyAnimator;->setDuration(J)Landroid/view/ViewPropertyAnimator;

    #@49
    move-result-object v0

    #@4a
    new-instance v5, Lorg/anothermonitor/ActivityMain$45;

    #@4c
    invoke-direct {v5, p0}, Lorg/anothermonitor/ActivityMain$45;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@4f
    invoke-virtual {v0, v5}, Landroid/view/ViewPropertyAnimator;->setListener(Landroid/animation/Animator$AnimatorListener;)Landroid/view/ViewPropertyAnimator;

    #@52
    move-result-object v0

    #@53
    .line 1423
    invoke-virtual {v0, v2, v3}, Landroid/view/ViewPropertyAnimator;->setStartDelay(J)Landroid/view/ViewPropertyAnimator;

    #@56
    move-result-object v0

    #@57
    invoke-virtual {v0, v4}, Landroid/view/ViewPropertyAnimator;->alpha(F)Landroid/view/ViewPropertyAnimator;

    #@5a
    move-result-object v0

    #@5b
    iget v2, p0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@5d
    mul-float v2, v2, v1

    #@5f
    invoke-virtual {v0, v2}, Landroid/view/ViewPropertyAnimator;->translationYBy(F)Landroid/view/ViewPropertyAnimator;

    #@62
    return-void

    #@63
    .line 1426
    :cond_63
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@65
    if-eqz v0, :cond_a5

    #@67
    invoke-virtual {v0}, Landroid/widget/LinearLayout;->getAlpha()F

    #@6a
    move-result v0

    #@6b
    cmpl-float v0, v0, v4

    #@6d
    if-eqz v0, :cond_a5

    #@6f
    .line 1427
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@71
    invoke-interface {v0}, Landroid/content/SharedPreferences;->edit()Landroid/content/SharedPreferences$Editor;

    #@74
    move-result-object v0

    #@75
    const/4 v5, 0x0

    #@76
    const-string v6, "firstTime"

    #@78
    invoke-interface {v0, v6, v5}, Landroid/content/SharedPreferences$Editor;->putBoolean(Ljava/lang/String;Z)Landroid/content/SharedPreferences$Editor;

    #@7b
    move-result-object v0

    #@7c
    invoke-interface {v0}, Landroid/content/SharedPreferences$Editor;->apply()V

    #@7f
    .line 1428
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@81
    invoke-virtual {v0}, Landroid/widget/LinearLayout;->animate()Landroid/view/ViewPropertyAnimator;

    #@84
    move-result-object v0

    #@85
    iget v5, p0, Lorg/anothermonitor/ActivityMain;->animDuration:I

    #@87
    int-to-long v5, v5

    #@88
    invoke-virtual {v0, v5, v6}, Landroid/view/ViewPropertyAnimator;->setDuration(J)Landroid/view/ViewPropertyAnimator;

    #@8b
    move-result-object v0

    #@8c
    new-instance v5, Lorg/anothermonitor/ActivityMain$46;

    #@8e
    invoke-direct {v5, p0}, Lorg/anothermonitor/ActivityMain$46;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@91
    invoke-virtual {v0, v5}, Landroid/view/ViewPropertyAnimator;->setListener(Landroid/animation/Animator$AnimatorListener;)Landroid/view/ViewPropertyAnimator;

    #@94
    move-result-object v0

    #@95
    .line 1434
    invoke-virtual {v0, v2, v3}, Landroid/view/ViewPropertyAnimator;->setStartDelay(J)Landroid/view/ViewPropertyAnimator;

    #@98
    move-result-object v0

    #@99
    invoke-virtual {v0, v4}, Landroid/view/ViewPropertyAnimator;->alpha(F)Landroid/view/ViewPropertyAnimator;

    #@9c
    move-result-object v0

    #@9d
    iget v2, p0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@9f
    mul-float v2, v2, v1

    #@a1
    invoke-virtual {v0, v2}, Landroid/view/ViewPropertyAnimator;->translationYBy(F)Landroid/view/ViewPropertyAnimator;

    #@a4
    return-void

    #@a5
    .line 1438
    :cond_a5
    iget-boolean v0, p0, Lorg/anothermonitor/ActivityMain;->settingsShown:Z

    #@a7
    if-eqz v0, :cond_af

    #@a9
    .line 1439
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mCloseSettings:Landroid/widget/FrameLayout;

    #@ab
    invoke-virtual {v0}, Landroid/widget/FrameLayout;->performClick()Z

    #@ae
    return-void

    #@af
    .line 1443
    :cond_af
    invoke-super {p0}, Landroid/app/Activity;->onBackPressed()V

    #@b2
    return-void
.end method

.method public onCreate(Landroid/os/Bundle;)V
    .registers 18

    #@0
    move-object/from16 v0, p0

    #@2
    move-object/from16 v1, p1

    #@4
    .line 252
    invoke-super/range {p0 .. p1}, Landroid/app/Activity;->onCreate(Landroid/os/Bundle;)V

    #@7
    .line 253
    new-instance v2, Landroid/content/Intent;

    #@9
    const-class v3, Lorg/anothermonitor/ServiceReader;

    #@b
    invoke-direct {v2, v0, v3}, Landroid/content/Intent;-><init>(Landroid/content/Context;Ljava/lang/Class;)V

    #@e
    invoke-virtual {v0, v2}, Lorg/anothermonitor/ActivityMain;->startService(Landroid/content/Intent;)Landroid/content/ComponentName;

    #@11
    const v2, 0x7f0b001e

    #@14
    .line 254
    invoke-virtual {v0, v2}, Lorg/anothermonitor/ActivityMain;->setContentView(I)V

    #@17
    .line 256
    new-instance v2, Ljava/lang/StringBuilder;

    #@19
    invoke-direct {v2}, Ljava/lang/StringBuilder;-><init>()V

    #@1c
    const v3, 0x7f0c0023

    #@1f
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->getString(I)Ljava/lang/String;

    #@22
    move-result-object v3

    #@23
    invoke-virtual {v2, v3}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@26
    const-string v3, "Prefs"

    #@28
    invoke-virtual {v2, v3}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@2b
    invoke-virtual {v2}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@2e
    move-result-object v2

    #@2f
    const/4 v3, 0x0

    #@30
    invoke-virtual {v0, v2, v3}, Lorg/anothermonitor/ActivityMain;->getSharedPreferences(Ljava/lang/String;I)Landroid/content/SharedPreferences;

    #@33
    move-result-object v2

    #@34
    iput-object v2, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@36
    .line 257
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@38
    const/16 v4, 0x3e8

    #@3a
    const-string v5, "intervalRead"

    #@3c
    invoke-interface {v2, v5, v4}, Landroid/content/SharedPreferences;->getInt(Ljava/lang/String;I)I

    #@3f
    move-result v2

    #@40
    iput v2, v0, Lorg/anothermonitor/ActivityMain;->intervalRead:I

    #@42
    .line 258
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@44
    const-string v5, "intervalUpdate"

    #@46
    invoke-interface {v2, v5, v4}, Landroid/content/SharedPreferences;->getInt(Ljava/lang/String;I)I

    #@49
    move-result v2

    #@4a
    iput v2, v0, Lorg/anothermonitor/ActivityMain;->intervalUpdate:I

    #@4c
    .line 259
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@4e
    const/4 v5, 0x1

    #@4f
    const-string v6, "intervalWidth"

    #@51
    invoke-interface {v2, v6, v5}, Landroid/content/SharedPreferences;->getInt(Ljava/lang/String;I)I

    #@54
    move-result v2

    #@55
    iput v2, v0, Lorg/anothermonitor/ActivityMain;->intervalWidth:I

    #@57
    .line 261
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@59
    const-string v6, "cpuTotalD"

    #@5b
    invoke-interface {v2, v6, v5}, Landroid/content/SharedPreferences;->getBoolean(Ljava/lang/String;Z)Z

    #@5e
    move-result v2

    #@5f
    iput-boolean v2, v0, Lorg/anothermonitor/ActivityMain;->cpuTotal:Z

    #@61
    .line 262
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@63
    const-string v7, "cpuAMD"

    #@65
    invoke-interface {v2, v7, v5}, Landroid/content/SharedPreferences;->getBoolean(Ljava/lang/String;Z)Z

    #@68
    move-result v2

    #@69
    iput-boolean v2, v0, Lorg/anothermonitor/ActivityMain;->cpuAM:Z

    #@6b
    .line 264
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@6d
    const-string v8, "memUsedD"

    #@6f
    invoke-interface {v2, v8, v5}, Landroid/content/SharedPreferences;->getBoolean(Ljava/lang/String;Z)Z

    #@72
    move-result v2

    #@73
    iput-boolean v2, v0, Lorg/anothermonitor/ActivityMain;->memUsed:Z

    #@75
    .line 265
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@77
    const-string v9, "memAvailableD"

    #@79
    invoke-interface {v2, v9, v5}, Landroid/content/SharedPreferences;->getBoolean(Ljava/lang/String;Z)Z

    #@7c
    move-result v2

    #@7d
    iput-boolean v2, v0, Lorg/anothermonitor/ActivityMain;->memAvailable:Z

    #@7f
    .line 266
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@81
    const-string v10, "memFreeD"

    #@83
    invoke-interface {v2, v10, v3}, Landroid/content/SharedPreferences;->getBoolean(Ljava/lang/String;Z)Z

    #@86
    move-result v2

    #@87
    iput-boolean v2, v0, Lorg/anothermonitor/ActivityMain;->memFree:Z

    #@89
    .line 267
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@8b
    const-string v11, "cachedD"

    #@8d
    invoke-interface {v2, v11, v3}, Landroid/content/SharedPreferences;->getBoolean(Ljava/lang/String;Z)Z

    #@90
    move-result v2

    #@91
    iput-boolean v2, v0, Lorg/anothermonitor/ActivityMain;->cached:Z

    #@93
    .line 268
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@95
    const-string v12, "thresholdD"

    #@97
    invoke-interface {v2, v12, v5}, Landroid/content/SharedPreferences;->getBoolean(Ljava/lang/String;Z)Z

    #@9a
    move-result v2

    #@9b
    iput-boolean v2, v0, Lorg/anothermonitor/ActivityMain;->threshold:Z

    #@9d
    .line 270
    invoke-virtual/range {p0 .. p0}, Lorg/anothermonitor/ActivityMain;->getResources()Landroid/content/res/Resources;

    #@a0
    move-result-object v2

    #@a1
    iput-object v2, v0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@a3
    .line 271
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@a5
    invoke-virtual {v2}, Landroid/content/res/Resources;->getDisplayMetrics()Landroid/util/DisplayMetrics;

    #@a8
    move-result-object v2

    #@a9
    iget v2, v2, Landroid/util/DisplayMetrics;->density:F

    #@ab
    iput v2, v0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@ad
    .line 274
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@af
    invoke-virtual {v2}, Landroid/content/res/Resources;->getDisplayMetrics()Landroid/util/DisplayMetrics;

    #@b2
    move-result-object v2

    #@b3
    iget v2, v2, Landroid/util/DisplayMetrics;->density:F

    #@b5
    iput v2, v0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@b7
    .line 275
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@b9
    invoke-virtual {v2}, Landroid/content/res/Resources;->getConfiguration()Landroid/content/res/Configuration;

    #@bc
    move-result-object v2

    #@bd
    iget v2, v2, Landroid/content/res/Configuration;->orientation:I

    #@bf
    iput v2, v0, Lorg/anothermonitor/ActivityMain;->orientation:I

    #@c1
    .line 276
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@c3
    const-string v13, "status_bar_height"

    #@c5
    const-string v14, "dimen"

    #@c7
    const-string v15, "android"

    #@c9
    invoke-virtual {v2, v13, v14, v15}, Landroid/content/res/Resources;->getIdentifier(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)I

    #@cc
    move-result v13

    #@cd
    invoke-virtual {v2, v13}, Landroid/content/res/Resources;->getDimensionPixelSize(I)I

    #@d0
    move-result v2

    #@d1
    iput v2, v0, Lorg/anothermonitor/ActivityMain;->statusBarHeight:I

    #@d3
    const v2, 0x7f080039

    #@d6
    .line 278
    invoke-virtual {v0, v2}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@d9
    move-result-object v2

    #@da
    check-cast v2, Landroid/widget/SeekBar;

    #@dc
    if-eqz v1, :cond_f0

    #@de
    .line 279
    invoke-virtual/range {p1 .. p1}, Landroid/os/Bundle;->isEmpty()Z

    #@e1
    move-result v13

    #@e2
    if-nez v13, :cond_f0

    #@e4
    const-string v13, "orientation"

    #@e6
    invoke-virtual {v1, v13}, Landroid/os/Bundle;->getInt(Ljava/lang/String;)I

    #@e9
    move-result v13

    #@ea
    iget v14, v0, Lorg/anothermonitor/ActivityMain;->orientation:I

    #@ec
    if-eq v13, v14, :cond_f0

    #@ee
    .line 280
    iput-boolean v5, v0, Lorg/anothermonitor/ActivityMain;->orientationChanged:Z

    #@f0
    :cond_f0
    const v13, 0x7f080001

    #@f3
    .line 283
    invoke-virtual {v0, v13}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@f6
    move-result-object v13

    #@f7
    check-cast v13, Lorg/anothermonitor/ViewGraphic;

    #@f9
    iput-object v13, v0, Lorg/anothermonitor/ActivityMain;->mVG:Lorg/anothermonitor/ViewGraphic;

    #@fb
    .line 285
    iget-object v13, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@fd
    const-string v14, "graphicMode"

    #@ff
    invoke-interface {v13, v14, v3}, Landroid/content/SharedPreferences;->getInt(Ljava/lang/String;I)I

    #@102
    move-result v13

    #@103
    iput v13, v0, Lorg/anothermonitor/ActivityMain;->graphicMode:I

    #@105
    .line 286
    iget-object v13, v0, Lorg/anothermonitor/ActivityMain;->mVG:Lorg/anothermonitor/ViewGraphic;

    #@107
    iget v14, v0, Lorg/anothermonitor/ActivityMain;->graphicMode:I

    #@109
    invoke-virtual {v13, v14}, Lorg/anothermonitor/ViewGraphic;->setGraphicMode(I)V

    #@10c
    const v13, 0x7f080007

    #@10f
    .line 287
    invoke-virtual {v0, v13}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@112
    move-result-object v13

    #@113
    check-cast v13, Landroid/widget/ToggleButton;

    #@115
    iput-object v13, v0, Lorg/anothermonitor/ActivityMain;->mBHide:Landroid/widget/ToggleButton;

    #@117
    .line 288
    iget-object v13, v0, Lorg/anothermonitor/ActivityMain;->mBHide:Landroid/widget/ToggleButton;

    #@119
    new-instance v14, Lorg/anothermonitor/ActivityMain$7;

    #@11b
    invoke-direct {v14, v0}, Lorg/anothermonitor/ActivityMain$7;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@11e
    invoke-virtual {v13, v14}, Landroid/widget/ToggleButton;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@121
    .line 298
    iget-object v13, v0, Lorg/anothermonitor/ActivityMain;->mBHide:Landroid/widget/ToggleButton;

    #@123
    iget v14, v0, Lorg/anothermonitor/ActivityMain;->graphicMode:I

    #@125
    if-nez v14, :cond_129

    #@127
    const/4 v14, 0x0

    #@128
    goto :goto_12a

    #@129
    :cond_129
    const/4 v14, 0x1

    #@12a
    :goto_12a
    invoke-virtual {v13, v14}, Landroid/widget/ToggleButton;->setChecked(Z)V

    #@12d
    .line 300
    iget-object v13, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@12f
    const-string v14, "processesMode"

    #@131
    invoke-interface {v13, v14, v3}, Landroid/content/SharedPreferences;->getInt(Ljava/lang/String;I)I

    #@134
    move-result v13

    #@135
    iput v13, v0, Lorg/anothermonitor/ActivityMain;->processesMode:I

    #@137
    .line 301
    iget-object v13, v0, Lorg/anothermonitor/ActivityMain;->mVG:Lorg/anothermonitor/ViewGraphic;

    #@139
    iget v14, v0, Lorg/anothermonitor/ActivityMain;->processesMode:I

    #@13b
    invoke-virtual {v13, v14}, Lorg/anothermonitor/ViewGraphic;->setProcessesMode(I)V

    #@13e
    const v13, 0x7f080009

    #@141
    .line 302
    invoke-virtual {v0, v13}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@144
    move-result-object v13

    #@145
    check-cast v13, Landroid/widget/Button;

    #@147
    iput-object v13, v0, Lorg/anothermonitor/ActivityMain;->mBMemory:Landroid/widget/Button;

    #@149
    .line 303
    iget-object v13, v0, Lorg/anothermonitor/ActivityMain;->mBMemory:Landroid/widget/Button;

    #@14b
    new-instance v14, Lorg/anothermonitor/ActivityMain$8;

    #@14d
    invoke-direct {v14, v0}, Lorg/anothermonitor/ActivityMain$8;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@150
    invoke-virtual {v13, v14}, Landroid/widget/Button;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@153
    .line 315
    iget-object v13, v0, Lorg/anothermonitor/ActivityMain;->mBMemory:Landroid/widget/Button;

    #@155
    iget v14, v0, Lorg/anothermonitor/ActivityMain;->processesMode:I

    #@157
    if-nez v14, :cond_15d

    #@159
    const v14, 0x7f0c0067

    #@15c
    goto :goto_160

    #@15d
    :cond_15d
    const v14, 0x7f0c0043

    #@160
    :goto_160
    invoke-virtual {v0, v14}, Lorg/anothermonitor/ActivityMain;->getString(I)Ljava/lang/String;

    #@163
    move-result-object v14

    #@164
    invoke-virtual {v13, v14}, Landroid/widget/Button;->setText(Ljava/lang/CharSequence;)V

    #@167
    const v13, 0x7f080033

    #@16a
    .line 318
    invoke-virtual {v0, v13}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@16d
    move-result-object v13

    #@16e
    check-cast v13, Landroid/widget/LinearLayout;

    #@170
    iput-object v13, v0, Lorg/anothermonitor/ActivityMain;->mLTopBar:Landroid/widget/LinearLayout;

    #@172
    const v13, 0x7f080025

    #@175
    .line 319
    invoke-virtual {v0, v13}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@178
    move-result-object v13

    #@179
    check-cast v13, Landroid/widget/FrameLayout;

    #@17b
    iput-object v13, v0, Lorg/anothermonitor/ActivityMain;->mLGraphicSurface:Landroid/widget/FrameLayout;

    #@17d
    .line 321
    sget v13, Landroid/os/Build$VERSION;->SDK_INT:I

    #@17f
    const/16 v14, 0x13

    #@181
    if-lt v13, v14, :cond_24c

    #@183
    .line 322
    invoke-virtual/range {p0 .. p0}, Lorg/anothermonitor/ActivityMain;->getWindow()Landroid/view/Window;

    #@186
    move-result-object v13

    #@187
    invoke-virtual {v13}, Landroid/view/Window;->getDecorView()Landroid/view/View;

    #@18a
    move-result-object v13

    #@18b
    const/16 v15, 0x400

    #@18d
    invoke-virtual {v13, v15}, Landroid/view/View;->setSystemUiVisibility(I)V

    #@190
    .line 324
    iget-object v13, v0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@192
    invoke-virtual {v13}, Landroid/content/res/Resources;->getConfiguration()Landroid/content/res/Configuration;

    #@195
    move-result-object v13

    #@196
    iget v13, v13, Landroid/content/res/Configuration;->smallestScreenWidthDp:I

    #@198
    int-to-float v13, v13

    #@199
    .line 326
    invoke-static/range {p0 .. p0}, Landroid/view/ViewConfiguration;->get(Landroid/content/Context;)Landroid/view/ViewConfiguration;

    #@19c
    move-result-object v15

    #@19d
    invoke-virtual {v15}, Landroid/view/ViewConfiguration;->hasPermanentMenuKey()Z

    #@1a0
    move-result v15

    #@1a1
    if-nez v15, :cond_22c

    #@1a3
    const/4 v15, 0x3

    #@1a4
    invoke-static {v15}, Landroid/view/KeyCharacterMap;->deviceHasKey(I)Z

    #@1a7
    move-result v15

    #@1a8
    if-nez v15, :cond_22c

    #@1aa
    iget-object v15, v0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@1ac
    .line 327
    invoke-virtual {v15}, Landroid/content/res/Resources;->getConfiguration()Landroid/content/res/Configuration;

    #@1af
    move-result-object v15

    #@1b0
    iget v15, v15, Landroid/content/res/Configuration;->orientation:I

    #@1b2
    if-eq v15, v5, :cond_1ba

    #@1b4
    const/high16 v15, 0x440c0000    # 560.0f

    #@1b6
    cmpl-float v13, v13, v15

    #@1b8
    if-lez v13, :cond_22c

    #@1ba
    .line 328
    :cond_1ba
    invoke-virtual/range {p0 .. p0}, Lorg/anothermonitor/ActivityMain;->getWindow()Landroid/view/Window;

    #@1bd
    move-result-object v13

    #@1be
    invoke-virtual {v13}, Landroid/view/Window;->getDecorView()Landroid/view/View;

    #@1c1
    move-result-object v13

    #@1c2
    const/16 v15, 0x200

    #@1c4
    invoke-virtual {v13, v15}, Landroid/view/View;->setSystemUiVisibility(I)V

    #@1c7
    .line 329
    iget-object v13, v0, Lorg/anothermonitor/ActivityMain;->res:Landroid/content/res/Resources;

    #@1c9
    const-string v15, "navigation_bar_height"

    #@1cb
    const-string v14, "dimen"

    #@1cd
    const-string v4, "android"

    #@1cf
    invoke-virtual {v13, v15, v14, v4}, Landroid/content/res/Resources;->getIdentifier(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)I

    #@1d2
    move-result v4

    #@1d3
    invoke-virtual {v13, v4}, Landroid/content/res/Resources;->getDimensionPixelSize(I)I

    #@1d6
    move-result v4

    #@1d7
    iput v4, v0, Lorg/anothermonitor/ActivityMain;->navigationBarHeight:I

    #@1d9
    .line 330
    iget v4, v0, Lorg/anothermonitor/ActivityMain;->navigationBarHeight:I

    #@1db
    if-nez v4, :cond_1e6

    #@1dd
    const/high16 v4, 0x42400000    # 48.0f

    #@1df
    .line 331
    iget v13, v0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@1e1
    mul-float v13, v13, v4

    #@1e3
    float-to-int v4, v13

    #@1e4
    iput v4, v0, Lorg/anothermonitor/ActivityMain;->navigationBarHeight:I

    #@1e6
    :cond_1e6
    const v4, 0x7f08002b

    #@1e9
    .line 333
    invoke-virtual {v0, v4}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@1ec
    move-result-object v4

    #@1ed
    check-cast v4, Landroid/widget/FrameLayout;

    #@1ef
    .line 334
    invoke-virtual {v4, v3}, Landroid/widget/FrameLayout;->setVisibility(I)V

    #@1f2
    .line 335
    invoke-virtual {v4}, Landroid/widget/FrameLayout;->getLayoutParams()Landroid/view/ViewGroup$LayoutParams;

    #@1f5
    move-result-object v4

    #@1f6
    check-cast v4, Landroid/widget/FrameLayout$LayoutParams;

    #@1f8
    iget v13, v0, Lorg/anothermonitor/ActivityMain;->navigationBarHeight:I

    #@1fa
    iput v13, v4, Landroid/widget/FrameLayout$LayoutParams;->height:I

    #@1fc
    .line 336
    iget-object v4, v0, Lorg/anothermonitor/ActivityMain;->mVG:Lorg/anothermonitor/ViewGraphic;

    #@1fe
    invoke-virtual {v4}, Lorg/anothermonitor/ViewGraphic;->getLayoutParams()Landroid/view/ViewGroup$LayoutParams;

    #@201
    move-result-object v4

    #@202
    check-cast v4, Landroid/widget/FrameLayout$LayoutParams;

    #@204
    iget v13, v0, Lorg/anothermonitor/ActivityMain;->navigationBarHeight:I

    #@206
    invoke-virtual {v4, v3, v3, v3, v13}, Landroid/widget/FrameLayout$LayoutParams;->setMargins(IIII)V

    #@209
    .line 337
    iget-object v4, v0, Lorg/anothermonitor/ActivityMain;->mLGraphicSurface:Landroid/widget/FrameLayout;

    #@20b
    invoke-virtual {v4}, Landroid/widget/FrameLayout;->getLayoutParams()Landroid/view/ViewGroup$LayoutParams;

    #@20e
    move-result-object v4

    #@20f
    check-cast v4, Landroid/widget/FrameLayout$LayoutParams;

    #@211
    iget v13, v0, Lorg/anothermonitor/ActivityMain;->navigationBarHeight:I

    #@213
    invoke-virtual {v4, v3, v3, v3, v13}, Landroid/widget/FrameLayout$LayoutParams;->setMargins(IIII)V

    #@216
    .line 339
    invoke-virtual {v2}, Landroid/widget/SeekBar;->getPaddingTop()I

    #@219
    move-result v4

    #@21a
    .line 340
    invoke-virtual {v2}, Landroid/widget/SeekBar;->getPaddingBottom()I

    #@21d
    move-result v13

    #@21e
    .line 341
    invoke-virtual {v2}, Landroid/widget/SeekBar;->getPaddingLeft()I

    #@221
    move-result v14

    #@222
    .line 342
    invoke-virtual {v2}, Landroid/widget/SeekBar;->getPaddingRight()I

    #@225
    move-result v15

    #@226
    .line 343
    iget v3, v0, Lorg/anothermonitor/ActivityMain;->navigationBarHeight:I

    #@228
    add-int/2addr v13, v3

    #@229
    invoke-virtual {v2, v14, v4, v15, v13}, Landroid/widget/SeekBar;->setPadding(IIII)V

    #@22c
    .line 346
    :cond_22c
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLTopBar:Landroid/widget/LinearLayout;

    #@22e
    invoke-virtual {v3}, Landroid/widget/LinearLayout;->getPaddingTop()I

    #@231
    move-result v3

    #@232
    .line 347
    iget-object v4, v0, Lorg/anothermonitor/ActivityMain;->mLTopBar:Landroid/widget/LinearLayout;

    #@234
    invoke-virtual {v4}, Landroid/widget/LinearLayout;->getPaddingBottom()I

    #@237
    move-result v4

    #@238
    .line 348
    iget-object v13, v0, Lorg/anothermonitor/ActivityMain;->mLTopBar:Landroid/widget/LinearLayout;

    #@23a
    invoke-virtual {v13}, Landroid/widget/LinearLayout;->getPaddingLeft()I

    #@23d
    move-result v13

    #@23e
    .line 349
    iget-object v14, v0, Lorg/anothermonitor/ActivityMain;->mLTopBar:Landroid/widget/LinearLayout;

    #@240
    invoke-virtual {v14}, Landroid/widget/LinearLayout;->getPaddingRight()I

    #@243
    move-result v14

    #@244
    .line 350
    iget-object v15, v0, Lorg/anothermonitor/ActivityMain;->mLTopBar:Landroid/widget/LinearLayout;

    #@246
    iget v5, v0, Lorg/anothermonitor/ActivityMain;->statusBarHeight:I

    #@248
    add-int/2addr v3, v5

    #@249
    invoke-virtual {v15, v13, v3, v14, v4}, Landroid/widget/LinearLayout;->setPadding(IIII)V

    #@24c
    :cond_24c
    const v3, 0x7f08002d

    #@24f
    .line 353
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@252
    move-result-object v3

    #@253
    check-cast v3, Landroid/widget/LinearLayout;

    #@255
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLParent:Landroid/widget/LinearLayout;

    #@257
    const v3, 0x7f08001e

    #@25a
    .line 355
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@25d
    move-result-object v3

    #@25e
    check-cast v3, Landroid/widget/ImageView;

    #@260
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLButtonMenu:Landroid/widget/ImageView;

    #@262
    .line 358
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLButtonMenu:Landroid/widget/ImageView;

    #@264
    new-instance v4, Lorg/anothermonitor/ActivityMain$9;

    #@266
    invoke-direct {v4, v0}, Lorg/anothermonitor/ActivityMain$9;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@269
    invoke-virtual {v3, v4}, Landroid/widget/ImageView;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@26c
    const v3, 0x7f08001f

    #@26f
    .line 378
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@272
    move-result-object v3

    #@273
    check-cast v3, Landroid/widget/ImageView;

    #@275
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLButtonRecord:Landroid/widget/ImageView;

    #@277
    .line 379
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLButtonRecord:Landroid/widget/ImageView;

    #@279
    new-instance v4, Lorg/anothermonitor/ActivityMain$10;

    #@27b
    invoke-direct {v4, v0}, Lorg/anothermonitor/ActivityMain$10;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@27e
    invoke-virtual {v3, v4}, Landroid/widget/ImageView;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@281
    .line 388
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLButtonRecord:Landroid/widget/ImageView;

    #@283
    new-instance v4, Lorg/anothermonitor/ActivityMain$11;

    #@285
    invoke-direct {v4, v0}, Lorg/anothermonitor/ActivityMain$11;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@288
    invoke-virtual {v3, v4}, Landroid/widget/ImageView;->setOnLongClickListener(Landroid/view/View$OnLongClickListener;)V

    #@28b
    .line 399
    invoke-virtual/range {p0 .. p0}, Lorg/anothermonitor/ActivityMain;->getLayoutInflater()Landroid/view/LayoutInflater;

    #@28e
    move-result-object v3

    #@28f
    const v4, 0x7f0b0027

    #@292
    const/4 v5, 0x0

    #@293
    invoke-virtual {v3, v4, v5}, Landroid/view/LayoutInflater;->inflate(ILandroid/view/ViewGroup;)Landroid/view/View;

    #@296
    move-result-object v3

    #@297
    check-cast v3, Landroid/widget/LinearLayout;

    #@299
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMenu:Landroid/widget/LinearLayout;

    #@29b
    .line 400
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMenu:Landroid/widget/LinearLayout;

    #@29d
    const/4 v4, 0x1

    #@29e
    invoke-virtual {v3, v4}, Landroid/widget/LinearLayout;->setFocusableInTouchMode(Z)V

    #@2a1
    .line 402
    new-instance v3, Landroid/widget/PopupWindow;

    #@2a3
    iget-object v5, v0, Lorg/anothermonitor/ActivityMain;->mLMenu:Landroid/widget/LinearLayout;

    #@2a5
    const/high16 v13, 0x43820000    # 260.0f

    #@2a7
    iget v14, v0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@2a9
    mul-float v14, v14, v13

    #@2ab
    float-to-int v13, v14

    #@2ac
    const/4 v14, -0x2

    #@2ad
    invoke-direct {v3, v5, v13, v14, v4}, Landroid/widget/PopupWindow;-><init>(Landroid/view/View;IIZ)V

    #@2b0
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mPWMenu:Landroid/widget/PopupWindow;

    #@2b2
    .line 403
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mPWMenu:Landroid/widget/PopupWindow;

    #@2b4
    const v4, 0x7f0d0006

    #@2b7
    invoke-virtual {v3, v4}, Landroid/widget/PopupWindow;->setAnimationStyle(I)V

    #@2ba
    .line 404
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mPWMenu:Landroid/widget/PopupWindow;

    #@2bc
    new-instance v4, Landroid/graphics/drawable/BitmapDrawable;

    #@2be
    invoke-direct {v4}, Landroid/graphics/drawable/BitmapDrawable;-><init>()V

    #@2c1
    invoke-virtual {v3, v4}, Landroid/widget/PopupWindow;->setBackgroundDrawable(Landroid/graphics/drawable/Drawable;)V

    #@2c4
    .line 405
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mPWMenu:Landroid/widget/PopupWindow;

    #@2c6
    invoke-virtual {v3}, Landroid/widget/PopupWindow;->getContentView()Landroid/view/View;

    #@2c9
    move-result-object v3

    #@2ca
    new-instance v4, Lorg/anothermonitor/ActivityMain$12;

    #@2cc
    invoke-direct {v4, v0}, Lorg/anothermonitor/ActivityMain$12;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@2cf
    invoke-virtual {v3, v4}, Landroid/view/View;->setOnKeyListener(Landroid/view/View$OnKeyListener;)V

    #@2d2
    .line 416
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMenu:Landroid/widget/LinearLayout;

    #@2d4
    const v4, 0x7f080026

    #@2d7
    invoke-virtual {v3, v4}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@2da
    move-result-object v3

    #@2db
    new-instance v4, Lorg/anothermonitor/ActivityMain$13;

    #@2dd
    invoke-direct {v4, v0}, Lorg/anothermonitor/ActivityMain$13;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@2e0
    invoke-virtual {v3, v4}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@2e3
    .line 424
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMenu:Landroid/widget/LinearLayout;

    #@2e5
    const v4, 0x7f08001d

    #@2e8
    invoke-virtual {v3, v4}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@2eb
    move-result-object v3

    #@2ec
    new-instance v4, Lorg/anothermonitor/ActivityMain$14;

    #@2ee
    invoke-direct {v4, v0}, Lorg/anothermonitor/ActivityMain$14;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@2f1
    invoke-virtual {v3, v4}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@2f4
    .line 432
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMenu:Landroid/widget/LinearLayout;

    #@2f6
    const v4, 0x7f080023

    #@2f9
    invoke-virtual {v3, v4}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@2fc
    move-result-object v3

    #@2fd
    new-instance v4, Lorg/anothermonitor/ActivityMain$15;

    #@2ff
    invoke-direct {v4, v0}, Lorg/anothermonitor/ActivityMain$15;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@302
    invoke-virtual {v3, v4}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@305
    const v3, 0x7f08002e

    #@308
    .line 440
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@30b
    move-result-object v3

    #@30c
    check-cast v3, Landroid/widget/LinearLayout;

    #@30e
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLProcessContainer:Landroid/widget/LinearLayout;

    #@310
    const v3, 0x7f080021

    #@313
    .line 442
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@316
    move-result-object v3

    #@317
    check-cast v3, Landroid/widget/LinearLayout;

    #@319
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLCPUTotal:Landroid/widget/LinearLayout;

    #@31b
    .line 443
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLCPUTotal:Landroid/widget/LinearLayout;

    #@31d
    invoke-virtual {v3, v6}, Landroid/widget/LinearLayout;->setTag(Ljava/lang/Object;)V

    #@320
    .line 444
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLCPUTotal:Landroid/widget/LinearLayout;

    #@322
    new-instance v4, Lorg/anothermonitor/ActivityMain$16;

    #@324
    invoke-direct {v4, v0}, Lorg/anothermonitor/ActivityMain$16;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@327
    invoke-virtual {v3, v4}, Landroid/widget/LinearLayout;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@32a
    const v3, 0x7f080020

    #@32d
    .line 450
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@330
    move-result-object v3

    #@331
    check-cast v3, Landroid/widget/LinearLayout;

    #@333
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLCPUAM:Landroid/widget/LinearLayout;

    #@335
    .line 451
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLCPUAM:Landroid/widget/LinearLayout;

    #@337
    invoke-virtual {v3, v7}, Landroid/widget/LinearLayout;->setTag(Ljava/lang/Object;)V

    #@33a
    .line 452
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLCPUAM:Landroid/widget/LinearLayout;

    #@33c
    new-instance v4, Lorg/anothermonitor/ActivityMain$17;

    #@33e
    invoke-direct {v4, v0}, Lorg/anothermonitor/ActivityMain$17;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@341
    invoke-virtual {v3, v4}, Landroid/widget/LinearLayout;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@344
    .line 458
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLCPUAM:Landroid/widget/LinearLayout;

    #@346
    const/4 v4, 0x2

    #@347
    invoke-virtual {v3, v4}, Landroid/widget/LinearLayout;->getChildAt(I)Landroid/view/View;

    #@34a
    move-result-object v3

    #@34b
    check-cast v3, Landroid/widget/LinearLayout;

    #@34d
    const/4 v5, 0x1

    #@34e
    invoke-virtual {v3, v5}, Landroid/widget/LinearLayout;->getChildAt(I)Landroid/view/View;

    #@351
    move-result-object v3

    #@352
    check-cast v3, Landroid/widget/TextView;

    #@354
    new-instance v5, Ljava/lang/StringBuilder;

    #@356
    invoke-direct {v5}, Ljava/lang/StringBuilder;-><init>()V

    #@359
    const-string v6, "Pid: "

    #@35b
    invoke-virtual {v5, v6}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@35e
    invoke-static {}, Landroid/os/Process;->myPid()I

    #@361
    move-result v6

    #@362
    invoke-virtual {v5, v6}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    #@365
    invoke-virtual {v5}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@368
    move-result-object v5

    #@369
    invoke-virtual {v3, v5}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@36c
    const v3, 0x7f08002a

    #@36f
    .line 460
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@372
    move-result-object v3

    #@373
    check-cast v3, Landroid/widget/LinearLayout;

    #@375
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMemUsed:Landroid/widget/LinearLayout;

    #@377
    .line 461
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMemUsed:Landroid/widget/LinearLayout;

    #@379
    invoke-virtual {v3, v8}, Landroid/widget/LinearLayout;->setTag(Ljava/lang/Object;)V

    #@37c
    .line 462
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMemUsed:Landroid/widget/LinearLayout;

    #@37e
    new-instance v5, Lorg/anothermonitor/ActivityMain$18;

    #@380
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$18;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@383
    invoke-virtual {v3, v5}, Landroid/widget/LinearLayout;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@386
    const v3, 0x7f080028

    #@389
    .line 468
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@38c
    move-result-object v3

    #@38d
    check-cast v3, Landroid/widget/LinearLayout;

    #@38f
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMemAvailable:Landroid/widget/LinearLayout;

    #@391
    .line 469
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMemAvailable:Landroid/widget/LinearLayout;

    #@393
    invoke-virtual {v3, v9}, Landroid/widget/LinearLayout;->setTag(Ljava/lang/Object;)V

    #@396
    .line 470
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMemAvailable:Landroid/widget/LinearLayout;

    #@398
    new-instance v5, Lorg/anothermonitor/ActivityMain$19;

    #@39a
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$19;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@39d
    invoke-virtual {v3, v5}, Landroid/widget/LinearLayout;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@3a0
    const v3, 0x7f080029

    #@3a3
    .line 476
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@3a6
    move-result-object v3

    #@3a7
    check-cast v3, Landroid/widget/LinearLayout;

    #@3a9
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMemFree:Landroid/widget/LinearLayout;

    #@3ab
    .line 477
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMemFree:Landroid/widget/LinearLayout;

    #@3ad
    invoke-virtual {v3, v10}, Landroid/widget/LinearLayout;->setTag(Ljava/lang/Object;)V

    #@3b0
    .line 478
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLMemFree:Landroid/widget/LinearLayout;

    #@3b2
    new-instance v5, Lorg/anothermonitor/ActivityMain$20;

    #@3b4
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$20;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@3b7
    invoke-virtual {v3, v5}, Landroid/widget/LinearLayout;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@3ba
    const v3, 0x7f080022

    #@3bd
    .line 484
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@3c0
    move-result-object v3

    #@3c1
    check-cast v3, Landroid/widget/LinearLayout;

    #@3c3
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLCached:Landroid/widget/LinearLayout;

    #@3c5
    .line 485
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLCached:Landroid/widget/LinearLayout;

    #@3c7
    invoke-virtual {v3, v11}, Landroid/widget/LinearLayout;->setTag(Ljava/lang/Object;)V

    #@3ca
    .line 486
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLCached:Landroid/widget/LinearLayout;

    #@3cc
    new-instance v5, Lorg/anothermonitor/ActivityMain$21;

    #@3ce
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$21;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@3d1
    invoke-virtual {v3, v5}, Landroid/widget/LinearLayout;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@3d4
    const v3, 0x7f080032

    #@3d7
    .line 492
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@3da
    move-result-object v3

    #@3db
    check-cast v3, Landroid/widget/LinearLayout;

    #@3dd
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLThreshold:Landroid/widget/LinearLayout;

    #@3df
    .line 493
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLThreshold:Landroid/widget/LinearLayout;

    #@3e1
    invoke-virtual {v3, v12}, Landroid/widget/LinearLayout;->setTag(Ljava/lang/Object;)V

    #@3e4
    .line 494
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLThreshold:Landroid/widget/LinearLayout;

    #@3e6
    new-instance v5, Lorg/anothermonitor/ActivityMain$22;

    #@3e8
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$22;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@3eb
    invoke-virtual {v3, v5}, Landroid/widget/LinearLayout;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@3ee
    const v3, 0x7f080041

    #@3f1
    .line 501
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@3f4
    move-result-object v3

    #@3f5
    check-cast v3, Landroid/widget/TextView;

    #@3f7
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVCPUTotalP:Landroid/widget/TextView;

    #@3f9
    const v3, 0x7f080040

    #@3fc
    .line 502
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@3ff
    move-result-object v3

    #@400
    check-cast v3, Landroid/widget/TextView;

    #@402
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVCPUAMP:Landroid/widget/TextView;

    #@404
    const v3, 0x7f080051

    #@407
    .line 503
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@40a
    move-result-object v3

    #@40b
    check-cast v3, Landroid/widget/TextView;

    #@40d
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVMemoryAM:Landroid/widget/TextView;

    #@40f
    const v3, 0x7f08004e

    #@412
    .line 504
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@415
    move-result-object v3

    #@416
    check-cast v3, Landroid/widget/TextView;

    #@418
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVMemTotal:Landroid/widget/TextView;

    #@41a
    const v3, 0x7f08004f

    #@41d
    .line 505
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@420
    move-result-object v3

    #@421
    check-cast v3, Landroid/widget/TextView;

    #@423
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVMemUsed:Landroid/widget/TextView;

    #@425
    const v3, 0x7f080050

    #@428
    .line 506
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@42b
    move-result-object v3

    #@42c
    check-cast v3, Landroid/widget/TextView;

    #@42e
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVMemUsedP:Landroid/widget/TextView;

    #@430
    const v3, 0x7f08004a

    #@433
    .line 507
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@436
    move-result-object v3

    #@437
    check-cast v3, Landroid/widget/TextView;

    #@439
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVMemAvailable:Landroid/widget/TextView;

    #@43b
    const v3, 0x7f08004b

    #@43e
    .line 508
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@441
    move-result-object v3

    #@442
    check-cast v3, Landroid/widget/TextView;

    #@444
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVMemAvailableP:Landroid/widget/TextView;

    #@446
    const v3, 0x7f08004c

    #@449
    .line 509
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@44c
    move-result-object v3

    #@44d
    check-cast v3, Landroid/widget/TextView;

    #@44f
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVMemFree:Landroid/widget/TextView;

    #@451
    const v3, 0x7f08004d

    #@454
    .line 510
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@457
    move-result-object v3

    #@458
    check-cast v3, Landroid/widget/TextView;

    #@45a
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVMemFreeP:Landroid/widget/TextView;

    #@45c
    const v3, 0x7f080042

    #@45f
    .line 511
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@462
    move-result-object v3

    #@463
    check-cast v3, Landroid/widget/TextView;

    #@465
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVCached:Landroid/widget/TextView;

    #@467
    const v3, 0x7f080043

    #@46a
    .line 512
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@46d
    move-result-object v3

    #@46e
    check-cast v3, Landroid/widget/TextView;

    #@470
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVCachedP:Landroid/widget/TextView;

    #@472
    const v3, 0x7f080054

    #@475
    .line 513
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@478
    move-result-object v3

    #@479
    check-cast v3, Landroid/widget/TextView;

    #@47b
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVThreshold:Landroid/widget/TextView;

    #@47d
    const v3, 0x7f080055

    #@480
    .line 514
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@483
    move-result-object v3

    #@484
    check-cast v3, Landroid/widget/TextView;

    #@486
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mTVThresholdP:Landroid/widget/TextView;

    #@488
    const v3, 0x7f080030

    #@48b
    .line 518
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@48e
    move-result-object v3

    #@48f
    check-cast v3, Landroid/widget/FrameLayout;

    #@491
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLSettings:Landroid/widget/FrameLayout;

    #@493
    .line 519
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLSettings:Landroid/widget/FrameLayout;

    #@495
    invoke-virtual {v3}, Landroid/widget/FrameLayout;->getViewTreeObserver()Landroid/view/ViewTreeObserver;

    #@498
    move-result-object v3

    #@499
    new-instance v5, Lorg/anothermonitor/ActivityMain$23;

    #@49b
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$23;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@49e
    invoke-virtual {v3, v5}, Landroid/view/ViewTreeObserver;->addOnGlobalLayoutListener(Landroid/view/ViewTreeObserver$OnGlobalLayoutListener;)V

    #@4a1
    .line 529
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLGraphicSurface:Landroid/widget/FrameLayout;

    #@4a3
    new-instance v5, Lorg/anothermonitor/ActivityMain$24;

    #@4a5
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$24;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@4a8
    invoke-virtual {v3, v5}, Landroid/widget/FrameLayout;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@4ab
    .line 535
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mLGraphicSurface:Landroid/widget/FrameLayout;

    #@4ad
    new-instance v5, Lorg/anothermonitor/ActivityMain$25;

    #@4af
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$25;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@4b2
    invoke-virtual {v3, v5}, Landroid/widget/FrameLayout;->setOnLongClickListener(Landroid/view/View$OnLongClickListener;)V

    #@4b5
    .line 543
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mVG:Lorg/anothermonitor/ViewGraphic;

    #@4b7
    const/4 v5, 0x0

    #@4b8
    invoke-virtual {v3, v5}, Lorg/anothermonitor/ViewGraphic;->setOpaque(Z)V

    #@4bb
    .line 548
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mVG:Lorg/anothermonitor/ViewGraphic;

    #@4bd
    new-instance v5, Lorg/anothermonitor/ActivityMain$26;

    #@4bf
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$26;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@4c2
    invoke-virtual {v3, v5}, Lorg/anothermonitor/ViewGraphic;->setSurfaceTextureListener(Landroid/view/TextureView$SurfaceTextureListener;)V

    #@4c5
    .line 586
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mVG:Lorg/anothermonitor/ViewGraphic;

    #@4c7
    invoke-virtual {v3}, Lorg/anothermonitor/ViewGraphic;->getViewTreeObserver()Landroid/view/ViewTreeObserver;

    #@4ca
    move-result-object v3

    #@4cb
    new-instance v5, Lorg/anothermonitor/ActivityMain$27;

    #@4cd
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$27;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@4d0
    invoke-virtual {v3, v5}, Landroid/view/ViewTreeObserver;->addOnGlobalLayoutListener(Landroid/view/ViewTreeObserver$OnGlobalLayoutListener;)V

    #@4d3
    const v3, 0x7f080002

    #@4d6
    .line 599
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@4d9
    move-result-object v3

    #@4da
    check-cast v3, Landroid/widget/Button;

    #@4dc
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mBChooseProcess:Landroid/widget/Button;

    #@4de
    .line 600
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mBChooseProcess:Landroid/widget/Button;

    #@4e0
    new-instance v5, Lorg/anothermonitor/ActivityMain$28;

    #@4e2
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$28;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@4e5
    invoke-virtual {v3, v5}, Landroid/widget/Button;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@4e8
    const v3, 0x7f08000b

    #@4eb
    .line 608
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@4ee
    move-result-object v3

    #@4ef
    check-cast v3, Landroid/widget/Button;

    #@4f1
    iput-object v3, v0, Lorg/anothermonitor/ActivityMain;->mBRemoveAll:Landroid/widget/Button;

    #@4f3
    .line 609
    iget-object v3, v0, Lorg/anothermonitor/ActivityMain;->mBRemoveAll:Landroid/widget/Button;

    #@4f5
    new-instance v5, Lorg/anothermonitor/ActivityMain$29;

    #@4f7
    invoke-direct {v5, v0}, Lorg/anothermonitor/ActivityMain$29;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@4fa
    invoke-virtual {v3, v5}, Landroid/widget/Button;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@4fd
    const v3, 0x7f080047

    #@500
    .line 624
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@503
    move-result-object v3

    #@504
    check-cast v3, Landroid/widget/TextView;

    #@506
    .line 625
    new-instance v5, Ljava/lang/StringBuilder;

    #@508
    invoke-direct {v5}, Ljava/lang/StringBuilder;-><init>()V

    #@50b
    const v6, 0x7f0c002d

    #@50e
    invoke-virtual {v0, v6}, Lorg/anothermonitor/ActivityMain;->getString(I)Ljava/lang/String;

    #@511
    move-result-object v6

    #@512
    invoke-virtual {v5, v6}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@515
    const-string v6, " "

    #@517
    invoke-virtual {v5, v6}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@51a
    iget-object v7, v0, Lorg/anothermonitor/ActivityMain;->mFormatTime:Ljava/text/DecimalFormat;

    #@51c
    iget v8, v0, Lorg/anothermonitor/ActivityMain;->intervalRead:I

    #@51e
    int-to-float v8, v8

    #@51f
    const/high16 v9, 0x447a0000    # 1000.0f

    #@521
    div-float/2addr v8, v9

    #@522
    float-to-double v8, v8

    #@523
    invoke-virtual {v7, v8, v9}, Ljava/text/DecimalFormat;->format(D)Ljava/lang/String;

    #@526
    move-result-object v7

    #@527
    invoke-virtual {v5, v7}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@52a
    const-string v7, " s"

    #@52c
    invoke-virtual {v5, v7}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@52f
    invoke-virtual {v5}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@532
    move-result-object v5

    #@533
    invoke-virtual {v3, v5}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@536
    const v5, 0x7f080048

    #@539
    .line 626
    invoke-virtual {v0, v5}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@53c
    move-result-object v5

    #@53d
    check-cast v5, Landroid/widget/TextView;

    #@53f
    .line 627
    new-instance v7, Ljava/lang/StringBuilder;

    #@541
    invoke-direct {v7}, Ljava/lang/StringBuilder;-><init>()V

    #@544
    const v8, 0x7f0c002e

    #@547
    invoke-virtual {v0, v8}, Lorg/anothermonitor/ActivityMain;->getString(I)Ljava/lang/String;

    #@54a
    move-result-object v8

    #@54b
    invoke-virtual {v7, v8}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@54e
    invoke-virtual {v7, v6}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@551
    iget-object v8, v0, Lorg/anothermonitor/ActivityMain;->mFormatTime:Ljava/text/DecimalFormat;

    #@553
    iget v9, v0, Lorg/anothermonitor/ActivityMain;->intervalUpdate:I

    #@555
    int-to-float v9, v9

    #@556
    const/high16 v10, 0x447a0000    # 1000.0f

    #@558
    div-float/2addr v9, v10

    #@559
    float-to-double v9, v9

    #@55a
    invoke-virtual {v8, v9, v10}, Ljava/text/DecimalFormat;->format(D)Ljava/lang/String;

    #@55d
    move-result-object v8

    #@55e
    invoke-virtual {v7, v8}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@561
    const-string v8, " s"

    #@563
    invoke-virtual {v7, v8}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@566
    invoke-virtual {v7}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@569
    move-result-object v7

    #@56a
    invoke-virtual {v5, v7}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@56d
    const v7, 0x7f080049

    #@570
    .line 628
    invoke-virtual {v0, v7}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@573
    move-result-object v7

    #@574
    check-cast v7, Landroid/widget/TextView;

    #@576
    .line 629
    new-instance v8, Ljava/lang/StringBuilder;

    #@578
    invoke-direct {v8}, Ljava/lang/StringBuilder;-><init>()V

    #@57b
    const v9, 0x7f0c002f

    #@57e
    invoke-virtual {v0, v9}, Lorg/anothermonitor/ActivityMain;->getString(I)Ljava/lang/String;

    #@581
    move-result-object v9

    #@582
    invoke-virtual {v8, v9}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@585
    invoke-virtual {v8, v6}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@588
    iget v6, v0, Lorg/anothermonitor/ActivityMain;->intervalWidth:I

    #@58a
    invoke-virtual {v8, v6}, Ljava/lang/StringBuilder;->append(I)Ljava/lang/StringBuilder;

    #@58d
    const-string v6, " dp"

    #@58f
    invoke-virtual {v8, v6}, Ljava/lang/StringBuilder;->append(Ljava/lang/String;)Ljava/lang/StringBuilder;

    #@592
    invoke-virtual {v8}, Ljava/lang/StringBuilder;->toString()Ljava/lang/String;

    #@595
    move-result-object v6

    #@596
    invoke-virtual {v7, v6}, Landroid/widget/TextView;->setText(Ljava/lang/CharSequence;)V

    #@599
    const v6, 0x7f080037

    #@59c
    .line 631
    invoke-virtual {v0, v6}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@59f
    move-result-object v6

    #@5a0
    check-cast v6, Landroid/widget/SeekBar;

    #@5a2
    iput-object v6, v0, Lorg/anothermonitor/ActivityMain;->mSBRead:Landroid/widget/SeekBar;

    #@5a4
    .line 633
    iget v6, v0, Lorg/anothermonitor/ActivityMain;->intervalRead:I

    #@5a6
    const/16 v8, 0x1f4

    #@5a8
    if-eq v6, v8, :cond_5b6

    #@5aa
    const/16 v9, 0x3e8

    #@5ac
    if-eq v6, v9, :cond_5bc

    #@5ae
    const/16 v9, 0x7d0

    #@5b0
    if-eq v6, v9, :cond_5ba

    #@5b2
    const/16 v9, 0xfa0

    #@5b4
    if-eq v6, v9, :cond_5b8

    #@5b6
    :cond_5b6
    const/4 v6, 0x0

    #@5b7
    goto :goto_5bd

    #@5b8
    :cond_5b8
    const/4 v6, 0x4

    #@5b9
    goto :goto_5bd

    #@5ba
    :cond_5ba
    const/4 v6, 0x2

    #@5bb
    goto :goto_5bd

    #@5bc
    :cond_5bc
    const/4 v6, 0x1

    #@5bd
    .line 639
    :goto_5bd
    iget-object v9, v0, Lorg/anothermonitor/ActivityMain;->mSBRead:Landroid/widget/SeekBar;

    #@5bf
    invoke-virtual {v9, v6}, Landroid/widget/SeekBar;->setProgress(I)V

    #@5c2
    .line 640
    iget-object v6, v0, Lorg/anothermonitor/ActivityMain;->mSBRead:Landroid/widget/SeekBar;

    #@5c4
    new-instance v9, Lorg/anothermonitor/ActivityMain$30;

    #@5c6
    invoke-direct {v9, v0, v3}, Lorg/anothermonitor/ActivityMain$30;-><init>(Lorg/anothermonitor/ActivityMain;Landroid/widget/TextView;)V

    #@5c9
    invoke-virtual {v6, v9}, Landroid/widget/SeekBar;->setOnSeekBarChangeListener(Landroid/widget/SeekBar$OnSeekBarChangeListener;)V

    #@5cc
    const v3, 0x7f080038

    #@5cf
    .line 665
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@5d2
    move-result-object v3

    #@5d3
    check-cast v3, Landroid/widget/SeekBar;

    #@5d5
    .line 667
    iget v6, v0, Lorg/anothermonitor/ActivityMain;->intervalUpdate:I

    #@5d7
    if-eq v6, v8, :cond_5ed

    #@5d9
    const/16 v9, 0x3e8

    #@5db
    if-eq v6, v9, :cond_5eb

    #@5dd
    const/16 v10, 0x7d0

    #@5df
    if-eq v6, v10, :cond_5e9

    #@5e1
    const/16 v10, 0xfa0

    #@5e3
    if-eq v6, v10, :cond_5e7

    #@5e5
    :goto_5e5
    const/4 v6, 0x0

    #@5e6
    goto :goto_5f0

    #@5e7
    :cond_5e7
    const/4 v6, 0x3

    #@5e8
    goto :goto_5f0

    #@5e9
    :cond_5e9
    const/4 v6, 0x2

    #@5ea
    goto :goto_5f0

    #@5eb
    :cond_5eb
    const/4 v6, 0x1

    #@5ec
    goto :goto_5f0

    #@5ed
    :cond_5ed
    const/16 v9, 0x3e8

    #@5ef
    goto :goto_5e5

    #@5f0
    .line 673
    :goto_5f0
    invoke-virtual {v3, v6}, Landroid/widget/SeekBar;->setProgress(I)V

    #@5f3
    .line 674
    new-instance v6, Lorg/anothermonitor/ActivityMain$31;

    #@5f5
    invoke-direct {v6, v0, v3, v5}, Lorg/anothermonitor/ActivityMain$31;-><init>(Lorg/anothermonitor/ActivityMain;Landroid/widget/SeekBar;Landroid/widget/TextView;)V

    #@5f8
    invoke-virtual {v3, v6}, Landroid/widget/SeekBar;->setOnSeekBarChangeListener(Landroid/widget/SeekBar$OnSeekBarChangeListener;)V

    #@5fb
    .line 698
    iget v5, v0, Lorg/anothermonitor/ActivityMain;->intervalWidth:I

    #@5fd
    const/4 v6, 0x1

    #@5fe
    if-eq v5, v6, :cond_609

    #@600
    if-eq v5, v4, :cond_60d

    #@602
    const/4 v6, 0x5

    #@603
    if-eq v5, v6, :cond_60e

    #@605
    const/16 v4, 0xa

    #@607
    if-eq v5, v4, :cond_60b

    #@609
    :cond_609
    const/4 v4, 0x0

    #@60a
    goto :goto_60e

    #@60b
    :cond_60b
    const/4 v4, 0x4

    #@60c
    goto :goto_60e

    #@60d
    :cond_60d
    const/4 v4, 0x1

    #@60e
    .line 704
    :cond_60e
    :goto_60e
    invoke-virtual {v2, v4}, Landroid/widget/SeekBar;->setProgress(I)V

    #@611
    .line 705
    new-instance v4, Lorg/anothermonitor/ActivityMain$32;

    #@613
    invoke-direct {v4, v0, v2, v7}, Lorg/anothermonitor/ActivityMain$32;-><init>(Lorg/anothermonitor/ActivityMain;Landroid/widget/SeekBar;Landroid/widget/TextView;)V

    #@616
    invoke-virtual {v2, v4}, Landroid/widget/SeekBar;->setOnSeekBarChangeListener(Landroid/widget/SeekBar$OnSeekBarChangeListener;)V

    #@619
    const v4, 0x7f08002c

    #@61c
    .line 728
    invoke-virtual {v0, v4}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@61f
    move-result-object v4

    #@620
    check-cast v4, Landroid/widget/FrameLayout;

    #@622
    iput-object v4, v0, Lorg/anothermonitor/ActivityMain;->mCloseSettings:Landroid/widget/FrameLayout;

    #@624
    .line 729
    iget-object v4, v0, Lorg/anothermonitor/ActivityMain;->mCloseSettings:Landroid/widget/FrameLayout;

    #@626
    new-instance v5, Lorg/anothermonitor/ActivityMain$33;

    #@628
    invoke-direct {v5, v0, v3, v2}, Lorg/anothermonitor/ActivityMain$33;-><init>(Lorg/anothermonitor/ActivityMain;Landroid/widget/SeekBar;Landroid/widget/SeekBar;)V

    #@62b
    invoke-virtual {v4, v5}, Landroid/widget/FrameLayout;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@62e
    .line 803
    sget v2, Landroid/os/Build$VERSION;->SDK_INT:I

    #@630
    const/16 v3, 0x17

    #@632
    if-lt v2, v3, :cond_648

    #@634
    const-string v2, "android.permission.WRITE_EXTERNAL_STORAGE"

    #@636
    invoke-virtual {v0, v2}, Lorg/anothermonitor/ActivityMain;->checkSelfPermission(Ljava/lang/String;)I

    #@639
    move-result v2

    #@63a
    const/4 v3, -0x1

    #@63b
    if-ne v2, v3, :cond_648

    #@63d
    const/4 v2, 0x1

    #@63e
    new-array v3, v2, [Ljava/lang/String;

    #@640
    const-string v4, "android.permission.WRITE_EXTERNAL_STORAGE"

    #@642
    const/4 v5, 0x0

    #@643
    aput-object v4, v3, v5

    #@645
    .line 804
    invoke-static {v0, v3, v2}, Landroidx/core/app/ActivityCompat;->requestPermissions(Landroid/app/Activity;[Ljava/lang/String;I)V

    #@648
    :cond_648
    if-eqz v1, :cond_6ab

    #@64a
    .line 806
    invoke-virtual/range {p1 .. p1}, Landroid/os/Bundle;->isEmpty()Z

    #@64d
    move-result v2

    #@64e
    if-nez v2, :cond_6ab

    #@650
    const-string v2, "processesMode"

    #@652
    .line 807
    invoke-virtual {v1, v2}, Landroid/os/Bundle;->getInt(Ljava/lang/String;)I

    #@655
    move-result v2

    #@656
    iput v2, v0, Lorg/anothermonitor/ActivityMain;->processesMode:I

    #@658
    .line 808
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mBMemory:Landroid/widget/Button;

    #@65a
    iget v3, v0, Lorg/anothermonitor/ActivityMain;->processesMode:I

    #@65c
    if-nez v3, :cond_662

    #@65e
    const v3, 0x7f0c0067

    #@661
    goto :goto_665

    #@662
    :cond_662
    const v3, 0x7f0c0043

    #@665
    :goto_665
    invoke-virtual {v0, v3}, Lorg/anothermonitor/ActivityMain;->getString(I)Ljava/lang/String;

    #@668
    move-result-object v3

    #@669
    invoke-virtual {v2, v3}, Landroid/widget/Button;->setText(Ljava/lang/CharSequence;)V

    #@66c
    .line 809
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mVG:Lorg/anothermonitor/ViewGraphic;

    #@66e
    iget v3, v0, Lorg/anothermonitor/ActivityMain;->processesMode:I

    #@670
    invoke-virtual {v2, v3}, Lorg/anothermonitor/ViewGraphic;->setProcessesMode(I)V

    #@673
    const-string v2, "canvasLocked"

    #@675
    .line 811
    invoke-virtual {v1, v2}, Landroid/os/Bundle;->getBoolean(Ljava/lang/String;)Z

    #@678
    move-result v2

    #@679
    iput-boolean v2, v0, Lorg/anothermonitor/ActivityMain;->canvasLocked:Z

    #@67b
    const-string v2, "settingsShown"

    #@67d
    .line 812
    invoke-virtual {v1, v2}, Landroid/os/Bundle;->getBoolean(Ljava/lang/String;)Z

    #@680
    move-result v2

    #@681
    iput-boolean v2, v0, Lorg/anothermonitor/ActivityMain;->settingsShown:Z

    #@683
    .line 813
    iget-boolean v2, v0, Lorg/anothermonitor/ActivityMain;->settingsShown:Z

    #@685
    if-eqz v2, :cond_695

    #@687
    .line 814
    iget-object v2, v0, Lorg/anothermonitor/ActivityMain;->mLSettings:Landroid/widget/FrameLayout;

    #@689
    invoke-virtual {v2}, Landroid/widget/FrameLayout;->getViewTreeObserver()Landroid/view/ViewTreeObserver;

    #@68c
    move-result-object v2

    #@68d
    new-instance v3, Lorg/anothermonitor/ActivityMain$34;

    #@68f
    invoke-direct {v3, v0}, Lorg/anothermonitor/ActivityMain$34;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@692
    invoke-virtual {v2, v3}, Landroid/view/ViewTreeObserver;->addOnGlobalLayoutListener(Landroid/view/ViewTreeObserver$OnGlobalLayoutListener;)V

    #@695
    :cond_695
    const-string v2, "menuShown"

    #@697
    .line 821
    invoke-virtual {v1, v2}, Landroid/os/Bundle;->getBoolean(Ljava/lang/String;)Z

    #@69a
    move-result v1

    #@69b
    if-eqz v1, :cond_6ab

    #@69d
    .line 822
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mLTopBar:Landroid/widget/LinearLayout;

    #@69f
    invoke-virtual {v1}, Landroid/widget/LinearLayout;->getViewTreeObserver()Landroid/view/ViewTreeObserver;

    #@6a2
    move-result-object v1

    #@6a3
    new-instance v2, Lorg/anothermonitor/ActivityMain$35;

    #@6a5
    invoke-direct {v2, v0}, Lorg/anothermonitor/ActivityMain$35;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@6a8
    invoke-virtual {v1, v2}, Landroid/view/ViewTreeObserver;->addOnGlobalLayoutListener(Landroid/view/ViewTreeObserver$OnGlobalLayoutListener;)V

    #@6ab
    .line 832
    :cond_6ab
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@6ad
    const-string v2, "firstTime"

    #@6af
    const/4 v3, 0x1

    #@6b0
    invoke-interface {v1, v2, v3}, Landroid/content/SharedPreferences;->getBoolean(Ljava/lang/String;Z)Z

    #@6b3
    move-result v1

    #@6b4
    const-string v2, "firstTimeDate"

    #@6b6
    if-eqz v1, :cond_73c

    #@6b8
    .line 833
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@6ba
    invoke-interface {v1}, Landroid/content/SharedPreferences;->edit()Landroid/content/SharedPreferences$Editor;

    #@6bd
    move-result-object v1

    #@6be
    const-string v3, "Europe/London"

    #@6c0
    invoke-static {v3}, Ljava/util/TimeZone;->getTimeZone(Ljava/lang/String;)Ljava/util/TimeZone;

    #@6c3
    move-result-object v3

    #@6c4
    invoke-static {v3}, Ljava/util/Calendar;->getInstance(Ljava/util/TimeZone;)Ljava/util/Calendar;

    #@6c7
    move-result-object v3

    #@6c8
    invoke-virtual {v3}, Ljava/util/Calendar;->getTimeInMillis()J

    #@6cb
    move-result-wide v3

    #@6cc
    invoke-interface {v1, v2, v3, v4}, Landroid/content/SharedPreferences$Editor;->putLong(Ljava/lang/String;J)Landroid/content/SharedPreferences$Editor;

    #@6cf
    move-result-object v1

    #@6d0
    invoke-interface {v1}, Landroid/content/SharedPreferences$Editor;->apply()V

    #@6d3
    const v1, 0x7f08005d

    #@6d6
    .line 834
    invoke-virtual {v0, v1}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@6d9
    move-result-object v1

    #@6da
    check-cast v1, Landroid/view/ViewStub;

    #@6dc
    if-eqz v1, :cond_73c

    #@6de
    .line 836
    invoke-virtual {v1}, Landroid/view/ViewStub;->inflate()Landroid/view/View;

    #@6e1
    move-result-object v1

    #@6e2
    check-cast v1, Landroid/widget/LinearLayout;

    #@6e4
    iput-object v1, v0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@6e6
    .line 839
    sget v1, Landroid/os/Build$VERSION;->SDK_INT:I

    #@6e8
    const/16 v3, 0x13

    #@6ea
    if-lt v1, v3, :cond_6ef

    #@6ec
    .line 840
    iget v3, v0, Lorg/anothermonitor/ActivityMain;->navigationBarHeight:I

    #@6ee
    goto :goto_6f0

    #@6ef
    :cond_6ef
    const/4 v3, 0x0

    #@6f0
    .line 841
    :goto_6f0
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@6f2
    invoke-virtual {v1}, Landroid/widget/LinearLayout;->getLayoutParams()Landroid/view/ViewGroup$LayoutParams;

    #@6f5
    move-result-object v1

    #@6f6
    check-cast v1, Landroid/widget/FrameLayout$LayoutParams;

    #@6f8
    const/high16 v4, 0x420c0000    # 35.0f

    #@6fa
    iget v5, v0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@6fc
    mul-float v5, v5, v4

    #@6fe
    float-to-int v4, v5

    #@6ff
    add-int/2addr v4, v3

    #@700
    const/4 v3, 0x0

    #@701
    invoke-virtual {v1, v3, v3, v3, v4}, Landroid/widget/FrameLayout$LayoutParams;->setMargins(IIII)V

    #@704
    .line 843
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@706
    const v3, 0x7f080008

    #@709
    invoke-virtual {v1, v3}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@70c
    move-result-object v1

    #@70d
    new-instance v3, Lorg/anothermonitor/ActivityMain$36;

    #@70f
    invoke-direct {v3, v0}, Lorg/anothermonitor/ActivityMain$36;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@712
    invoke-virtual {v1, v3}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@715
    .line 857
    iget v3, v0, Lorg/anothermonitor/ActivityMain;->animDuration:I

    #@717
    .line 859
    iget-boolean v1, v0, Lorg/anothermonitor/ActivityMain;->orientationChanged:Z

    #@719
    if-eqz v1, :cond_71d

    #@71b
    const/4 v3, 0x0

    #@71c
    const/4 v8, 0x0

    #@71d
    .line 863
    :cond_71d
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mLWelcome:Landroid/widget/LinearLayout;

    #@71f
    invoke-virtual {v1}, Landroid/widget/LinearLayout;->animate()Landroid/view/ViewPropertyAnimator;

    #@722
    move-result-object v1

    #@723
    int-to-long v4, v8

    #@724
    invoke-virtual {v1, v4, v5}, Landroid/view/ViewPropertyAnimator;->setStartDelay(J)Landroid/view/ViewPropertyAnimator;

    #@727
    move-result-object v1

    #@728
    int-to-long v3, v3

    #@729
    invoke-virtual {v1, v3, v4}, Landroid/view/ViewPropertyAnimator;->setDuration(J)Landroid/view/ViewPropertyAnimator;

    #@72c
    move-result-object v1

    #@72d
    const/high16 v3, 0x3f800000    # 1.0f

    #@72f
    invoke-virtual {v1, v3}, Landroid/view/ViewPropertyAnimator;->alpha(F)Landroid/view/ViewPropertyAnimator;

    #@732
    move-result-object v1

    #@733
    const/high16 v3, 0x41700000    # 15.0f

    #@735
    iget v4, v0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@737
    mul-float v4, v4, v3

    #@739
    invoke-virtual {v1, v4}, Landroid/view/ViewPropertyAnimator;->translationYBy(F)Landroid/view/ViewPropertyAnimator;

    #@73c
    :cond_73c
    const-string v1, "Europe/London"

    #@73e
    .line 867
    invoke-static {v1}, Ljava/util/TimeZone;->getTimeZone(Ljava/lang/String;)Ljava/util/TimeZone;

    #@741
    move-result-object v1

    #@742
    invoke-static {v1}, Ljava/util/Calendar;->getInstance(Ljava/util/TimeZone;)Ljava/util/Calendar;

    #@745
    move-result-object v1

    #@746
    invoke-virtual {v1}, Ljava/util/Calendar;->getTimeInMillis()J

    #@749
    move-result-wide v3

    #@74a
    .line 870
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@74c
    const-wide/16 v5, 0x1

    #@74e
    invoke-interface {v1, v2, v5, v6}, Landroid/content/SharedPreferences;->getLong(Ljava/lang/String;J)J

    #@751
    move-result-wide v5

    #@752
    sub-long v5, v3, v5

    #@754
    long-to-float v1, v5

    #@755
    const v5, 0x4ca4cb80    # 8.64E7f

    #@758
    div-float/2addr v1, v5

    #@759
    const/high16 v5, 0x40800000    # 4.0f

    #@75b
    cmpl-float v1, v1, v5

    #@75d
    if-lez v1, :cond_76d

    #@75f
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@761
    const-string v5, "feedbackFirstTime"

    #@763
    const/4 v6, 0x1

    #@764
    .line 871
    invoke-interface {v1, v5, v6}, Landroid/content/SharedPreferences;->getBoolean(Ljava/lang/String;Z)Z

    #@767
    move-result v1

    #@768
    if-nez v1, :cond_76b

    #@76a
    goto :goto_76d

    #@76b
    :cond_76b
    const/4 v3, 0x0

    #@76c
    goto :goto_78c

    #@76d
    :cond_76d
    :goto_76d
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@76f
    const-wide/16 v5, 0x1

    #@771
    .line 872
    invoke-interface {v1, v2, v5, v6}, Landroid/content/SharedPreferences;->getLong(Ljava/lang/String;J)J

    #@774
    move-result-wide v1

    #@775
    sub-long/2addr v3, v1

    #@776
    long-to-float v1, v3

    #@777
    const v2, 0x4ca4cb80    # 8.64E7f

    #@77a
    div-float/2addr v1, v2

    #@77b
    const/high16 v2, 0x42b40000    # 90.0f

    #@77d
    cmpl-float v1, v1, v2

    #@77f
    if-lez v1, :cond_828

    #@781
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@783
    const-string v2, "feedbackDone"

    #@785
    const/4 v3, 0x0

    #@786
    .line 873
    invoke-interface {v1, v2, v3}, Landroid/content/SharedPreferences;->getBoolean(Ljava/lang/String;Z)Z

    #@789
    move-result v1

    #@78a
    if-nez v1, :cond_828

    #@78c
    .line 874
    :goto_78c
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mPrefs:Landroid/content/SharedPreferences;

    #@78e
    invoke-interface {v1}, Landroid/content/SharedPreferences;->edit()Landroid/content/SharedPreferences$Editor;

    #@791
    move-result-object v1

    #@792
    const-string v2, "feedbackFirstTime"

    #@794
    invoke-interface {v1, v2, v3}, Landroid/content/SharedPreferences$Editor;->putBoolean(Ljava/lang/String;Z)Landroid/content/SharedPreferences$Editor;

    #@797
    move-result-object v1

    #@798
    invoke-interface {v1}, Landroid/content/SharedPreferences$Editor;->apply()V

    #@79b
    const v1, 0x7f08005b

    #@79e
    .line 875
    invoke-virtual {v0, v1}, Lorg/anothermonitor/ActivityMain;->findViewById(I)Landroid/view/View;

    #@7a1
    move-result-object v1

    #@7a2
    check-cast v1, Landroid/view/ViewStub;

    #@7a4
    if-eqz v1, :cond_828

    #@7a6
    .line 877
    invoke-virtual {v1}, Landroid/view/ViewStub;->inflate()Landroid/view/View;

    #@7a9
    move-result-object v1

    #@7aa
    check-cast v1, Landroid/widget/LinearLayout;

    #@7ac
    iput-object v1, v0, Lorg/anothermonitor/ActivityMain;->mLFeedback:Landroid/widget/LinearLayout;

    #@7ae
    .line 880
    sget v1, Landroid/os/Build$VERSION;->SDK_INT:I

    #@7b0
    const/16 v2, 0x13

    #@7b2
    if-lt v1, v2, :cond_7b7

    #@7b4
    .line 881
    iget v3, v0, Lorg/anothermonitor/ActivityMain;->navigationBarHeight:I

    #@7b6
    goto :goto_7b8

    #@7b7
    :cond_7b7
    const/4 v3, 0x0

    #@7b8
    .line 882
    :goto_7b8
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mLFeedback:Landroid/widget/LinearLayout;

    #@7ba
    invoke-virtual {v1}, Landroid/widget/LinearLayout;->getLayoutParams()Landroid/view/ViewGroup$LayoutParams;

    #@7bd
    move-result-object v1

    #@7be
    check-cast v1, Landroid/widget/FrameLayout$LayoutParams;

    #@7c0
    const/high16 v2, 0x420c0000    # 35.0f

    #@7c2
    iget v4, v0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@7c4
    mul-float v4, v4, v2

    #@7c6
    float-to-int v2, v4

    #@7c7
    add-int/2addr v2, v3

    #@7c8
    const/4 v5, 0x0

    #@7c9
    invoke-virtual {v1, v5, v5, v5, v2}, Landroid/widget/FrameLayout$LayoutParams;->setMargins(IIII)V

    #@7cc
    .line 884
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mLFeedback:Landroid/widget/LinearLayout;

    #@7ce
    const v2, 0x7f080005

    #@7d1
    invoke-virtual {v1, v2}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@7d4
    move-result-object v1

    #@7d5
    new-instance v2, Lorg/anothermonitor/ActivityMain$37;

    #@7d7
    invoke-direct {v2, v0}, Lorg/anothermonitor/ActivityMain$37;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@7da
    invoke-virtual {v1, v2}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@7dd
    .line 905
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mLFeedback:Landroid/widget/LinearLayout;

    #@7df
    const v2, 0x7f080003

    #@7e2
    invoke-virtual {v1, v2}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@7e5
    move-result-object v1

    #@7e6
    new-instance v2, Lorg/anothermonitor/ActivityMain$38;

    #@7e8
    invoke-direct {v2, v0}, Lorg/anothermonitor/ActivityMain$38;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@7eb
    invoke-virtual {v1, v2}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@7ee
    .line 919
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mLFeedback:Landroid/widget/LinearLayout;

    #@7f0
    const v2, 0x7f080004

    #@7f3
    invoke-virtual {v1, v2}, Landroid/widget/LinearLayout;->findViewById(I)Landroid/view/View;

    #@7f6
    move-result-object v1

    #@7f7
    new-instance v2, Lorg/anothermonitor/ActivityMain$39;

    #@7f9
    invoke-direct {v2, v0}, Lorg/anothermonitor/ActivityMain$39;-><init>(Lorg/anothermonitor/ActivityMain;)V

    #@7fc
    invoke-virtual {v1, v2}, Landroid/view/View;->setOnClickListener(Landroid/view/View$OnClickListener;)V

    #@7ff
    .line 934
    iget v3, v0, Lorg/anothermonitor/ActivityMain;->animDuration:I

    #@801
    .line 936
    iget-boolean v1, v0, Lorg/anothermonitor/ActivityMain;->orientationChanged:Z

    #@803
    if-eqz v1, :cond_807

    #@805
    const/4 v3, 0x0

    #@806
    goto :goto_809

    #@807
    :cond_807
    const/16 v5, 0x3e8

    #@809
    .line 940
    :goto_809
    iget-object v1, v0, Lorg/anothermonitor/ActivityMain;->mLFeedback:Landroid/widget/LinearLayout;

    #@80b
    invoke-virtual {v1}, Landroid/widget/LinearLayout;->animate()Landroid/view/ViewPropertyAnimator;

    #@80e
    move-result-object v1

    #@80f
    int-to-long v4, v5

    #@810
    invoke-virtual {v1, v4, v5}, Landroid/view/ViewPropertyAnimator;->setStartDelay(J)Landroid/view/ViewPropertyAnimator;

    #@813
    move-result-object v1

    #@814
    int-to-long v2, v3

    #@815
    invoke-virtual {v1, v2, v3}, Landroid/view/ViewPropertyAnimator;->setDuration(J)Landroid/view/ViewPropertyAnimator;

    #@818
    move-result-object v1

    #@819
    const/high16 v2, 0x3f800000    # 1.0f

    #@81b
    invoke-virtual {v1, v2}, Landroid/view/ViewPropertyAnimator;->alpha(F)Landroid/view/ViewPropertyAnimator;

    #@81e
    move-result-object v1

    #@81f
    const/high16 v2, 0x41700000    # 15.0f

    #@821
    iget v3, v0, Lorg/anothermonitor/ActivityMain;->sD:F

    #@823
    mul-float v3, v3, v2

    #@825
    invoke-virtual {v1, v3}, Landroid/view/ViewPropertyAnimator;->translationYBy(F)Landroid/view/ViewPropertyAnimator;

    #@828
    :cond_828
    return-void
.end method

.method public onDestroy()V
    .registers 3

    #@0
    .line 1393
    invoke-super {p0}, Landroid/app/Activity;->onDestroy()V

    #@3
    const/4 v0, 0x0

    #@4
    .line 1394
    iput-boolean v0, p0, Lorg/anothermonitor/ActivityMain;->orientationChanged:Z

    #@6
    .line 1395
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mThread:Ljava/lang/Thread;

    #@8
    if-eqz v0, :cond_10

    #@a
    .line 1396
    invoke-virtual {v0}, Ljava/lang/Thread;->interrupt()V

    #@d
    const/4 v0, 0x0

    #@e
    .line 1397
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->mThread:Ljava/lang/Thread;

    #@10
    .line 1399
    :cond_10
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mHandler:Landroid/os/Handler;

    #@12
    iget-object v1, p0, Lorg/anothermonitor/ActivityMain;->drawRunnable:Ljava/lang/Runnable;

    #@14
    invoke-virtual {v0, v1}, Landroid/os/Handler;->removeCallbacks(Ljava/lang/Runnable;)V

    #@17
    .line 1400
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mPWMenu:Landroid/widget/PopupWindow;

    #@19
    invoke-virtual {v0}, Landroid/widget/PopupWindow;->isShowing()Z

    #@1c
    move-result v0

    #@1d
    if-eqz v0, :cond_24

    #@1f
    .line 1401
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mPWMenu:Landroid/widget/PopupWindow;

    #@21
    invoke-virtual {v0}, Landroid/widget/PopupWindow;->dismiss()V

    #@24
    .line 1402
    :cond_24
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->receiverSetIconRecord:Landroid/content/BroadcastReceiver;

    #@26
    invoke-virtual {p0, v0}, Lorg/anothermonitor/ActivityMain;->unregisterReceiver(Landroid/content/BroadcastReceiver;)V

    #@29
    .line 1403
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->receiverDeadProcess:Landroid/content/BroadcastReceiver;

    #@2b
    invoke-virtual {p0, v0}, Lorg/anothermonitor/ActivityMain;->unregisterReceiver(Landroid/content/BroadcastReceiver;)V

    #@2e
    .line 1404
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->receiverFinish:Landroid/content/BroadcastReceiver;

    #@30
    invoke-virtual {p0, v0}, Lorg/anothermonitor/ActivityMain;->unregisterReceiver(Landroid/content/BroadcastReceiver;)V

    #@33
    .line 1405
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mServiceConnection:Landroid/content/ServiceConnection;

    #@35
    invoke-virtual {p0, v0}, Lorg/anothermonitor/ActivityMain;->unbindService(Landroid/content/ServiceConnection;)V

    #@38
    return-void
.end method

.method public onKeyUp(ILandroid/view/KeyEvent;)Z
    .registers 5

    #@0
    const/16 v0, 0x52

    #@2
    if-ne p1, v0, :cond_1e

    #@4
    .line 1452
    invoke-virtual {p2}, Landroid/view/KeyEvent;->getRepeatCount()I

    #@7
    move-result v0

    #@8
    if-nez v0, :cond_1e

    #@a
    .line 1453
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->mPWMenu:Landroid/widget/PopupWindow;

    #@c
    const p2, 0x7f0d0007

    #@f
    invoke-virtual {p1, p2}, Landroid/widget/PopupWindow;->setAnimationStyle(I)V

    #@12
    .line 1454
    iget-object p1, p0, Lorg/anothermonitor/ActivityMain;->mPWMenu:Landroid/widget/PopupWindow;

    #@14
    iget-object p2, p0, Lorg/anothermonitor/ActivityMain;->mLParent:Landroid/widget/LinearLayout;

    #@16
    const/16 v0, 0x51

    #@18
    const/4 v1, 0x0

    #@19
    invoke-virtual {p1, p2, v0, v1, v1}, Landroid/widget/PopupWindow;->showAtLocation(Landroid/view/View;III)V

    #@1c
    const/4 p1, 0x1

    #@1d
    return p1

    #@1e
    .line 1457
    :cond_1e
    invoke-super {p0, p1, p2}, Landroid/app/Activity;->onKeyUp(ILandroid/view/KeyEvent;)Z

    #@21
    move-result p1

    #@22
    return p1
.end method

.method public onPause()V
    .registers 3

    #@0
    .line 1365
    invoke-super {p0}, Landroid/app/Activity;->onPause()V

    #@3
    .line 1366
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mThread:Ljava/lang/Thread;

    #@5
    if-eqz v0, :cond_d

    #@7
    .line 1367
    invoke-virtual {v0}, Ljava/lang/Thread;->interrupt()V

    #@a
    const/4 v0, 0x0

    #@b
    .line 1368
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->mThread:Ljava/lang/Thread;

    #@d
    .line 1370
    :cond_d
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mHandler:Landroid/os/Handler;

    #@f
    iget-object v1, p0, Lorg/anothermonitor/ActivityMain;->drawRunnable:Ljava/lang/Runnable;

    #@11
    invoke-virtual {v0, v1}, Landroid/os/Handler;->removeCallbacks(Ljava/lang/Runnable;)V

    #@14
    return-void
.end method

.method public onRequestPermissionsResult(I[Ljava/lang/String;[I)V
    .registers 5

    #@0
    const/4 p2, 0x1

    #@1
    if-ne p1, p2, :cond_17

    #@3
    const/4 p1, -0x1

    #@4
    const/4 v0, 0x0

    #@5
    .line 1466
    aget p3, p3, v0

    #@7
    if-ne p1, p3, :cond_17

    #@9
    const p1, 0x7f0c006b

    #@c
    .line 1467
    invoke-virtual {p0, p1}, Lorg/anothermonitor/ActivityMain;->getString(I)Ljava/lang/String;

    #@f
    move-result-object p1

    #@10
    invoke-static {p0, p1, p2}, Landroid/widget/Toast;->makeText(Landroid/content/Context;Ljava/lang/CharSequence;I)Landroid/widget/Toast;

    #@13
    move-result-object p1

    #@14
    invoke-virtual {p1}, Landroid/widget/Toast;->show()V

    #@17
    :cond_17
    return-void
.end method

.method public onResume()V
    .registers 3

    #@0
    .line 1354
    invoke-super {p0}, Landroid/app/Activity;->onResume()V

    #@3
    .line 1355
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mHandler:Landroid/os/Handler;

    #@5
    iget-object v1, p0, Lorg/anothermonitor/ActivityMain;->drawRunnable:Ljava/lang/Runnable;

    #@7
    invoke-virtual {v0, v1}, Landroid/os/Handler;->removeCallbacks(Ljava/lang/Runnable;)V

    #@a
    .line 1356
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mHandler:Landroid/os/Handler;

    #@c
    iget-object v1, p0, Lorg/anothermonitor/ActivityMain;->drawRunnable:Ljava/lang/Runnable;

    #@e
    invoke-virtual {v0, v1}, Landroid/os/Handler;->post(Ljava/lang/Runnable;)Z

    #@11
    return-void
.end method

.method public onSaveInstanceState(Landroid/os/Bundle;)V
    .registers 4

    #@0
    .line 1329
    iget v0, p0, Lorg/anothermonitor/ActivityMain;->orientation:I

    #@2
    const-string v1, "orientation"

    #@4
    invoke-virtual {p1, v1, v0}, Landroid/os/Bundle;->putInt(Ljava/lang/String;I)V

    #@7
    .line 1330
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mPWMenu:Landroid/widget/PopupWindow;

    #@9
    invoke-virtual {v0}, Landroid/widget/PopupWindow;->isShowing()Z

    #@c
    move-result v0

    #@d
    const-string v1, "menuShown"

    #@f
    invoke-virtual {p1, v1, v0}, Landroid/os/Bundle;->putBoolean(Ljava/lang/String;Z)V

    #@12
    .line 1331
    iget-boolean v0, p0, Lorg/anothermonitor/ActivityMain;->settingsShown:Z

    #@14
    const-string v1, "settingsShown"

    #@16
    invoke-virtual {p1, v1, v0}, Landroid/os/Bundle;->putBoolean(Ljava/lang/String;Z)V

    #@19
    .line 1332
    iget-boolean v0, p0, Lorg/anothermonitor/ActivityMain;->canvasLocked:Z

    #@1b
    const-string v1, "canvasLocked"

    #@1d
    invoke-virtual {p1, v1, v0}, Landroid/os/Bundle;->putBoolean(Ljava/lang/String;Z)V

    #@20
    return-void
.end method

.method public onStart()V
    .registers 4

    #@0
    .line 1341
    invoke-super {p0}, Landroid/app/Activity;->onStart()V

    #@3
    .line 1342
    new-instance v0, Landroid/content/Intent;

    #@5
    const-class v1, Lorg/anothermonitor/ServiceReader;

    #@7
    invoke-direct {v0, p0, v1}, Landroid/content/Intent;-><init>(Landroid/content/Context;Ljava/lang/Class;)V

    #@a
    iget-object v1, p0, Lorg/anothermonitor/ActivityMain;->mServiceConnection:Landroid/content/ServiceConnection;

    #@c
    const/4 v2, 0x0

    #@d
    invoke-virtual {p0, v0, v1, v2}, Lorg/anothermonitor/ActivityMain;->bindService(Landroid/content/Intent;Landroid/content/ServiceConnection;I)Z

    #@10
    .line 1343
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->receiverSetIconRecord:Landroid/content/BroadcastReceiver;

    #@12
    new-instance v1, Landroid/content/IntentFilter;

    #@14
    const-string v2, "actionSetIconRecord"

    #@16
    invoke-direct {v1, v2}, Landroid/content/IntentFilter;-><init>(Ljava/lang/String;)V

    #@19
    invoke-virtual {p0, v0, v1}, Lorg/anothermonitor/ActivityMain;->registerReceiver(Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;)Landroid/content/Intent;

    #@1c
    .line 1344
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->receiverDeadProcess:Landroid/content/BroadcastReceiver;

    #@1e
    new-instance v1, Landroid/content/IntentFilter;

    #@20
    const-string v2, "actionRemoveProcess"

    #@22
    invoke-direct {v1, v2}, Landroid/content/IntentFilter;-><init>(Ljava/lang/String;)V

    #@25
    invoke-virtual {p0, v0, v1}, Lorg/anothermonitor/ActivityMain;->registerReceiver(Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;)Landroid/content/Intent;

    #@28
    .line 1345
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->receiverFinish:Landroid/content/BroadcastReceiver;

    #@2a
    new-instance v1, Landroid/content/IntentFilter;

    #@2c
    const-string v2, "actionCloseActivity"

    #@2e
    invoke-direct {v1, v2}, Landroid/content/IntentFilter;-><init>(Ljava/lang/String;)V

    #@31
    invoke-virtual {p0, v0, v1}, Lorg/anothermonitor/ActivityMain;->registerReceiver(Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;)Landroid/content/Intent;

    #@34
    return-void
.end method

.method public onStop()V
    .registers 3

    #@0
    .line 1379
    invoke-super {p0}, Landroid/app/Activity;->onStop()V

    #@3
    .line 1380
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mThread:Ljava/lang/Thread;

    #@5
    if-eqz v0, :cond_d

    #@7
    .line 1381
    invoke-virtual {v0}, Ljava/lang/Thread;->interrupt()V

    #@a
    const/4 v0, 0x0

    #@b
    .line 1382
    iput-object v0, p0, Lorg/anothermonitor/ActivityMain;->mThread:Ljava/lang/Thread;

    #@d
    .line 1384
    :cond_d
    iget-object v0, p0, Lorg/anothermonitor/ActivityMain;->mHandler:Landroid/os/Handler;

    #@f
    iget-object v1, p0, Lorg/anothermonitor/ActivityMain;->drawRunnable:Ljava/lang/Runnable;

    #@11
    invoke-virtual {v0, v1}, Landroid/os/Handler;->removeCallbacks(Ljava/lang/Runnable;)V

    #@14
    return-void
.end method
