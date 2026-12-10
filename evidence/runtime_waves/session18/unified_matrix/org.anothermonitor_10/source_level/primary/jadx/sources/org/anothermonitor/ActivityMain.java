            package org.anothermonitor;

            import android.animation.Animator;
            import android.animation.AnimatorListenerAdapter;
            import android.animation.LayoutTransition;
            import android.animation.ValueAnimator;
            import android.app.Activity;
            import android.content.ActivityNotFoundException;
            import android.content.BroadcastReceiver;
            import android.content.ComponentName;
            import android.content.Context;
            import android.content.Intent;
            import android.content.IntentFilter;
            import android.content.ServiceConnection;
            import android.content.SharedPreferences;
            import android.content.pm.PackageManager;
            import android.content.res.Resources;
            import android.graphics.Canvas;
            import android.graphics.SurfaceTexture;
            import android.graphics.drawable.BitmapDrawable;
            import android.graphics.drawable.Drawable;
            import android.net.Uri;
            import android.os.Build;
            import android.os.Bundle;
            import android.os.Handler;
            import android.os.IBinder;
            import android.os.Process;
            import android.util.Log;
            import android.view.KeyCharacterMap;
            import android.view.KeyEvent;
            import android.view.TextureView;
            import android.view.View;
            import android.view.ViewConfiguration;
            import android.view.ViewGroup;
            import android.view.ViewManager;
            import android.view.ViewStub;
            import android.view.ViewTreeObserver;
            import android.widget.Button;
            import android.widget.FrameLayout;
            import android.widget.ImageView;
            import android.widget.LinearLayout;
            import android.widget.PopupWindow;
            import android.widget.SeekBar;
            import android.widget.TextView;
            import android.widget.Toast;
            import android.widget.ToggleButton;
            import androidx.core.app.ActivityCompat;
            import java.io.Serializable;
            import java.text.DecimalFormat;
            import java.util.ArrayList;
            import java.util.Calendar;
            import java.util.List;
            import java.util.Map;
            import java.util.TimeZone;
            
            /* JADX INFO: loaded from: classes.dex */
/* 59 */    public class ActivityMain extends Activity implements ActivityCompat.OnRequestPermissionsResultCallback {
                private boolean cached;
                private boolean canvasLocked;
                private boolean cpuAM;
                private boolean cpuTotal;
                private int graphicMode;
                private int intervalRead;
                private int intervalUpdate;
                private int intervalWidth;
                private Button mBChooseProcess;
                private ToggleButton mBHide;
                private Button mBMemory;
                private Button mBRemoveAll;
                private FrameLayout mCloseSettings;
                private ImageView mLButtonMenu;
                private ImageView mLButtonRecord;
                private LinearLayout mLCPUAM;
                private LinearLayout mLCPUTotal;
                private LinearLayout mLCached;
                private LinearLayout mLFeedback;
                private FrameLayout mLGraphicSurface;
                private LinearLayout mLMemAvailable;
                private LinearLayout mLMemFree;
                private LinearLayout mLMemUsed;
                private LinearLayout mLMenu;
                private LinearLayout mLParent;
                private LinearLayout mLProcessContainer;
                private FrameLayout mLSettings;
                private LinearLayout mLThreshold;
                private LinearLayout mLTopBar;
                private LinearLayout mLWelcome;
                private List<Map<String, Object>> mListSelected;
                private PopupWindow mPWMenu;
                private SharedPreferences mPrefs;
                private SeekBar mSBRead;
                private ServiceReader mSR;
                private TextView mTVCPUAMP;
                private TextView mTVCPUTotalP;
                private TextView mTVCached;
                private TextView mTVCachedP;
                private TextView mTVMemAvailable;
                private TextView mTVMemAvailableP;
                private TextView mTVMemFree;
                private TextView mTVMemFreeP;
                private TextView mTVMemTotal;
                private TextView mTVMemUsed;
                private TextView mTVMemUsedP;
                private TextView mTVMemoryAM;
                private TextView mTVThreshold;
                private TextView mTVThresholdP;
                private Thread mThread;
                private ViewGraphic mVG;
                private boolean memAvailable;
                private boolean memFree;
                private boolean memUsed;
                private int navigationBarHeight;
                private int orientation;
                private boolean orientationChanged;
                private int processesMode;
                private Resources res;
                private float sD;
                private int settingsHeight;
                private boolean settingsShown;
                private int statusBarHeight;
                private Intent tempIntent;
                private boolean threshold;
                private int animDuration = 200;
                private DecimalFormat mFormat = new DecimalFormat("##,###,##0");
                private DecimalFormat mFormatPercent = new DecimalFormat("##0.0");
                private DecimalFormat mFormatTime = new DecimalFormat("0.#");
                private Handler mHandler = new Handler();
                private Handler mHandlerVG = new Handler();
                private Runnable drawRunnable = new Runnable() { // from class: org.anothermonitor.ActivityMain.1
                    @Override // java.lang.Runnable
/* 97 */            public void run() {
/* 61 */                ActivityMain.this.mHandler.postDelayed(this, ActivityMain.this.intervalUpdate);
/* 61 */                if (ActivityMain.this.mSR != null) {
/* 61 */                    ActivityMain.this.mHandlerVG.post(ActivityMain.this.drawRunnableGraphic);
/* 102 */                   ActivityMain activityMain = ActivityMain.this;
/* 61 */                    activityMain.setTextLabelCPU(null, activityMain.mTVCPUTotalP, ActivityMain.this.mSR.getCPUTotalP(), new List[0]);
/* 61 */                    if (ActivityMain.this.processesMode == 0) {
/* 104 */                       ActivityMain activityMain2 = ActivityMain.this;
/* 61 */                        activityMain2.setTextLabelCPU(null, activityMain2.mTVCPUAMP, ActivityMain.this.mSR.getCPUAMP(), new List[0]);
                            } else {
/* 105 */                       ActivityMain activityMain3 = ActivityMain.this;
/* 61 */                        activityMain3.setTextLabelCPU(null, activityMain3.mTVCPUAMP, null, ActivityMain.this.mSR.getMemoryAM());
                            }
/* 107 */                   ActivityMain activityMain4 = ActivityMain.this;
/* 61 */                    activityMain4.setTextLabelMemory(activityMain4.mTVMemUsed, ActivityMain.this.mTVMemUsedP, ActivityMain.this.mSR.getMemUsed());
/* 108 */                   ActivityMain activityMain5 = ActivityMain.this;
/* 61 */                    activityMain5.setTextLabelMemory(activityMain5.mTVMemAvailable, ActivityMain.this.mTVMemAvailableP, ActivityMain.this.mSR.getMemAvailable());
/* 109 */                   ActivityMain activityMain6 = ActivityMain.this;
/* 61 */                    activityMain6.setTextLabelMemory(activityMain6.mTVMemFree, ActivityMain.this.mTVMemFreeP, ActivityMain.this.mSR.getMemFree());
/* 110 */                   ActivityMain activityMain7 = ActivityMain.this;
/* 61 */                    activityMain7.setTextLabelMemory(activityMain7.mTVCached, ActivityMain.this.mTVCachedP, ActivityMain.this.mSR.getCached());
/* 111 */                   ActivityMain activityMain8 = ActivityMain.this;
/* 61 */                    activityMain8.setTextLabelMemory(activityMain8.mTVThreshold, ActivityMain.this.mTVThresholdP, ActivityMain.this.mSR.getThreshold());
/* 61 */                    for (int i = 0; i < ActivityMain.this.mLProcessContainer.getChildCount(); i++) {
/* 61 */                        LinearLayout linearLayout = (LinearLayout) ActivityMain.this.mLProcessContainer.getChildAt(i);
/* 61 */                        ActivityMain.this.setTextLabelCPUProcess(linearLayout);
/* 61 */                        ActivityMain.this.setTextLabelMemoryProcesses(linearLayout);
                            }
                        }
                    }
                };
                private Runnable drawRunnableGraphic = new Runnable() { // from class: org.anothermonitor.ActivityMain.2
                    @Override // java.lang.Runnable
/* 122 */           public void run() {
/* 61 */                ActivityMain.this.mThread = new Thread() { // from class: org.anothermonitor.ActivityMain.2.1
                            @Override // java.lang.Thread, java.lang.Runnable
/* 126 */                   public void run() {
                                Canvas canvasLockCanvas;
/* 61 */                        if (ActivityMain.this.canvasLocked || (canvasLockCanvas = ActivityMain.this.mVG.lockCanvas()) == null) {
                                    return;
                                }
/* 61 */                        ActivityMain.this.canvasLocked = true;
/* 61 */                        ActivityMain.this.mVG.onDrawCustomised(canvasLockCanvas, ActivityMain.this.mThread);
                                try {
/* 61 */                            ActivityMain.this.mVG.unlockCanvasAndPost(canvasLockCanvas);
                                } catch (IllegalStateException e) {
/* 138 */                           Log.w("Activity main: ", e.getMessage());
                                }
/* 61 */                        ActivityMain.this.canvasLocked = false;
                            }
                        };
/* 61 */                ActivityMain.this.mThread.start();
                    }
                };
                private ServiceConnection mServiceConnection = new ServiceConnection() { // from class: org.anothermonitor.ActivityMain.3
                    @Override // android.content.ServiceConnection
/* 169 */           public void onServiceConnected(ComponentName componentName, IBinder iBinder) {
/* 61 */                ActivityMain.this.mSR = ((ServiceReader.ServiceReaderDataBinder) iBinder).getService();
/* 61 */                ActivityMain.this.mVG.setService(ActivityMain.this.mSR);
/* 61 */                ActivityMain.this.mVG.setParameters(ActivityMain.this.cpuTotal, ActivityMain.this.cpuAM, ActivityMain.this.memUsed, ActivityMain.this.memAvailable, ActivityMain.this.memFree, ActivityMain.this.cached, ActivityMain.this.threshold);
/* 61 */                ActivityMain.this.setIconRecording();
/* 61 */                ActivityMain.this.mTVMemTotal.setText(ActivityMain.this.mFormat.format(ActivityMain.this.mSR.getMemTotal()) + "kB");
/* 179 */               ActivityMain activityMain = ActivityMain.this;
/* 61 */                activityMain.switchParameter(activityMain.cpuTotal, ActivityMain.this.mLCPUTotal);
/* 180 */               ActivityMain activityMain2 = ActivityMain.this;
/* 61 */                activityMain2.switchParameter(activityMain2.cpuAM, ActivityMain.this.mLCPUAM);
/* 182 */               ActivityMain activityMain3 = ActivityMain.this;
/* 61 */                activityMain3.switchParameter(activityMain3.memUsed, ActivityMain.this.mLMemUsed);
/* 183 */               ActivityMain activityMain4 = ActivityMain.this;
/* 61 */                activityMain4.switchParameter(activityMain4.memAvailable, ActivityMain.this.mLMemAvailable);
/* 184 */               ActivityMain activityMain5 = ActivityMain.this;
/* 61 */                activityMain5.switchParameter(activityMain5.memFree, ActivityMain.this.mLMemFree);
/* 185 */               ActivityMain activityMain6 = ActivityMain.this;
/* 61 */                activityMain6.switchParameter(activityMain6.cached, ActivityMain.this.mLCached);
/* 186 */               ActivityMain activityMain7 = ActivityMain.this;
/* 61 */                activityMain7.switchParameter(activityMain7.threshold, ActivityMain.this.mLThreshold);
/* 61 */                ActivityMain.this.mHandler.removeCallbacks(ActivityMain.this.drawRunnable);
/* 61 */                ActivityMain.this.mHandler.post(ActivityMain.this.drawRunnable);
/* 61 */                if (ActivityMain.this.tempIntent != null) {
/* 61 */                    ActivityMain.this.tempIntent.putExtra("screenRotated", true);
/* 195 */                   ActivityMain activityMain8 = ActivityMain.this;
/* 61 */                    activityMain8.onActivityResult(1, 1, activityMain8.tempIntent);
/* 61 */                    ActivityMain.this.tempIntent = null;
                        } else {
/* 197 */                   ActivityMain.this.onActivityResult(1, 1, null);
                        }
/* 199 */               if (Build.VERSION.SDK_INT >= 16) {
/* 61 */                    ActivityMain.this.mLProcessContainer.getViewTreeObserver().addOnGlobalLayoutListener(new ViewTreeObserver.OnGlobalLayoutListener() { // from class: org.anothermonitor.ActivityMain.3.1
                                @Override // android.view.ViewTreeObserver.OnGlobalLayoutListener
/* 203 */                       public void onGlobalLayout() {
/* 61 */                            ActivityMain.this.mLProcessContainer.getViewTreeObserver().removeGlobalOnLayoutListener(this);
/* 205 */                           LayoutTransition layoutTransition = new LayoutTransition();
/* 206 */                           layoutTransition.enableTransitionType(2);
/* 207 */                           layoutTransition.enableTransitionType(3);
/* 208 */                           layoutTransition.enableTransitionType(4);
/* 61 */                            ActivityMain.this.mLProcessContainer.setLayoutTransition(layoutTransition);
/* 210 */                           LayoutTransition layoutTransition2 = new LayoutTransition();
/* 211 */                           layoutTransition2.enableTransitionType(4);
/* 212 */                           layoutTransition2.setStartDelay(4, 300L);
/* 61 */                            ((LinearLayout) ActivityMain.this.mLProcessContainer.getParent()).setLayoutTransition(layoutTransition2);
                                }
                            });
                        }
                    }

                    @Override // android.content.ServiceConnection
/* 220 */           public void onServiceDisconnected(ComponentName componentName) {
/* 61 */                ActivityMain.this.mSR = null;
                    }
                };
                private BroadcastReceiver receiverSetIconRecord = new BroadcastReceiver() { // from class: org.anothermonitor.ActivityMain.4
                    @Override // android.content.BroadcastReceiver
/* 227 */           public void onReceive(Context context, Intent intent) {
/* 61 */                ActivityMain.this.setIconRecording();
                    }
                };
                private BroadcastReceiver receiverDeadProcess = new BroadcastReceiver() { // from class: org.anothermonitor.ActivityMain.5
                    @Override // android.content.BroadcastReceiver
/* 233 */           public void onReceive(Context context, Intent intent) {
/* 61 */                ActivityMain.this.switchParameterForProcess((Map) intent.getSerializableExtra("process"));
                    }
                };
                private BroadcastReceiver receiverFinish = new BroadcastReceiver() { // from class: org.anothermonitor.ActivityMain.6
                    @Override // android.content.BroadcastReceiver
/* 239 */           public void onReceive(Context context, Intent intent) {
/* 240 */               ActivityMain.this.finish();
                    }
                };

                /* JADX WARN: Code duplicated, block: B:103:0x076d  */
                /* JADX WARN: Code duplicated, block: B:105:0x0781  */
                /* JADX WARN: Code duplicated, block: B:109:0x07a6  */
                /* JADX WARN: Code duplicated, block: B:111:0x07b4  */
                /* JADX WARN: Code duplicated, block: B:112:0x07b7  */
                /* JADX WARN: Code duplicated, block: B:115:0x0805  */
                /* JADX WARN: Code duplicated, block: B:116:0x0807  */
                /* JADX WARN: Code duplicated, block: B:119:? A[RETURN, SYNTHETIC] */
                /* JADX WARN: Code duplicated, block: B:120:? A[RETURN, SYNTHETIC] */
                /* JADX WARN: Code duplicated, block: B:121:? A[RETURN, SYNTHETIC] */
                /* JADX WARN: Code duplicated, block: B:40:0x05b6  */
                /* JADX WARN: Code duplicated, block: B:59:0x0600 A[DONT_INVERT] */
                /* JADX WARN: Code duplicated, block: B:60:0x0602  */
                /* JADX WARN: Code duplicated, block: B:62:0x0605  */
                /* JADX WARN: Code duplicated, block: B:64:0x0609  */
                /* JADX WARN: Code duplicated, block: B:65:0x060b  */
                /* JADX WARN: Code duplicated, block: B:66:0x060d  */
                /* JADX WARN: Code duplicated, block: B:77:0x065e  */
                /* JADX WARN: Code duplicated, block: B:78:0x0662  */
                /* JADX WARN: Code duplicated, block: B:81:0x0687  */
                /* JADX WARN: Code duplicated, block: B:84:0x069d  */
                /* JADX WARN: Code duplicated, block: B:87:0x06b8  */
                /* JADX WARN: Code duplicated, block: B:89:0x06de  */
                /* JADX WARN: Code duplicated, block: B:91:0x06ec  */
                /* JADX WARN: Code duplicated, block: B:92:0x06ef  */
                /* JADX WARN: Code duplicated, block: B:95:0x071b  */
                @Override // android.app.Activity
/* 251 */       public void onCreate(Bundle bundle) {
                    int i;
                    int i2;
                    int i3;
                    long timeInMillis;
                    boolean z;
                    ViewStub viewStub;
                    int i4;
                    int i5;
                    int i6;
                    ViewStub viewStub2;
                    int i7;
                    int i8;
                    int i9;
/* 252 */           super.onCreate(bundle);
/* 253 */           startService(new Intent(this, (Class<?>) ServiceReader.class));
/* 254 */           setContentView(R.layout.activity_main);
                    this.mPrefs = getSharedPreferences(getString(R.string.app_name) + "Prefs", 0);
/* 257 */           this.intervalRead = this.mPrefs.getInt("intervalRead", 1000);
/* 258 */           this.intervalUpdate = this.mPrefs.getInt("intervalUpdate", 1000);
/* 259 */           this.intervalWidth = this.mPrefs.getInt("intervalWidth", 1);
/* 261 */           this.cpuTotal = this.mPrefs.getBoolean("cpuTotalD", true);
/* 262 */           this.cpuAM = this.mPrefs.getBoolean("cpuAMD", true);
/* 264 */           this.memUsed = this.mPrefs.getBoolean("memUsedD", true);
/* 265 */           this.memAvailable = this.mPrefs.getBoolean("memAvailableD", true);
/* 266 */           this.memFree = this.mPrefs.getBoolean("memFreeD", false);
/* 267 */           this.cached = this.mPrefs.getBoolean("cachedD", false);
/* 268 */           this.threshold = this.mPrefs.getBoolean("thresholdD", true);
/* 270 */           this.res = getResources();
/* 271 */           this.sD = this.res.getDisplayMetrics().density;
/* 274 */           this.sD = this.res.getDisplayMetrics().density;
/* 275 */           this.orientation = this.res.getConfiguration().orientation;
/* 276 */           Resources resources = this.res;
                    this.statusBarHeight = resources.getDimensionPixelSize(resources.getIdentifier("status_bar_height", "dimen", "android"));
/* 278 */           final SeekBar seekBar = (SeekBar) findViewById(R.id.SBIntervalWidth);
/* 279 */           if (bundle != null && !bundle.isEmpty() && bundle.getInt("orientation") != this.orientation) {
/* 280 */               this.orientationChanged = true;
                    }
/* 283 */           this.mVG = (ViewGraphic) findViewById(R.id.ANGraphic);
/* 285 */           this.graphicMode = this.mPrefs.getInt("graphicMode", 0);
/* 286 */           this.mVG.setGraphicMode(this.graphicMode);
/* 287 */           this.mBHide = (ToggleButton) findViewById(R.id.BHideMemory);
/* 288 */           this.mBHide.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.7
                        @Override // android.view.View.OnClickListener
/* 290 */               public void onClick(View view) {
/* 291 */                   ActivityMain activityMain = ActivityMain.this;
/* 61 */                    activityMain.graphicMode = activityMain.graphicMode == 0 ? 1 : 0;
/* 61 */                    ActivityMain.this.mPrefs.edit().putInt("graphicMode", ActivityMain.this.graphicMode).apply();
/* 61 */                    ActivityMain.this.mVG.setGraphicMode(ActivityMain.this.graphicMode);
/* 61 */                    ActivityMain.this.mBHide.setChecked(ActivityMain.this.graphicMode != 0);
/* 61 */                    ActivityMain.this.mHandlerVG.post(ActivityMain.this.drawRunnableGraphic);
                        }
                    });
/* 298 */           this.mBHide.setChecked(this.graphicMode != 0);
/* 300 */           this.processesMode = this.mPrefs.getInt("processesMode", 0);
/* 301 */           this.mVG.setProcessesMode(this.processesMode);
/* 302 */           this.mBMemory = (Button) findViewById(R.id.BMemory);
/* 303 */           this.mBMemory.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.8
                        @Override // android.view.View.OnClickListener
/* 305 */               public void onClick(View view) {
                            ActivityMain activityMain;
                            int i10;
/* 306 */                   ActivityMain activityMain2 = ActivityMain.this;
/* 61 */                    activityMain2.processesMode = activityMain2.processesMode == 0 ? 1 : 0;
/* 61 */                    ActivityMain.this.mPrefs.edit().putInt("processesMode", ActivityMain.this.processesMode).apply();
/* 61 */                    Button button = ActivityMain.this.mBMemory;
/* 61 */                    if (ActivityMain.this.processesMode == 0) {
                                activityMain = ActivityMain.this;
                                i10 = R.string.w_main_memory;
                            } else {
                                activityMain = ActivityMain.this;
                                i10 = R.string.p_cpuusage;
                            }
                            button.setText(activityMain.getString(i10));
/* 61 */                    ActivityMain.this.mVG.setProcessesMode(ActivityMain.this.processesMode);
/* 61 */                    ActivityMain.this.mHandlerVG.post(ActivityMain.this.drawRunnableGraphic);
/* 61 */                    ActivityMain.this.mHandler.removeCallbacks(ActivityMain.this.drawRunnable);
/* 61 */                    ActivityMain.this.mHandler.post(ActivityMain.this.drawRunnable);
                        }
                    });
/* 315 */           this.mBMemory.setText(getString(this.processesMode == 0 ? R.string.w_main_memory : R.string.p_cpuusage));
/* 318 */           this.mLTopBar = (LinearLayout) findViewById(R.id.LTopBar);
/* 319 */           this.mLGraphicSurface = (FrameLayout) findViewById(R.id.LGraphicButton);
/* 321 */           if (Build.VERSION.SDK_INT >= 19) {
/* 322 */               getWindow().getDecorView().setSystemUiVisibility(1024);
/* 324 */               float f = this.res.getConfiguration().smallestScreenWidthDp;
/* 326 */               if (!ViewConfiguration.get(this).hasPermanentMenuKey() && !KeyCharacterMap.deviceHasKey(3) && (this.res.getConfiguration().orientation == 1 || f > 560.0f)) {
/* 328 */                   getWindow().getDecorView().setSystemUiVisibility(512);
/* 329 */                   Resources resources2 = this.res;
                            this.navigationBarHeight = resources2.getDimensionPixelSize(resources2.getIdentifier("navigation_bar_height", "dimen", "android"));
/* 330 */                   if (this.navigationBarHeight == 0) {
/* 331 */                       this.navigationBarHeight = (int) (this.sD * 48.0f);
                            }
/* 333 */                   FrameLayout frameLayout = (FrameLayout) findViewById(R.id.LNavigationBar);
/* 334 */                   frameLayout.setVisibility(0);
/* 335 */                   ((FrameLayout.LayoutParams) frameLayout.getLayoutParams()).height = this.navigationBarHeight;
/* 336 */                   ((FrameLayout.LayoutParams) this.mVG.getLayoutParams()).setMargins(0, 0, 0, this.navigationBarHeight);
/* 337 */                   ((FrameLayout.LayoutParams) this.mLGraphicSurface.getLayoutParams()).setMargins(0, 0, 0, this.navigationBarHeight);
/* 343 */                   seekBar.setPadding(seekBar.getPaddingLeft(), seekBar.getPaddingTop(), seekBar.getPaddingRight(), seekBar.getPaddingBottom() + this.navigationBarHeight);
                        }
/* 350 */               this.mLTopBar.setPadding(this.mLTopBar.getPaddingLeft(), this.mLTopBar.getPaddingTop() + this.statusBarHeight, this.mLTopBar.getPaddingRight(), this.mLTopBar.getPaddingBottom());
                    }
/* 353 */           this.mLParent = (LinearLayout) findViewById(R.id.LParent);
/* 355 */           this.mLButtonMenu = (ImageView) findViewById(R.id.LButtonMenu);
/* 358 */           this.mLButtonMenu.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.9
                        @Override // android.view.View.OnClickListener
/* 360 */               public void onClick(View view) {
/* 61 */                    ActivityMain.this.mPWMenu.setAnimationStyle(R.style.Animations_PopDownMenu);
/* 362 */                   if (Build.VERSION.SDK_INT < 19) {
/* 61 */                        ActivityMain.this.mPWMenu.showAtLocation(ActivityMain.this.mLTopBar, 53, 0, ActivityMain.this.mLTopBar.getHeight() + ActivityMain.this.statusBarHeight);
                            } else {
/* 61 */                        ActivityMain.this.mPWMenu.showAtLocation(ActivityMain.this.mLTopBar, 53, 0, ActivityMain.this.mLTopBar.getHeight());
                            }
                        }
                    });
/* 378 */           this.mLButtonRecord = (ImageView) findViewById(R.id.LButtonRecord);
/* 379 */           this.mLButtonRecord.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.10
                        @Override // android.view.View.OnClickListener
/* 381 */               public void onClick(View view) {
/* 61 */                    if (ActivityMain.this.mSR.isRecording()) {
/* 61 */                        ActivityMain.this.mSR.stopRecord();
                            } else {
/* 61 */                        ActivityMain.this.mSR.startRecord();
                            }
/* 61 */                    ActivityMain.this.mHandlerVG.post(ActivityMain.this.drawRunnableGraphic);
                        }
                    });
/* 388 */           this.mLButtonRecord.setOnLongClickListener(new View.OnLongClickListener() { // from class: org.anothermonitor.ActivityMain.11
                        @Override // android.view.View.OnLongClickListener
/* 391 */               public boolean onLongClick(View view) {
/* 61 */                    int i10 = ActivityMain.this.mSR.isRecording() ? R.string.menu_record_stop_description : R.string.menu_record_description;
/* 394 */                   ActivityMain activityMain = ActivityMain.this;
                            Toast.makeText(activityMain, activityMain.getString(i10), 0).show();
                            return true;
                        }
                    });
/* 399 */           this.mLMenu = (LinearLayout) getLayoutInflater().inflate(R.layout.layer_menu, (ViewGroup) null);
/* 400 */           this.mLMenu.setFocusableInTouchMode(true);
/* 402 */           this.mPWMenu = new PopupWindow((View) this.mLMenu, (int) (this.sD * 260.0f), -2, true);
/* 403 */           this.mPWMenu.setAnimationStyle(R.style.Animations_PopDownMenu);
/* 404 */           this.mPWMenu.setBackgroundDrawable(new BitmapDrawable());
/* 405 */           this.mPWMenu.getContentView().setOnKeyListener(new View.OnKeyListener() { // from class: org.anothermonitor.ActivityMain.12
                        @Override // android.view.View.OnKeyListener
/* 407 */               public boolean onKey(View view, int i10, KeyEvent keyEvent) {
/* 408 */                   if (i10 != 82 || keyEvent.getRepeatCount() != 0 || keyEvent.getAction() != 1) {
                                return false;
                            }
/* 61 */                    ActivityMain.this.mPWMenu.dismiss();
                            return true;
                        }
                    });
/* 416 */           this.mLMenu.findViewById(R.id.LHelp).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.13
                        @Override // android.view.View.OnClickListener
/* 418 */               public void onClick(View view) {
/* 61 */                    ActivityMain.this.mPWMenu.dismiss();
/* 420 */                   ActivityMain activityMain = ActivityMain.this;
                            activityMain.startActivity(new Intent(activityMain, (Class<?>) ActivityHelp.class));
                        }
                    });
/* 424 */           this.mLMenu.findViewById(R.id.LAbout).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.14
                        @Override // android.view.View.OnClickListener
/* 426 */               public void onClick(View view) {
/* 61 */                    ActivityMain.this.mPWMenu.dismiss();
/* 428 */                   ActivityMain activityMain = ActivityMain.this;
                            activityMain.startActivity(new Intent(activityMain, (Class<?>) ActivityAbout.class));
                        }
                    });
/* 432 */           this.mLMenu.findViewById(R.id.LClose).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.15
                        @Override // android.view.View.OnClickListener
/* 434 */               public void onClick(View view) {
/* 61 */                    ActivityMain.this.mSR.stopSelf();
/* 436 */                   ActivityMain.this.finish();
                        }
                    });
/* 440 */           this.mLProcessContainer = (LinearLayout) findViewById(R.id.LProcessContainer);
/* 442 */           this.mLCPUTotal = (LinearLayout) findViewById(R.id.LCPUTotal);
/* 443 */           this.mLCPUTotal.setTag("cpuTotalD");
/* 444 */           this.mLCPUTotal.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.16
                        @Override // android.view.View.OnClickListener
/* 446 */               public void onClick(View view) {
/* 447 */                   ActivityMain activityMain = ActivityMain.this;
/* 61 */                    activityMain.switchParameter(activityMain.cpuTotal = !activityMain.cpuTotal, ActivityMain.this.mLCPUTotal);
                        }
                    });
/* 450 */           this.mLCPUAM = (LinearLayout) findViewById(R.id.LCPUAM);
/* 451 */           this.mLCPUAM.setTag("cpuAMD");
/* 452 */           this.mLCPUAM.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.17
                        @Override // android.view.View.OnClickListener
/* 454 */               public void onClick(View view) {
/* 455 */                   ActivityMain activityMain = ActivityMain.this;
/* 61 */                    activityMain.switchParameter(activityMain.cpuAM = !activityMain.cpuAM, ActivityMain.this.mLCPUAM);
                        }
                    });
                    int i10 = 2;
/* 458 */           ((TextView) ((LinearLayout) this.mLCPUAM.getChildAt(2)).getChildAt(1)).setText("Pid: " + Process.myPid());
/* 460 */           this.mLMemUsed = (LinearLayout) findViewById(R.id.LMemUsed);
/* 461 */           this.mLMemUsed.setTag("memUsedD");
/* 462 */           this.mLMemUsed.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.18
                        @Override // android.view.View.OnClickListener
/* 464 */               public void onClick(View view) {
/* 465 */                   ActivityMain activityMain = ActivityMain.this;
/* 61 */                    activityMain.switchParameter(activityMain.memUsed = !activityMain.memUsed, ActivityMain.this.mLMemUsed);
                        }
                    });
/* 468 */           this.mLMemAvailable = (LinearLayout) findViewById(R.id.LMemAvailable);
/* 469 */           this.mLMemAvailable.setTag("memAvailableD");
/* 470 */           this.mLMemAvailable.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.19
                        @Override // android.view.View.OnClickListener
/* 472 */               public void onClick(View view) {
/* 473 */                   ActivityMain activityMain = ActivityMain.this;
/* 61 */                    activityMain.switchParameter(activityMain.memAvailable = !activityMain.memAvailable, ActivityMain.this.mLMemAvailable);
                        }
                    });
/* 476 */           this.mLMemFree = (LinearLayout) findViewById(R.id.LMemFree);
/* 477 */           this.mLMemFree.setTag("memFreeD");
/* 478 */           this.mLMemFree.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.20
                        @Override // android.view.View.OnClickListener
/* 480 */               public void onClick(View view) {
/* 481 */                   ActivityMain activityMain = ActivityMain.this;
/* 61 */                    activityMain.switchParameter(activityMain.memFree = !activityMain.memFree, ActivityMain.this.mLMemFree);
                        }
                    });
/* 484 */           this.mLCached = (LinearLayout) findViewById(R.id.LCached);
/* 485 */           this.mLCached.setTag("cachedD");
/* 486 */           this.mLCached.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.21
                        @Override // android.view.View.OnClickListener
/* 488 */               public void onClick(View view) {
/* 489 */                   ActivityMain activityMain = ActivityMain.this;
/* 61 */                    activityMain.switchParameter(activityMain.cached = !activityMain.cached, ActivityMain.this.mLCached);
                        }
                    });
/* 492 */           this.mLThreshold = (LinearLayout) findViewById(R.id.LThreshold);
/* 493 */           this.mLThreshold.setTag("thresholdD");
/* 494 */           this.mLThreshold.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.22
                        @Override // android.view.View.OnClickListener
/* 496 */               public void onClick(View view) {
/* 497 */                   ActivityMain activityMain = ActivityMain.this;
/* 61 */                    activityMain.switchParameter(activityMain.threshold = !activityMain.threshold, ActivityMain.this.mLThreshold);
                        }
                    });
/* 501 */           this.mTVCPUTotalP = (TextView) findViewById(R.id.TVCPUTotalP);
/* 502 */           this.mTVCPUAMP = (TextView) findViewById(R.id.TVCPUAMP);
/* 503 */           this.mTVMemoryAM = (TextView) findViewById(R.id.TVMemoryAM);
/* 504 */           this.mTVMemTotal = (TextView) findViewById(R.id.TVMemTotal);
/* 505 */           this.mTVMemUsed = (TextView) findViewById(R.id.TVMemUsed);
/* 506 */           this.mTVMemUsedP = (TextView) findViewById(R.id.TVMemUsedP);
/* 507 */           this.mTVMemAvailable = (TextView) findViewById(R.id.TVMemAvailable);
/* 508 */           this.mTVMemAvailableP = (TextView) findViewById(R.id.TVMemAvailableP);
/* 509 */           this.mTVMemFree = (TextView) findViewById(R.id.TVMemFree);
/* 510 */           this.mTVMemFreeP = (TextView) findViewById(R.id.TVMemFreeP);
/* 511 */           this.mTVCached = (TextView) findViewById(R.id.TVCached);
/* 512 */           this.mTVCachedP = (TextView) findViewById(R.id.TVCachedP);
/* 513 */           this.mTVThreshold = (TextView) findViewById(R.id.TVThreshold);
/* 514 */           this.mTVThresholdP = (TextView) findViewById(R.id.TVThresholdP);
/* 518 */           this.mLSettings = (FrameLayout) findViewById(R.id.LSettings);
/* 519 */           this.mLSettings.getViewTreeObserver().addOnGlobalLayoutListener(new ViewTreeObserver.OnGlobalLayoutListener() { // from class: org.anothermonitor.ActivityMain.23
                        @Override // android.view.ViewTreeObserver.OnGlobalLayoutListener
/* 521 */               public void onGlobalLayout() {
/* 61 */                    ActivityMain.this.mLSettings.getViewTreeObserver().removeGlobalOnLayoutListener(this);
/* 523 */                   ActivityMain activityMain = ActivityMain.this;
/* 61 */                    activityMain.settingsHeight = activityMain.mLSettings.getHeight();
/* 61 */                    ActivityMain.this.mLSettings.getLayoutParams().height = 0;
                        }
                    });
/* 529 */           this.mLGraphicSurface.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.24
                        @Override // android.view.View.OnClickListener
/* 531 */               public void onClick(View view) {
/* 61 */                    ActivityMain.this.showSettings();
                        }
                    });
/* 535 */           this.mLGraphicSurface.setOnLongClickListener(new View.OnLongClickListener() { // from class: org.anothermonitor.ActivityMain.25
                        @Override // android.view.View.OnLongClickListener
/* 537 */               public boolean onLongClick(View view) {
/* 538 */                   ActivityMain activityMain = ActivityMain.this;
                            Toast.makeText(activityMain, activityMain.getString(R.string.menu_settings_description), 0).show();
                            return true;
                        }
                    });
/* 543 */           this.mVG.setOpaque(false);
/* 548 */           this.mVG.setSurfaceTextureListener(new TextureView.SurfaceTextureListener() { // from class: org.anothermonitor.ActivityMain.26
                        @Override // android.view.TextureView.SurfaceTextureListener
                        public void onSurfaceTextureAvailable(SurfaceTexture surfaceTexture, int i11, int i12) {
                        }

                        @Override // android.view.TextureView.SurfaceTextureListener
                        public boolean onSurfaceTextureDestroyed(SurfaceTexture surfaceTexture) {
                            return true;
                        }

                        @Override // android.view.TextureView.SurfaceTextureListener
                        public void onSurfaceTextureSizeChanged(SurfaceTexture surfaceTexture, int i11, int i12) {
                        }

                        @Override // android.view.TextureView.SurfaceTextureListener
                        public void onSurfaceTextureUpdated(SurfaceTexture surfaceTexture) {
                        }
                    });
/* 586 */           this.mVG.getViewTreeObserver().addOnGlobalLayoutListener(new ViewTreeObserver.OnGlobalLayoutListener() { // from class: org.anothermonitor.ActivityMain.27
                        @Override // android.view.ViewTreeObserver.OnGlobalLayoutListener
/* 588 */               public void onGlobalLayout() {
/* 61 */                    ActivityMain.this.mVG.getViewTreeObserver().removeGlobalOnLayoutListener(this);
/* 61 */                    FrameLayout.LayoutParams layoutParams = (FrameLayout.LayoutParams) ActivityMain.this.mLGraphicSurface.getLayoutParams();
/* 61 */                    double width = ActivityMain.this.mVG.getWidth();
                            Double.isNaN(width);
/* 61 */                    double height = ActivityMain.this.mVG.getHeight();
                            Double.isNaN(height);
/* 61 */                    double width2 = ActivityMain.this.mVG.getWidth();
                            Double.isNaN(width2);
/* 61 */                    double height2 = ActivityMain.this.mVG.getHeight();
                            Double.isNaN(height2);
/* 61 */                    layoutParams.setMargins((int) (width * 0.14d), (int) (height * 0.1d), (int) (width2 * 0.06d), ((int) (height2 * 0.12d)) + ActivityMain.this.navigationBarHeight);
                        }
                    });
/* 599 */           this.mBChooseProcess = (Button) findViewById(R.id.BChooseProcess);
/* 600 */           this.mBChooseProcess.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.28
                        @Override // android.view.View.OnClickListener
/* 602 */               public void onClick(View view) {
/* 603 */                   Intent intent = new Intent(ActivityMain.this, (Class<?>) ActivityProcesses.class);
/* 61 */                    intent.putExtra("listSelected", (Serializable) ActivityMain.this.mListSelected);
/* 605 */                   ActivityMain.this.startActivityForResult(intent, 1);
                        }
                    });
/* 608 */           this.mBRemoveAll = (Button) findViewById(R.id.BRemoveAll);
/* 609 */           this.mBRemoveAll.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.29
                        @Override // android.view.View.OnClickListener
/* 611 */               public void onClick(View view) {
/* 61 */                    ActivityMain.this.mListSelected.clear();
/* 61 */                    ActivityMain.this.mLProcessContainer.removeAllViews();
/* 61 */                    ActivityMain.this.mHandlerVG.post(ActivityMain.this.drawRunnableGraphic);
/* 61 */                    ActivityMain.this.mBRemoveAll.animate().setDuration(300L).alpha(0.0f).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.29.1
                                @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 617 */                       public void onAnimationEnd(Animator animator) {
/* 61 */                            ActivityMain.this.mBRemoveAll.setVisibility(8);
                                }
                            });
                        }
                    });
/* 624 */           final TextView textView = (TextView) findViewById(R.id.TVIntervalRead);
                    textView.setText(getString(R.string.interval_read) + " " + this.mFormatTime.format(this.intervalRead / 1000.0f) + " s");
/* 626 */           final TextView textView2 = (TextView) findViewById(R.id.TVIntervalUpdate);
                    textView2.setText(getString(R.string.interval_update) + " " + this.mFormatTime.format((double) (((float) this.intervalUpdate) / 1000.0f)) + " s");
/* 628 */           final TextView textView3 = (TextView) findViewById(R.id.TVIntervalWidth);
                    textView3.setText(getString(R.string.interval_width) + " " + this.intervalWidth + " dp");
/* 631 */           this.mSBRead = (SeekBar) findViewById(R.id.SBIntervalRead);
/* 633 */           int i11 = this.intervalRead;
                    int i12 = 500;
                    if (i11 == 500) {
                        i = 0;
                    } else if (i11 == 1000) {
                        i = 1;
                    } else if (i11 == 2000) {
                        i = 2;
                    } else if (i11 != 4000) {
                        i = 0;
                    } else {
                        i = 4;
                    }
/* 639 */           this.mSBRead.setProgress(i);
/* 640 */           this.mSBRead.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() { // from class: org.anothermonitor.ActivityMain.30
                        @Override // android.widget.SeekBar.OnSeekBarChangeListener
                        public void onStartTrackingTouch(SeekBar seekBar2) {
                        }

                        @Override // android.widget.SeekBar.OnSeekBarChangeListener
                        public void onStopTrackingTouch(SeekBar seekBar2) {
                        }

                        @Override // android.widget.SeekBar.OnSeekBarChangeListener
/* 652 */               public void onProgressChanged(SeekBar seekBar2, int i13, boolean z2) {
                            int i14;
/* 653 */                   seekBar2.performHapticFeedback(1);
/* 61 */                    int progress = ActivityMain.this.mSBRead.getProgress();
                            if (progress == 0) {
                                i14 = 500;
                            } else if (progress == 1) {
                                i14 = 1000;
                            } else if (progress != 2) {
                                i14 = progress != 3 ? 0 : 4000;
                            } else {
                                i14 = 2000;
                            }
/* 661 */                   textView.setText(ActivityMain.this.getString(R.string.interval_read) + " " + ActivityMain.this.mFormatTime.format(i14 / 1000.0f) + " s");
                        }
                    });
/* 665 */           final SeekBar seekBar2 = (SeekBar) findViewById(R.id.SBIntervalUpdate);
/* 667 */           int i13 = this.intervalUpdate;
                    if (i13 != 500) {
                        if (i13 == 1000) {
                            i2 = 1;
                        } else if (i13 == 2000) {
                            i2 = 2;
                        } else if (i13 == 4000) {
                            i2 = 3;
                        }
/* 673 */               seekBar2.setProgress(i2);
/* 674 */               seekBar2.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() { // from class: org.anothermonitor.ActivityMain.31
                            @Override // android.widget.SeekBar.OnSeekBarChangeListener
                            public void onStartTrackingTouch(SeekBar seekBar3) {
                            }

                            @Override // android.widget.SeekBar.OnSeekBarChangeListener
                            public void onStopTrackingTouch(SeekBar seekBar3) {
                            }

                            @Override // android.widget.SeekBar.OnSeekBarChangeListener
/* 684 */                   public void onProgressChanged(SeekBar seekBar3, int i14, boolean z2) {
                                int i15;
/* 685 */                       seekBar3.performHapticFeedback(1);
/* 687 */                       int progress = seekBar2.getProgress();
                                if (progress == 0) {
                                    i15 = 500;
                                } else if (progress == 1) {
                                    i15 = 1000;
                                } else if (progress != 2) {
                                    i15 = progress != 3 ? 0 : 4000;
                                } else {
                                    i15 = 2000;
                                }
/* 693 */                       textView2.setText(ActivityMain.this.getString(R.string.interval_update) + " " + ActivityMain.this.mFormatTime.format(i15 / 1000.0f) + " s");
                            }
                        });
/* 698 */               i3 = this.intervalWidth;
                        if (i3 == 1) {
                            i10 = 0;
                        } else if (i3 != 2) {
                            i10 = 1;
                        } else if (i3 != 5) {
                            if (i3 != 10) {
                                i10 = 0;
                            } else {
                                i10 = 4;
                            }
                        }
/* 704 */               seekBar.setProgress(i10);
/* 705 */               seekBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() { // from class: org.anothermonitor.ActivityMain.32
                            @Override // android.widget.SeekBar.OnSeekBarChangeListener
                            public void onStartTrackingTouch(SeekBar seekBar3) {
                            }

                            @Override // android.widget.SeekBar.OnSeekBarChangeListener
                            public void onStopTrackingTouch(SeekBar seekBar3) {
                            }

                            @Override // android.widget.SeekBar.OnSeekBarChangeListener
/* 715 */                   public void onProgressChanged(SeekBar seekBar3, int i14, boolean z2) {
                                int i15 = 1;
/* 716 */                       seekBar3.performHapticFeedback(1);
/* 718 */                       int progress = seekBar.getProgress();
                                if (progress != 0) {
                                    if (progress == 1) {
                                        i15 = 2;
                                    } else if (progress != 2) {
                                        i15 = progress != 3 ? 0 : 10;
                                    } else {
                                        i15 = 5;
                                    }
                                }
/* 724 */                       textView3.setText(ActivityMain.this.getString(R.string.interval_width) + " " + i15 + " dp");
                            }
                        });
/* 728 */               this.mCloseSettings = (FrameLayout) findViewById(R.id.LOK);
/* 729 */               this.mCloseSettings.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.33
                            @Override // android.view.View.OnClickListener
/* 731 */                   public void onClick(View view) {
                                int i14;
                                int i15;
                                int i16;
/* 61 */                        ActivityMain.this.hideSettings();
/* 61 */                        int progress = ActivityMain.this.mSBRead.getProgress();
                                int i17 = 0;
                                if (progress == 0) {
                                    i14 = 500;
                                } else if (progress == 1) {
                                    i14 = 1000;
                                } else if (progress != 2) {
                                    i14 = progress != 3 ? 0 : 4000;
                                } else {
                                    i14 = 2000;
                                }
/* 743 */                       int progress2 = seekBar2.getProgress();
                                if (progress2 == 0) {
                                    i15 = 500;
                                } else if (progress2 == 1) {
                                    i15 = 1000;
                                } else if (progress2 != 2) {
                                    i15 = progress2 != 3 ? 0 : 4000;
                                } else {
                                    i15 = 2000;
                                }
/* 750 */                       int progress3 = seekBar.getProgress();
                                if (progress3 == 0) {
                                    i16 = 1;
                                } else if (progress3 == 1) {
                                    i16 = 2;
                                } else if (progress3 != 2) {
                                    i16 = progress3 != 3 ? 0 : 10;
                                } else {
                                    i16 = 5;
                                }
                                if (i14 > i15) {
                                    if (i14 != 500) {
                                        if (i14 == 1000) {
                                            i17 = 1;
                                        } else if (i14 == 2000) {
                                            i17 = 2;
                                        } else if (i14 == 4000) {
                                            i17 = 3;
                                        }
                                    }
/* 766 */                           seekBar2.setProgress(i17);
                                    i15 = i14;
                                }
/* 61 */                        if (ActivityMain.this.intervalRead != i14) {
/* 61 */                            ActivityMain.this.mSR.getCPUTotalP().clear();
/* 61 */                            ActivityMain.this.mSR.getCPUAMP().clear();
/* 61 */                            if (ActivityMain.this.mListSelected != null && !ActivityMain.this.mListSelected.isEmpty()) {
                                        for (Map map : ActivityMain.this.mListSelected) {
/* 775 */                                   map.put("finalValue", new ArrayList());
/* 776 */                                   map.put("pPTD", new ArrayList());
                                        }
                                    }
/* 61 */                            ActivityMain.this.mSR.getMemUsed().clear();
/* 61 */                            ActivityMain.this.mSR.getMemAvailable().clear();
/* 61 */                            ActivityMain.this.mSR.getMemFree().clear();
/* 61 */                            ActivityMain.this.mSR.getCached().clear();
/* 61 */                            ActivityMain.this.mSR.getThreshold().clear();
                                }
/* 61 */                        ActivityMain.this.intervalRead = i14;
/* 61 */                        ActivityMain.this.intervalUpdate = i15;
/* 61 */                        ActivityMain.this.intervalWidth = i16;
/* 61 */                        ActivityMain.this.mSR.setIntervals(i14, i15, i16);
/* 61 */                        ActivityMain.this.mVG.calculateInnerVariables();
/* 61 */                        ActivityMain.this.mHandlerVG.post(ActivityMain.this.drawRunnableGraphic);
/* 61 */                        ActivityMain.this.mHandler.removeCallbacks(ActivityMain.this.drawRunnable);
/* 61 */                        ActivityMain.this.mHandler.post(ActivityMain.this.drawRunnable);
/* 799 */                       ActivityMain.this.mPrefs.edit().putInt("intervalRead", i14).putInt("intervalUpdate", i15).putInt("intervalWidth", i16).apply();
                            }
                        });
/* 803 */               if (Build.VERSION.SDK_INT >= 23 && checkSelfPermission("android.permission.WRITE_EXTERNAL_STORAGE") == -1) {
/* 804 */                   ActivityCompat.requestPermissions(this, new String[]{"android.permission.WRITE_EXTERNAL_STORAGE"}, 1);
                        }
/* 806 */               if (bundle != null && !bundle.isEmpty()) {
/* 807 */                   this.processesMode = bundle.getInt("processesMode");
/* 808 */                   Button button = this.mBMemory;
                            if (this.processesMode == 0) {
                                i9 = R.string.w_main_memory;
                            } else {
                                i9 = R.string.p_cpuusage;
                            }
                            button.setText(getString(i9));
/* 809 */                   this.mVG.setProcessesMode(this.processesMode);
/* 811 */                   this.canvasLocked = bundle.getBoolean("canvasLocked");
/* 812 */                   this.settingsShown = bundle.getBoolean("settingsShown");
/* 813 */                   if (this.settingsShown) {
/* 814 */                       this.mLSettings.getViewTreeObserver().addOnGlobalLayoutListener(new ViewTreeObserver.OnGlobalLayoutListener() { // from class: org.anothermonitor.ActivityMain.34
                                    @Override // android.view.ViewTreeObserver.OnGlobalLayoutListener
/* 816 */                           public void onGlobalLayout() {
/* 61 */                                ActivityMain.this.mLSettings.getViewTreeObserver().removeGlobalOnLayoutListener(this);
/* 61 */                                ActivityMain.this.mLSettings.getLayoutParams().height = ActivityMain.this.settingsHeight;
                                    }
                                });
                            }
/* 821 */                   if (bundle.getBoolean("menuShown")) {
/* 822 */                       this.mLTopBar.getViewTreeObserver().addOnGlobalLayoutListener(new ViewTreeObserver.OnGlobalLayoutListener() { // from class: org.anothermonitor.ActivityMain.35
                                    @Override // android.view.ViewTreeObserver.OnGlobalLayoutListener
/* 824 */                           public void onGlobalLayout() {
/* 61 */                                ActivityMain.this.mLTopBar.getViewTreeObserver().removeGlobalOnLayoutListener(this);
/* 61 */                                ActivityMain.this.mPWMenu.showAtLocation(ActivityMain.this.mLTopBar, 53, 0, ActivityMain.this.mLTopBar.getHeight());
                                    }
                                });
                            }
                        }
/* 832 */               if (this.mPrefs.getBoolean("firstTime", true)) {
/* 833 */                   this.mPrefs.edit().putLong("firstTimeDate", Calendar.getInstance(TimeZone.getTimeZone("Europe/London")).getTimeInMillis()).apply();
/* 834 */                   viewStub2 = (ViewStub) findViewById(R.id.VSWelcome);
                            if (viewStub2 != null) {
/* 836 */                       this.mLWelcome = (LinearLayout) viewStub2.inflate();
/* 839 */                       if (Build.VERSION.SDK_INT >= 19) {
/* 840 */                           i7 = this.navigationBarHeight;
                                } else {
                                    i7 = 0;
                                }
/* 841 */                       ((FrameLayout.LayoutParams) this.mLWelcome.getLayoutParams()).setMargins(0, 0, 0, ((int) (this.sD * 35.0f)) + i7);
/* 843 */                       this.mLWelcome.findViewById(R.id.BHint).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.36
                                    @Override // android.view.View.OnClickListener
/* 845 */                           public void onClick(View view) {
/* 61 */                                ActivityMain.this.mPrefs.edit().putBoolean("firstTime", false).apply();
/* 61 */                                ActivityMain.this.mLWelcome.animate().setDuration(ActivityMain.this.animDuration).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.36.1
                                            @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 849 */                                   public void onAnimationEnd(Animator animator) {
/* 61 */                                        ((ViewManager) ActivityMain.this.mLWelcome.getParent()).removeView(ActivityMain.this.mLWelcome);
/* 61 */                                        ActivityMain.this.mLWelcome = null;
                                            }
                                        }).setStartDelay(0L).alpha(0.0f).translationYBy(ActivityMain.this.sD * (-15.0f));
                                    }
                                });
/* 857 */                       i8 = this.animDuration;
/* 859 */                       if (this.orientationChanged) {
                                    i8 = 0;
                                    i12 = 0;
                                }
/* 863 */                       this.mLWelcome.animate().setStartDelay(i12).setDuration(i8).alpha(1.0f).translationYBy(this.sD * 15.0f);
                            }
                        }
/* 867 */               timeInMillis = Calendar.getInstance(TimeZone.getTimeZone("Europe/London")).getTimeInMillis();
/* 871 */               if ((timeInMillis - this.mPrefs.getLong("firstTimeDate", 1L)) / 8.64E7f <= 4.0f && this.mPrefs.getBoolean("feedbackFirstTime", true)) {
                            z = false;
                        } else {
                            if ((timeInMillis - this.mPrefs.getLong("firstTimeDate", 1L)) / 8.64E7f <= 90.0f) {
                                return;
                            }
                            z = false;
/* 873 */                   if (this.mPrefs.getBoolean("feedbackDone", false)) {
                                return;
                            }
                        }
/* 874 */               this.mPrefs.edit().putBoolean("feedbackFirstTime", z).apply();
/* 875 */               viewStub = (ViewStub) findViewById(R.id.VSFeedback);
                        if (viewStub != null) {
/* 877 */                   this.mLFeedback = (LinearLayout) viewStub.inflate();
/* 880 */                   if (Build.VERSION.SDK_INT >= 19) {
/* 881 */                       i4 = this.navigationBarHeight;
                            } else {
                                i4 = 0;
                            }
                            i5 = 0;
/* 882 */                   ((FrameLayout.LayoutParams) this.mLFeedback.getLayoutParams()).setMargins(0, 0, 0, ((int) (this.sD * 35.0f)) + i4);
/* 884 */                   this.mLFeedback.findViewById(R.id.BFeedbackYes).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.37
                                @Override // android.view.View.OnClickListener
/* 886 */                       public void onClick(View view) {
/* 61 */                            ActivityMain.this.mPrefs.edit().putBoolean("feedbackDone", true).apply();
                                    try {
/* 889 */                               ActivityMain.this.startActivity(new Intent("android.intent.action.VIEW", Uri.parse("market://details?id=" + ActivityMain.this.getPackageName())).addFlags(1208483840));
                                    } catch (ActivityNotFoundException e) {
/* 892 */                               e.printStackTrace();
/* 893 */                               ActivityMain activityMain = ActivityMain.this;
/* 893 */                               activityMain.startActivity(new Intent("android.intent.action.VIEW", Uri.parse(activityMain.res.getString(R.string.google_play_app_site))).addFlags(1208483840));
                                    }
/* 61 */                            ActivityMain.this.mLFeedback.animate().setDuration(ActivityMain.this.animDuration).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.37.1
                                        @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 898 */                               public void onAnimationEnd(Animator animator) {
/* 61 */                                    ((ViewManager) ActivityMain.this.mLFeedback.getParent()).removeView(ActivityMain.this.mLFeedback);
/* 61 */                                    ActivityMain.this.mLFeedback = null;
                                        }
                                    }).setStartDelay(0L).alpha(0.0f).translationYBy(ActivityMain.this.sD * (-15.0f));
                                }
                            });
/* 905 */                   this.mLFeedback.findViewById(R.id.BFeedbackDone).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.38
                                @Override // android.view.View.OnClickListener
/* 907 */                       public void onClick(View view) {
/* 61 */                            ActivityMain.this.mPrefs.edit().putBoolean("feedbackDone", true).apply();
/* 909 */                           ActivityMain activityMain = ActivityMain.this;
                                    Toast.makeText(activityMain, activityMain.getString(R.string.w_main_feedback_done_thanks), 0).show();
/* 61 */                            ActivityMain.this.mLFeedback.animate().setDuration(ActivityMain.this.animDuration).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.38.1
                                        @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 912 */                               public void onAnimationEnd(Animator animator) {
/* 61 */                                    ((ViewManager) ActivityMain.this.mLFeedback.getParent()).removeView(ActivityMain.this.mLFeedback);
/* 61 */                                    ActivityMain.this.mLFeedback = null;
                                        }
                                    }).setStartDelay(0L).alpha(0.0f).translationYBy(ActivityMain.this.sD * (-15.0f));
                                }
                            });
/* 919 */                   this.mLFeedback.findViewById(R.id.BFeedbackNo).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.39
                                @Override // android.view.View.OnClickListener
/* 921 */                       public void onClick(View view) {
/* 61 */                            ActivityMain.this.mLFeedback.animate().setDuration(ActivityMain.this.animDuration).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.39.1
                                        @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 924 */                               public void onAnimationEnd(Animator animator) {
/* 61 */                                    ((ViewManager) ActivityMain.this.mLFeedback.getParent()).removeView(ActivityMain.this.mLFeedback);
/* 61 */                                    ActivityMain.this.mLFeedback = null;
                                        }
                                    }).setStartDelay(0L).alpha(0.0f).translationYBy(ActivityMain.this.sD * (-15.0f));
/* 61 */                            ActivityMain.this.mPrefs.edit().putLong("firstTimeDate", Calendar.getInstance(TimeZone.getTimeZone("Europe/London")).getTimeInMillis()).apply();
/* 930 */                           ActivityMain activityMain = ActivityMain.this;
                                    Toast.makeText(activityMain, activityMain.getString(R.string.w_main_feedback_no_remind), 1).show();
                                }
                            });
/* 934 */                   i6 = this.animDuration;
/* 936 */                   if (this.orientationChanged) {
                                i6 = 0;
                            } else {
                                i5 = 1000;
                            }
/* 940 */                   this.mLFeedback.animate().setStartDelay(i5).setDuration(i6).alpha(1.0f).translationYBy(this.sD * 15.0f);
                        }
                    }
                    i2 = 0;
/* 673 */           seekBar2.setProgress(i2);
/* 674 */           seekBar2.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() { // from class: org.anothermonitor.ActivityMain.31
                        @Override // android.widget.SeekBar.OnSeekBarChangeListener
                        public void onStartTrackingTouch(SeekBar seekBar3) {
                        }

                        @Override // android.widget.SeekBar.OnSeekBarChangeListener
                        public void onStopTrackingTouch(SeekBar seekBar3) {
                        }

                        @Override // android.widget.SeekBar.OnSeekBarChangeListener
/* 684 */               public void onProgressChanged(SeekBar seekBar3, int i14, boolean z2) {
                            int i15;
/* 685 */                   seekBar3.performHapticFeedback(1);
/* 687 */                   int progress = seekBar2.getProgress();
                            if (progress == 0) {
                                i15 = 500;
                            } else if (progress == 1) {
                                i15 = 1000;
                            } else if (progress != 2) {
                                i15 = progress != 3 ? 0 : 4000;
                            } else {
                                i15 = 2000;
                            }
/* 693 */                   textView2.setText(ActivityMain.this.getString(R.string.interval_update) + " " + ActivityMain.this.mFormatTime.format(i15 / 1000.0f) + " s");
                        }
                    });
/* 698 */           i3 = this.intervalWidth;
                    if (i3 == 1) {
                        i10 = 0;
                    } else if (i3 != 2) {
                        i10 = 1;
                    } else if (i3 != 5) {
                        if (i3 != 10) {
                            i10 = 0;
                        } else {
                            i10 = 4;
                        }
                    }
/* 704 */           seekBar.setProgress(i10);
/* 705 */           seekBar.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener() { // from class: org.anothermonitor.ActivityMain.32
                        @Override // android.widget.SeekBar.OnSeekBarChangeListener
                        public void onStartTrackingTouch(SeekBar seekBar3) {
                        }

                        @Override // android.widget.SeekBar.OnSeekBarChangeListener
                        public void onStopTrackingTouch(SeekBar seekBar3) {
                        }

                        @Override // android.widget.SeekBar.OnSeekBarChangeListener
/* 715 */               public void onProgressChanged(SeekBar seekBar3, int i14, boolean z2) {
                            int i15 = 1;
/* 716 */                   seekBar3.performHapticFeedback(1);
/* 718 */                   int progress = seekBar.getProgress();
                            if (progress != 0) {
                                if (progress == 1) {
                                    i15 = 2;
                                } else if (progress != 2) {
                                    i15 = progress != 3 ? 0 : 10;
                                } else {
                                    i15 = 5;
                                }
                            }
/* 724 */                   textView3.setText(ActivityMain.this.getString(R.string.interval_width) + " " + i15 + " dp");
                        }
                    });
/* 728 */           this.mCloseSettings = (FrameLayout) findViewById(R.id.LOK);
/* 729 */           this.mCloseSettings.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.33
                        @Override // android.view.View.OnClickListener
/* 731 */               public void onClick(View view) {
                            int i14;
                            int i15;
                            int i16;
/* 61 */                    ActivityMain.this.hideSettings();
/* 61 */                    int progress = ActivityMain.this.mSBRead.getProgress();
                            int i17 = 0;
                            if (progress == 0) {
                                i14 = 500;
                            } else if (progress == 1) {
                                i14 = 1000;
                            } else if (progress != 2) {
                                i14 = progress != 3 ? 0 : 4000;
                            } else {
                                i14 = 2000;
                            }
/* 743 */                   int progress2 = seekBar2.getProgress();
                            if (progress2 == 0) {
                                i15 = 500;
                            } else if (progress2 == 1) {
                                i15 = 1000;
                            } else if (progress2 != 2) {
                                i15 = progress2 != 3 ? 0 : 4000;
                            } else {
                                i15 = 2000;
                            }
/* 750 */                   int progress3 = seekBar.getProgress();
                            if (progress3 == 0) {
                                i16 = 1;
                            } else if (progress3 == 1) {
                                i16 = 2;
                            } else if (progress3 != 2) {
                                i16 = progress3 != 3 ? 0 : 10;
                            } else {
                                i16 = 5;
                            }
                            if (i14 > i15) {
                                if (i14 != 500) {
                                    if (i14 == 1000) {
                                        i17 = 1;
                                    } else if (i14 == 2000) {
                                        i17 = 2;
                                    } else if (i14 == 4000) {
                                        i17 = 3;
                                    }
                                }
/* 766 */                       seekBar2.setProgress(i17);
                                i15 = i14;
                            }
/* 61 */                    if (ActivityMain.this.intervalRead != i14) {
/* 61 */                        ActivityMain.this.mSR.getCPUTotalP().clear();
/* 61 */                        ActivityMain.this.mSR.getCPUAMP().clear();
/* 61 */                        if (ActivityMain.this.mListSelected != null && !ActivityMain.this.mListSelected.isEmpty()) {
                                    for (Map map : ActivityMain.this.mListSelected) {
/* 775 */                               map.put("finalValue", new ArrayList());
/* 776 */                               map.put("pPTD", new ArrayList());
                                    }
                                }
/* 61 */                        ActivityMain.this.mSR.getMemUsed().clear();
/* 61 */                        ActivityMain.this.mSR.getMemAvailable().clear();
/* 61 */                        ActivityMain.this.mSR.getMemFree().clear();
/* 61 */                        ActivityMain.this.mSR.getCached().clear();
/* 61 */                        ActivityMain.this.mSR.getThreshold().clear();
                            }
/* 61 */                    ActivityMain.this.intervalRead = i14;
/* 61 */                    ActivityMain.this.intervalUpdate = i15;
/* 61 */                    ActivityMain.this.intervalWidth = i16;
/* 61 */                    ActivityMain.this.mSR.setIntervals(i14, i15, i16);
/* 61 */                    ActivityMain.this.mVG.calculateInnerVariables();
/* 61 */                    ActivityMain.this.mHandlerVG.post(ActivityMain.this.drawRunnableGraphic);
/* 61 */                    ActivityMain.this.mHandler.removeCallbacks(ActivityMain.this.drawRunnable);
/* 61 */                    ActivityMain.this.mHandler.post(ActivityMain.this.drawRunnable);
/* 799 */                   ActivityMain.this.mPrefs.edit().putInt("intervalRead", i14).putInt("intervalUpdate", i15).putInt("intervalWidth", i16).apply();
                        }
                    });
/* 803 */           if (Build.VERSION.SDK_INT >= 23) {
/* 804 */               ActivityCompat.requestPermissions(this, new String[]{"android.permission.WRITE_EXTERNAL_STORAGE"}, 1);
                    }
                    if (bundle != null) {
/* 807 */               this.processesMode = bundle.getInt("processesMode");
/* 808 */               Button button2 = this.mBMemory;
                        if (this.processesMode == 0) {
                            i9 = R.string.w_main_memory;
                        } else {
                            i9 = R.string.p_cpuusage;
                        }
                        button2.setText(getString(i9));
/* 809 */               this.mVG.setProcessesMode(this.processesMode);
/* 811 */               this.canvasLocked = bundle.getBoolean("canvasLocked");
/* 812 */               this.settingsShown = bundle.getBoolean("settingsShown");
/* 813 */               if (this.settingsShown) {
/* 814 */                   this.mLSettings.getViewTreeObserver().addOnGlobalLayoutListener(new ViewTreeObserver.OnGlobalLayoutListener() { // from class: org.anothermonitor.ActivityMain.34
                                @Override // android.view.ViewTreeObserver.OnGlobalLayoutListener
/* 816 */                       public void onGlobalLayout() {
/* 61 */                            ActivityMain.this.mLSettings.getViewTreeObserver().removeGlobalOnLayoutListener(this);
/* 61 */                            ActivityMain.this.mLSettings.getLayoutParams().height = ActivityMain.this.settingsHeight;
                                }
                            });
                        }
/* 821 */               if (bundle.getBoolean("menuShown")) {
/* 822 */                   this.mLTopBar.getViewTreeObserver().addOnGlobalLayoutListener(new ViewTreeObserver.OnGlobalLayoutListener() { // from class: org.anothermonitor.ActivityMain.35
                                @Override // android.view.ViewTreeObserver.OnGlobalLayoutListener
/* 824 */                       public void onGlobalLayout() {
/* 61 */                            ActivityMain.this.mLTopBar.getViewTreeObserver().removeGlobalOnLayoutListener(this);
/* 61 */                            ActivityMain.this.mPWMenu.showAtLocation(ActivityMain.this.mLTopBar, 53, 0, ActivityMain.this.mLTopBar.getHeight());
                                }
                            });
                        }
                    }
/* 832 */           if (this.mPrefs.getBoolean("firstTime", true)) {
/* 833 */               this.mPrefs.edit().putLong("firstTimeDate", Calendar.getInstance(TimeZone.getTimeZone("Europe/London")).getTimeInMillis()).apply();
/* 834 */               viewStub2 = (ViewStub) findViewById(R.id.VSWelcome);
                        if (viewStub2 != null) {
/* 836 */                   this.mLWelcome = (LinearLayout) viewStub2.inflate();
/* 839 */                   if (Build.VERSION.SDK_INT >= 19) {
/* 840 */                       i7 = this.navigationBarHeight;
                            } else {
                                i7 = 0;
                            }
/* 841 */                   ((FrameLayout.LayoutParams) this.mLWelcome.getLayoutParams()).setMargins(0, 0, 0, ((int) (this.sD * 35.0f)) + i7);
/* 843 */                   this.mLWelcome.findViewById(R.id.BHint).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.36
                                @Override // android.view.View.OnClickListener
/* 845 */                       public void onClick(View view) {
/* 61 */                            ActivityMain.this.mPrefs.edit().putBoolean("firstTime", false).apply();
/* 61 */                            ActivityMain.this.mLWelcome.animate().setDuration(ActivityMain.this.animDuration).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.36.1
                                        @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 849 */                               public void onAnimationEnd(Animator animator) {
/* 61 */                                    ((ViewManager) ActivityMain.this.mLWelcome.getParent()).removeView(ActivityMain.this.mLWelcome);
/* 61 */                                    ActivityMain.this.mLWelcome = null;
                                        }
                                    }).setStartDelay(0L).alpha(0.0f).translationYBy(ActivityMain.this.sD * (-15.0f));
                                }
                            });
/* 857 */                   i8 = this.animDuration;
/* 859 */                   if (this.orientationChanged) {
                                i8 = 0;
                                i12 = 0;
                            }
/* 863 */                   this.mLWelcome.animate().setStartDelay(i12).setDuration(i8).alpha(1.0f).translationYBy(this.sD * 15.0f);
                        }
                    }
/* 867 */           timeInMillis = Calendar.getInstance(TimeZone.getTimeZone("Europe/London")).getTimeInMillis();
                    if ((timeInMillis - this.mPrefs.getLong("firstTimeDate", 1L)) / 8.64E7f <= 4.0f) {
                        if ((timeInMillis - this.mPrefs.getLong("firstTimeDate", 1L)) / 8.64E7f <= 90.0f) {
                            return;
                        }
                        z = false;
/* 873 */               if (this.mPrefs.getBoolean("feedbackDone", false)) {
                            return;
                        }
                    } else {
                        if ((timeInMillis - this.mPrefs.getLong("firstTimeDate", 1L)) / 8.64E7f <= 90.0f) {
                            return;
                        }
                        z = false;
/* 873 */               if (this.mPrefs.getBoolean("feedbackDone", false)) {
                            return;
                        }
                    }
/* 874 */           this.mPrefs.edit().putBoolean("feedbackFirstTime", z).apply();
/* 875 */           viewStub = (ViewStub) findViewById(R.id.VSFeedback);
                    if (viewStub != null) {
/* 877 */               this.mLFeedback = (LinearLayout) viewStub.inflate();
/* 880 */               if (Build.VERSION.SDK_INT >= 19) {
/* 881 */                   i4 = this.navigationBarHeight;
                        } else {
                            i4 = 0;
                        }
                        i5 = 0;
/* 882 */               ((FrameLayout.LayoutParams) this.mLFeedback.getLayoutParams()).setMargins(0, 0, 0, ((int) (this.sD * 35.0f)) + i4);
/* 884 */               this.mLFeedback.findViewById(R.id.BFeedbackYes).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.37
                            @Override // android.view.View.OnClickListener
/* 886 */                   public void onClick(View view) {
/* 61 */                        ActivityMain.this.mPrefs.edit().putBoolean("feedbackDone", true).apply();
                                try {
/* 889 */                           ActivityMain.this.startActivity(new Intent("android.intent.action.VIEW", Uri.parse("market://details?id=" + ActivityMain.this.getPackageName())).addFlags(1208483840));
                                } catch (ActivityNotFoundException e) {
/* 892 */                           e.printStackTrace();
/* 893 */                           ActivityMain activityMain = ActivityMain.this;
/* 893 */                           activityMain.startActivity(new Intent("android.intent.action.VIEW", Uri.parse(activityMain.res.getString(R.string.google_play_app_site))).addFlags(1208483840));
                                }
/* 61 */                        ActivityMain.this.mLFeedback.animate().setDuration(ActivityMain.this.animDuration).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.37.1
                                    @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 898 */                           public void onAnimationEnd(Animator animator) {
/* 61 */                                ((ViewManager) ActivityMain.this.mLFeedback.getParent()).removeView(ActivityMain.this.mLFeedback);
/* 61 */                                ActivityMain.this.mLFeedback = null;
                                    }
                                }).setStartDelay(0L).alpha(0.0f).translationYBy(ActivityMain.this.sD * (-15.0f));
                            }
                        });
/* 905 */               this.mLFeedback.findViewById(R.id.BFeedbackDone).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.38
                            @Override // android.view.View.OnClickListener
/* 907 */                   public void onClick(View view) {
/* 61 */                        ActivityMain.this.mPrefs.edit().putBoolean("feedbackDone", true).apply();
/* 909 */                       ActivityMain activityMain = ActivityMain.this;
                                Toast.makeText(activityMain, activityMain.getString(R.string.w_main_feedback_done_thanks), 0).show();
/* 61 */                        ActivityMain.this.mLFeedback.animate().setDuration(ActivityMain.this.animDuration).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.38.1
                                    @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 912 */                           public void onAnimationEnd(Animator animator) {
/* 61 */                                ((ViewManager) ActivityMain.this.mLFeedback.getParent()).removeView(ActivityMain.this.mLFeedback);
/* 61 */                                ActivityMain.this.mLFeedback = null;
                                    }
                                }).setStartDelay(0L).alpha(0.0f).translationYBy(ActivityMain.this.sD * (-15.0f));
                            }
                        });
/* 919 */               this.mLFeedback.findViewById(R.id.BFeedbackNo).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.39
                            @Override // android.view.View.OnClickListener
/* 921 */                   public void onClick(View view) {
/* 61 */                        ActivityMain.this.mLFeedback.animate().setDuration(ActivityMain.this.animDuration).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.39.1
                                    @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 924 */                           public void onAnimationEnd(Animator animator) {
/* 61 */                                ((ViewManager) ActivityMain.this.mLFeedback.getParent()).removeView(ActivityMain.this.mLFeedback);
/* 61 */                                ActivityMain.this.mLFeedback = null;
                                    }
                                }).setStartDelay(0L).alpha(0.0f).translationYBy(ActivityMain.this.sD * (-15.0f));
/* 61 */                        ActivityMain.this.mPrefs.edit().putLong("firstTimeDate", Calendar.getInstance(TimeZone.getTimeZone("Europe/London")).getTimeInMillis()).apply();
/* 930 */                       ActivityMain activityMain = ActivityMain.this;
                                Toast.makeText(activityMain, activityMain.getString(R.string.w_main_feedback_no_remind), 1).show();
                            }
                        });
/* 934 */               i6 = this.animDuration;
/* 936 */               if (this.orientationChanged) {
                            i6 = 0;
                        } else {
                            i5 = 1000;
                        }
/* 940 */               this.mLFeedback.animate().setStartDelay(i5).setDuration(i6).alpha(1.0f).translationYBy(this.sD * 15.0f);
                    }
                }

                /* JADX INFO: Access modifiers changed from: private */
/* 949 */       public void showSettings() {
/* 950 */           this.settingsShown = true;
/* 951 */           this.mLGraphicSurface.setEnabled(false);
                    ValueAnimator valueAnimatorOfInt = ValueAnimator.ofInt(0, this.settingsHeight);
/* 960 */           valueAnimatorOfInt.setDuration(this.animDuration);
/* 961 */           valueAnimatorOfInt.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() { // from class: org.anothermonitor.ActivityMain.40
                        @Override // android.animation.ValueAnimator.AnimatorUpdateListener
/* 963 */               public void onAnimationUpdate(ValueAnimator valueAnimator) {
/* 964 */                   Integer num = (Integer) valueAnimator.getAnimatedValue();
/* 61 */                    ActivityMain.this.mLSettings.getLayoutParams().height = num.intValue();
/* 61 */                    ActivityMain.this.mLSettings.requestLayout();
                        }
                    });
/* 969 */           valueAnimatorOfInt.start();
                }

                /* JADX INFO: Access modifiers changed from: private */
/* 976 */       public void hideSettings() {
/* 977 */           this.settingsShown = false;
/* 978 */           this.mLGraphicSurface.setEnabled(true);
                    ValueAnimator valueAnimatorOfInt = ValueAnimator.ofInt(this.settingsHeight, 0);
/* 981 */           valueAnimatorOfInt.setDuration(this.animDuration);
/* 982 */           valueAnimatorOfInt.addUpdateListener(new ValueAnimator.AnimatorUpdateListener() { // from class: org.anothermonitor.ActivityMain.41
                        @Override // android.animation.ValueAnimator.AnimatorUpdateListener
/* 984 */               public void onAnimationUpdate(ValueAnimator valueAnimator) {
/* 985 */                   Integer num = (Integer) valueAnimator.getAnimatedValue();
/* 61 */                    ActivityMain.this.mLSettings.getLayoutParams().height = num.intValue();
/* 61 */                    ActivityMain.this.mLSettings.requestLayout();
                        }
                    });
/* 990 */           valueAnimatorOfInt.start();
                }

                /* JADX INFO: Access modifiers changed from: private */
/* 997 */       public void switchParameter(boolean z, LinearLayout linearLayout) {
/* 998 */           if (this.mSR == null) {
                        return;
                    }
/* 1011 */          this.mPrefs.edit().putBoolean("cpuTotalD", this.cpuTotal).putBoolean("cpuAMD", this.cpuAM).putBoolean("memUsedD", this.memUsed).putBoolean("memAvailableD", this.memAvailable).putBoolean("memFreeD", this.memFree).putBoolean("cachedD", this.cached).putBoolean("thresholdD", this.threshold).apply();
/* 1013 */          this.mVG.setParameters(this.cpuTotal, this.cpuAM, this.memUsed, this.memAvailable, this.memFree, this.cached, this.threshold);
/* 1015 */          ImageView imageView = (ImageView) linearLayout.getChildAt(0);
                    if (z) {
/* 1017 */              imageView.setImageResource(R.drawable.icon_play);
                    } else {
/* 1018 */              imageView.setImageResource(R.drawable.icon_pause);
                    }
/* 1020 */          this.mHandlerVG.post(this.drawRunnableGraphic);
                }

                /* JADX INFO: Access modifiers changed from: private */
/* 1029 */      public void switchParameterForProcess(Map<String, Object> map) {
                    LinearLayout linearLayout = null;
/* 1030 */          for (int i = 0; i < this.mLProcessContainer.getChildCount(); i++) {
/* 1031 */              linearLayout = (LinearLayout) this.mLProcessContainer.getChildAt(i);
/* 1032 */              if (((Map) linearLayout.getTag()).get("pId").equals(map.get("pId"))) {
                            break;
                        }
                    }
/* 1035 */          ImageView imageView = (ImageView) linearLayout.getChildAt(0);
/* 1037 */          if (map.get("pDead") != null) {
/* 1038 */              ((TextView) linearLayout.findViewById(R.id.TVpPercentage)).setText(getString(R.string.w_processes_dead));
/* 1039 */              linearLayout.findViewById(R.id.TVpName).setAlpha(0.2f);
/* 1040 */              linearLayout.findViewById(R.id.TVpAbsolute).setVisibility(4);
/* 1041 */              linearLayout.getChildAt(1).setAlpha(0.3f);
                    }
/* 1044 */          if (((Boolean) map.get("pSelected")).booleanValue()) {
/* 1045 */              imageView.setImageResource(R.drawable.icon_play);
/* 1046 */              if (map.get("pDead") == null) {
/* 1047 */                  setTextLabelCPUProcess(linearLayout);
                        }
                    } else {
/* 1049 */              imageView.setImageResource(R.drawable.icon_pause);
                    }
/* 1052 */          this.mHandlerVG.post(this.drawRunnableGraphic);
                }

                /* JADX INFO: Access modifiers changed from: private */
/* 1059 */      public void setTextLabelCPU(TextView textView, TextView textView2, List<Float> list, List<Integer>... listArr) {
/* 1060 */          if (listArr.length == 1) {
                        textView2.setText(this.mFormatPercent.format((listArr[0].get(0).intValue() * 100) / this.mSR.getMemTotal()) + "%");
/* 1062 */              this.mTVMemoryAM.setVisibility(0);
/* 1063 */              this.mTVMemoryAM.setText(this.mFormat.format(listArr[0].get(0)) + "kB");
                        return;
                    }
/* 1064 */          if (list.isEmpty()) {
                        return;
                    }
                    textView2.setText(this.mFormatPercent.format(list.get(0)) + "%");
/* 1066 */          this.mTVMemoryAM.setVisibility(4);
                }

                /* JADX INFO: Access modifiers changed from: private */
/* 1074 */      public void setTextLabelMemory(TextView textView, TextView textView2, List<String> list) {
/* 1075 */          if (list.isEmpty()) {
                        return;
                    }
                    textView.setText(this.mFormat.format(Integer.parseInt(list.get(0))) + "kB");
                    textView2.setText(this.mFormatPercent.format((double) (((float) (Integer.parseInt(list.get(0)) * 100)) / ((float) this.mSR.getMemTotal()))) + "%");
                }

                /* JADX INFO: Access modifiers changed from: private */
/* 1086 */      public void setTextLabelCPUProcess(LinearLayout linearLayout) {
/* 1087 */          Map map = (Map) linearLayout.getTag();
/* 1089 */          if (map == null || map.get("finalValue") == null || ((List) map.get("finalValue")).size() == 0 || map.get("pPTD") == null || ((List) map.get("pPTD")).isEmpty() || map.get("pDead") != null) {
                        return;
                    }
/* 1092 */          if (this.processesMode == 0) {
/* 1093 */              ((TextView) linearLayout.findViewById(R.id.TVpPercentage)).setText(this.mFormatPercent.format(((List) map.get("finalValue")).get(0)) + "%");
                        return;
                    }
/* 1094 */          ((TextView) linearLayout.findViewById(R.id.TVpPercentage)).setText(this.mFormatPercent.format((((Integer) ((List) map.get("pPTD")).get(0)).intValue() * 100) / this.mSR.getMemTotal()) + "%");
                }

                /* JADX INFO: Access modifiers changed from: private */
/* 1102 */      public void setTextLabelMemoryProcesses(LinearLayout linearLayout) {
/* 1103 */          TextView textView = (TextView) linearLayout.findViewById(R.id.TVpAbsolute);
/* 1104 */          if (this.processesMode == 0) {
/* 1105 */              textView.setVisibility(4);
                        return;
                    }
/* 1107 */          Map map = (Map) linearLayout.getTag();
/* 1109 */          if (map == null || map.get("pPTD") == null || ((List) map.get("pPTD")).isEmpty() || map.get("pDead") != null) {
                        return;
                    }
/* 1111 */          textView.setVisibility(0);
                    textView.setText(this.mFormat.format(((List) map.get("pPTD")).get(0)) + "kB");
                }

                /* JADX INFO: Access modifiers changed from: private */
/* 1121 */      public void setIconRecording() {
/* 1122 */          ServiceReader serviceReader = this.mSR;
                    if (serviceReader == null) {
                        return;
                    }
/* 1124 */          if (serviceReader.isRecording()) {
/* 1125 */              this.mSBRead.setEnabled(false);
/* 1126 */              this.mBChooseProcess.setEnabled(false);
/* 1127 */              this.mLButtonRecord.setImageResource(R.drawable.button_stop_record);
                    } else {
/* 1129 */              this.mSBRead.setEnabled(true);
/* 1130 */              this.mBChooseProcess.setEnabled(true);
/* 1131 */              this.mLButtonRecord.setImageResource(R.drawable.button_start_record);
                    }
                }

/* 1140 */      private int getColourForProcess(int i) {
                    if (i == 0) {
/* 1141 */              return this.res.getColor(R.color.process3);
                    }
                    if (i == 1) {
/* 1143 */              return this.res.getColor(R.color.process4);
                    }
                    if (i == 2) {
/* 1145 */              return this.res.getColor(R.color.process5);
                    }
                    if (i == 3) {
/* 1147 */              return this.res.getColor(R.color.process6);
                    }
                    if (i == 4) {
/* 1149 */              return this.res.getColor(R.color.process7);
                    }
                    if (i == 5) {
/* 1151 */              return this.res.getColor(R.color.process8);
                    }
                    if (i == 6) {
/* 1153 */              return this.res.getColor(R.color.process1);
                    }
                    if (i == 7) {
/* 1155 */              return this.res.getColor(R.color.process2);
                    }
/* 1157 */          return getColourForProcess(i - 8);
                }

                @Override // android.app.Activity
/* 1180 */      public void onActivityResult(int i, int i2, Intent intent) {
                    List<Map<String, Object>> list;
                    ViewStub viewStub;
                    if (i == 1 && i2 == 1) {
                        if (intent != null) {
/* 1181 */                  list = (List) intent.getSerializableExtra("listSelected");
                            if (list == null) {
                                return;
                            }
/* 1187 */                  if (this.mSR == null) {
/* 1188 */                      this.tempIntent = intent;
                                return;
                            }
                            for (Map<String, Object> map : list) {
                                map.put("pColour", Integer.valueOf(getColourForProcess(this.mSR.getProcesses() != null ? this.mSR.getProcesses().size() : 0)));
/* 1194 */                      this.mSR.addProcess(map);
                            }
/* 1197 */                  this.mListSelected = this.mSR.getProcesses();
/* 1199 */                  if (intent.getBooleanExtra("screenRotated", false)) {
/* 1200 */                      list = this.mListSelected;
                            }
                        } else {
/* 1203 */                  this.mListSelected = this.mSR.getProcesses();
/* 1204 */                  list = this.mListSelected;
                        }
                        if (list == null) {
                            return;
                        }
/* 1210 */              this.mBRemoveAll.setAlpha(1.0f);
/* 1211 */              this.mBRemoveAll.setVisibility(0);
                        synchronized (this.mListSelected) {
                            for (final Map<String, Object> map2 : list) {
/* 1215 */                      if (map2.get("pSelected") == null) {
/* 1216 */                          map2.put("pSelected", Boolean.TRUE);
                                }
                                Drawable applicationIcon = null;
/* 1218 */                      final LinearLayout linearLayout = (LinearLayout) getLayoutInflater().inflate(R.layout.layer_process_entry, (ViewGroup) null);
/* 1219 */                      linearLayout.setTag(map2);
/* 1220 */                      linearLayout.setOnLongClickListener(new View.OnLongClickListener() { // from class: org.anothermonitor.ActivityMain.42
                                    @Override // android.view.View.OnLongClickListener
/* 1222 */                          public boolean onLongClick(View view) {
/* 61 */                                if (ActivityMain.this.mSR.isRecording()) {
                                            return false;
                                        }
/* 61 */                                ActivityMain.this.mSR.removeProcess(map2);
/* 61 */                                ActivityMain.this.mListSelected.remove(map2);
/* 61 */                                ActivityMain.this.mLProcessContainer.removeView(linearLayout);
                                        return true;
                                    }
                                });
/* 1231 */                      linearLayout.setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.43
                                    @Override // android.view.View.OnClickListener
/* 1233 */                          public void onClick(View view) {
/* 1235 */                              map2.put("pSelected", Boolean.valueOf(!((Boolean) map2.get("pSelected")).booleanValue()));
/* 61 */                                ActivityMain.this.switchParameterForProcess(map2);
                                    }
                                });
                                try {
/* 1259 */                          applicationIcon = getPackageManager().getApplicationIcon((String) map2.get("pPackage"));
                                } catch (PackageManager.NameNotFoundException unused) {
                                }
/* 1264 */                      ((ImageView) linearLayout.getChildAt(1)).setImageDrawable(applicationIcon);
/* 1266 */                      int iIntValue = ((Integer) map2.get("pColour")).intValue();
/* 1268 */                      TextView textView = (TextView) linearLayout.findViewById(R.id.TVpAppName);
/* 1269 */                      textView.setText((String) map2.get("pAppName"));
/* 1270 */                      textView.setTextColor(iIntValue);
/* 1272 */                      ((TextView) linearLayout.findViewById(R.id.TVpName)).setText("Pid: " + map2.get("pId"));
/* 1276 */                      ((TextView) linearLayout.findViewById(R.id.TVpPercentage)).setTextColor(iIntValue);
/* 1278 */                      this.mLProcessContainer.addView(linearLayout);
/* 1279 */                      switchParameterForProcess(map2);
/* 1282 */                      if (this.mPrefs.getBoolean("firstTimeProcesses", true) && (viewStub = (ViewStub) findViewById(R.id.VSFirstTimeProcesses)) != null) {
/* 1285 */                          this.mLWelcome = (LinearLayout) viewStub.inflate();
/* 1286 */                          ((TextView) this.mLWelcome.findViewById(R.id.TVFirstTimeText)).setText(getString(R.string.w_processes_first_time));
/* 1291 */                          ((FrameLayout.LayoutParams) this.mLWelcome.getLayoutParams()).setMargins(0, 0, 0, ((int) (this.sD * 35.0f)) + (Build.VERSION.SDK_INT >= 19 ? this.navigationBarHeight : 0));
/* 1293 */                          this.mLWelcome.findViewById(R.id.BHint).setOnClickListener(new View.OnClickListener() { // from class: org.anothermonitor.ActivityMain.44
                                        @Override // android.view.View.OnClickListener
/* 1295 */                              public void onClick(View view) {
/* 61 */                                    ActivityMain.this.mPrefs.edit().putBoolean("firstTimeProcesses", false).apply();
/* 61 */                                    ActivityMain.this.mLWelcome.animate().setDuration(ActivityMain.this.animDuration).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.44.1
                                                @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 1299 */                                      public void onAnimationEnd(Animator animator) {
/* 61 */                                            ((ViewManager) ActivityMain.this.mLWelcome.getParent()).removeView(ActivityMain.this.mLWelcome);
/* 61 */                                            ActivityMain.this.mLWelcome = null;
                                                }
                                            }).setStartDelay(0L).alpha(0.0f).translationYBy(ActivityMain.this.sD * (-15.0f));
                                        }
                                    });
/* 1307 */                          int i3 = this.animDuration;
                                    int i4 = 600;
/* 1309 */                          if (this.orientationChanged) {
                                        i3 = 0;
                                        i4 = 0;
                                    }
/* 1313 */                          this.mLWelcome.animate().setStartDelay(i4).setDuration(i3).alpha(1.0f).translationYBy(this.sD * 15.0f);
                                }
                            }
                        }
                    }
/* 1320 */          this.orientationChanged = false;
                }

                @Override // android.app.Activity
/* 1328 */      public void onSaveInstanceState(Bundle bundle) {
/* 1329 */          bundle.putInt("orientation", this.orientation);
/* 1330 */          bundle.putBoolean("menuShown", this.mPWMenu.isShowing());
/* 1331 */          bundle.putBoolean("settingsShown", this.settingsShown);
/* 1332 */          bundle.putBoolean("canvasLocked", this.canvasLocked);
                }

                @Override // android.app.Activity
/* 1340 */      public void onStart() {
/* 1341 */          super.onStart();
/* 1342 */          bindService(new Intent(this, (Class<?>) ServiceReader.class), this.mServiceConnection, 0);
/* 1343 */          registerReceiver(this.receiverSetIconRecord, new IntentFilter("actionSetIconRecord"));
/* 1344 */          registerReceiver(this.receiverDeadProcess, new IntentFilter("actionRemoveProcess"));
/* 1345 */          registerReceiver(this.receiverFinish, new IntentFilter("actionCloseActivity"));
                }

                @Override // android.app.Activity
/* 1353 */      public void onResume() {
/* 1354 */          super.onResume();
/* 1355 */          this.mHandler.removeCallbacks(this.drawRunnable);
/* 1356 */          this.mHandler.post(this.drawRunnable);
                }

                @Override // android.app.Activity
/* 1364 */      public void onPause() {
/* 1365 */          super.onPause();
/* 1366 */          Thread thread = this.mThread;
                    if (thread != null) {
/* 1367 */              thread.interrupt();
/* 1368 */              this.mThread = null;
                    }
/* 1370 */          this.mHandler.removeCallbacks(this.drawRunnable);
                }

                @Override // android.app.Activity
/* 1378 */      public void onStop() {
/* 1379 */          super.onStop();
/* 1380 */          Thread thread = this.mThread;
                    if (thread != null) {
/* 1381 */              thread.interrupt();
/* 1382 */              this.mThread = null;
                    }
/* 1384 */          this.mHandler.removeCallbacks(this.drawRunnable);
                }

                @Override // android.app.Activity
/* 1392 */      public void onDestroy() {
/* 1393 */          super.onDestroy();
/* 1394 */          this.orientationChanged = false;
/* 1395 */          Thread thread = this.mThread;
                    if (thread != null) {
/* 1396 */              thread.interrupt();
/* 1397 */              this.mThread = null;
                    }
/* 1399 */          this.mHandler.removeCallbacks(this.drawRunnable);
/* 1400 */          if (this.mPWMenu.isShowing()) {
/* 1401 */              this.mPWMenu.dismiss();
                    }
/* 1402 */          unregisterReceiver(this.receiverSetIconRecord);
/* 1403 */          unregisterReceiver(this.receiverDeadProcess);
/* 1404 */          unregisterReceiver(this.receiverFinish);
/* 1405 */          unbindService(this.mServiceConnection);
                }

                @Override // android.app.Activity
/* 1413 */      public void onBackPressed() {
/* 1414 */          LinearLayout linearLayout = this.mLFeedback;
                    if (linearLayout != null && linearLayout.getAlpha() != 0.0f) {
/* 1415 */              this.mPrefs.edit().putLong("firstTimeDate", Calendar.getInstance(TimeZone.getTimeZone("Europe/London")).getTimeInMillis()).apply();
/* 1416 */              Toast.makeText(this, getString(R.string.w_main_feedback_no_remind), 1).show();
/* 1423 */              this.mLFeedback.animate().setDuration(this.animDuration).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.45
                            @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 1419 */                  public void onAnimationEnd(Animator animator) {
/* 61 */                        ((ViewManager) ActivityMain.this.mLFeedback.getParent()).removeView(ActivityMain.this.mLFeedback);
/* 61 */                        ActivityMain.this.mLFeedback = null;
                            }
                        }).setStartDelay(0L).alpha(0.0f).translationYBy(this.sD * (-15.0f));
                        return;
                    }
/* 1426 */          LinearLayout linearLayout2 = this.mLWelcome;
                    if (linearLayout2 != null && linearLayout2.getAlpha() != 0.0f) {
/* 1427 */              this.mPrefs.edit().putBoolean("firstTime", false).apply();
/* 1434 */              this.mLWelcome.animate().setDuration(this.animDuration).setListener(new AnimatorListenerAdapter() { // from class: org.anothermonitor.ActivityMain.46
                            @Override // android.animation.AnimatorListenerAdapter, android.animation.Animator.AnimatorListener
/* 1430 */                  public void onAnimationEnd(Animator animator) {
/* 61 */                        ((ViewManager) ActivityMain.this.mLWelcome.getParent()).removeView(ActivityMain.this.mLWelcome);
/* 61 */                        ActivityMain.this.mLWelcome = null;
                            }
                        }).setStartDelay(0L).alpha(0.0f).translationYBy(this.sD * (-15.0f));
                    } else if (this.settingsShown) {
/* 1439 */              this.mCloseSettings.performClick();
                    } else {
/* 1443 */              super.onBackPressed();
                    }
                }

                @Override // android.app.Activity, android.view.KeyEvent.Callback
/* 1451 */      public boolean onKeyUp(int i, KeyEvent keyEvent) {
/* 1452 */          if (i == 82 && keyEvent.getRepeatCount() == 0) {
/* 1453 */              this.mPWMenu.setAnimationStyle(R.style.Animations_PopDownMenuBottom);
/* 1454 */              this.mPWMenu.showAtLocation(this.mLParent, 81, 0, 0);
                        return true;
                    }
/* 1457 */          return super.onKeyUp(i, keyEvent);
                }

                @Override // android.app.Activity, androidx.core.app.ActivityCompat.OnRequestPermissionsResultCallback
/* 1465 */      public void onRequestPermissionsResult(int i, String[] strArr, int[] iArr) {
/* 1466 */          if (i == 1 && -1 == iArr[0]) {
/* 1467 */              Toast.makeText(this, getString(R.string.w_main_storage_permission), 1).show();
                    }
                }
            }
