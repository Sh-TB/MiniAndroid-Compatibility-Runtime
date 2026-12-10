            package androidx.core.app;

            import android.app.Notification;
            import android.app.PendingIntent;
            import android.content.Context;
            import android.content.res.ColorStateList;
            import android.content.res.Resources;
            import android.graphics.Bitmap;
            import android.graphics.Canvas;
            import android.graphics.PorterDuff;
            import android.graphics.PorterDuffColorFilter;
            import android.graphics.drawable.Drawable;
            import android.media.AudioAttributes;
            import android.net.Uri;
            import android.os.Build;
            import android.os.Bundle;
            import android.os.Parcelable;
            import android.os.SystemClock;
            import android.text.SpannableStringBuilder;
            import android.text.TextUtils;
            import android.text.style.TextAppearanceSpan;
            import android.util.SparseArray;
            import android.widget.RemoteViews;
            import androidx.core.R;
            import androidx.core.text.BidiFormatter;
            import androidx.core.view.ViewCompat;
            import java.lang.annotation.Retention;
            import java.lang.annotation.RetentionPolicy;
            import java.text.NumberFormat;
            import java.util.ArrayList;
            import java.util.Arrays;
            import java.util.Collections;
            import java.util.Iterator;
            import java.util.List;
            
            /* JADX INFO: loaded from: classes.dex */
/* 736 */   public class NotificationCompat {
                public static final int BADGE_ICON_LARGE = 2;
                public static final int BADGE_ICON_NONE = 0;
                public static final int BADGE_ICON_SMALL = 1;
                public static final String CATEGORY_ALARM = "alarm";
                public static final String CATEGORY_CALL = "call";
                public static final String CATEGORY_EMAIL = "email";
                public static final String CATEGORY_ERROR = "err";
                public static final String CATEGORY_EVENT = "event";
                public static final String CATEGORY_MESSAGE = "msg";
                public static final String CATEGORY_NAVIGATION = "navigation";
                public static final String CATEGORY_PROGRESS = "progress";
                public static final String CATEGORY_PROMO = "promo";
                public static final String CATEGORY_RECOMMENDATION = "recommendation";
                public static final String CATEGORY_REMINDER = "reminder";
                public static final String CATEGORY_SERVICE = "service";
                public static final String CATEGORY_SOCIAL = "social";
                public static final String CATEGORY_STATUS = "status";
                public static final String CATEGORY_SYSTEM = "sys";
                public static final String CATEGORY_TRANSPORT = "transport";
                public static final int COLOR_DEFAULT = 0;
                public static final int DEFAULT_ALL = -1;
                public static final int DEFAULT_LIGHTS = 4;
                public static final int DEFAULT_SOUND = 1;
                public static final int DEFAULT_VIBRATE = 2;
                public static final String EXTRA_AUDIO_CONTENTS_URI = "android.audioContents";
                public static final String EXTRA_BACKGROUND_IMAGE_URI = "android.backgroundImageUri";
                public static final String EXTRA_BIG_TEXT = "android.bigText";
                public static final String EXTRA_COMPACT_ACTIONS = "android.compactActions";
                public static final String EXTRA_CONVERSATION_TITLE = "android.conversationTitle";
                public static final String EXTRA_HIDDEN_CONVERSATION_TITLE = "android.hiddenConversationTitle";
                public static final String EXTRA_INFO_TEXT = "android.infoText";
                public static final String EXTRA_IS_GROUP_CONVERSATION = "android.isGroupConversation";
                public static final String EXTRA_LARGE_ICON = "android.largeIcon";
                public static final String EXTRA_LARGE_ICON_BIG = "android.largeIcon.big";
                public static final String EXTRA_MEDIA_SESSION = "android.mediaSession";
                public static final String EXTRA_MESSAGES = "android.messages";
                public static final String EXTRA_MESSAGING_STYLE_USER = "android.messagingStyleUser";
                public static final String EXTRA_PEOPLE = "android.people";
                public static final String EXTRA_PICTURE = "android.picture";
                public static final String EXTRA_PROGRESS = "android.progress";
                public static final String EXTRA_PROGRESS_INDETERMINATE = "android.progressIndeterminate";
                public static final String EXTRA_PROGRESS_MAX = "android.progressMax";
                public static final String EXTRA_REMOTE_INPUT_HISTORY = "android.remoteInputHistory";
                public static final String EXTRA_SELF_DISPLAY_NAME = "android.selfDisplayName";
                public static final String EXTRA_SHOW_CHRONOMETER = "android.showChronometer";
                public static final String EXTRA_SHOW_WHEN = "android.showWhen";
                public static final String EXTRA_SMALL_ICON = "android.icon";
                public static final String EXTRA_SUB_TEXT = "android.subText";
                public static final String EXTRA_SUMMARY_TEXT = "android.summaryText";
                public static final String EXTRA_TEMPLATE = "android.template";
                public static final String EXTRA_TEXT = "android.text";
                public static final String EXTRA_TEXT_LINES = "android.textLines";
                public static final String EXTRA_TITLE = "android.title";
                public static final String EXTRA_TITLE_BIG = "android.title.big";
                public static final int FLAG_AUTO_CANCEL = 16;
                public static final int FLAG_FOREGROUND_SERVICE = 64;
                public static final int FLAG_GROUP_SUMMARY = 512;

                @Deprecated
                public static final int FLAG_HIGH_PRIORITY = 128;
                public static final int FLAG_INSISTENT = 4;
                public static final int FLAG_LOCAL_ONLY = 256;
                public static final int FLAG_NO_CLEAR = 32;
                public static final int FLAG_ONGOING_EVENT = 2;
                public static final int FLAG_ONLY_ALERT_ONCE = 8;
                public static final int FLAG_SHOW_LIGHTS = 1;
                public static final int GROUP_ALERT_ALL = 0;
                public static final int GROUP_ALERT_CHILDREN = 2;
                public static final int GROUP_ALERT_SUMMARY = 1;
                public static final int PRIORITY_DEFAULT = 0;
                public static final int PRIORITY_HIGH = 1;
                public static final int PRIORITY_LOW = -1;
                public static final int PRIORITY_MAX = 2;
                public static final int PRIORITY_MIN = -2;
                public static final int STREAM_DEFAULT = -1;
                public static final int VISIBILITY_PRIVATE = 0;
                public static final int VISIBILITY_PUBLIC = 1;
                public static final int VISIBILITY_SECRET = -1;

                @Retention(RetentionPolicy.SOURCE)
                public @interface BadgeIconType {
                }

                public interface Extender {
                    Builder extend(Builder builder);
                }

                @Retention(RetentionPolicy.SOURCE)
                public @interface GroupAlertBehavior {
                }

                @Retention(RetentionPolicy.SOURCE)
                public @interface NotificationVisibility {
                }

                @Retention(RetentionPolicy.SOURCE)
                public @interface StreamType {
                }

/* 737 */       public static class Builder {
                    private static final int MAX_CHARSEQUENCE_LENGTH = 5120;
                    public ArrayList<Action> mActions;
                    int mBadgeIcon;
                    RemoteViews mBigContentView;
                    String mCategory;
                    String mChannelId;
                    int mColor;
                    boolean mColorized;
                    boolean mColorizedSet;
                    CharSequence mContentInfo;
                    PendingIntent mContentIntent;
                    CharSequence mContentText;
                    CharSequence mContentTitle;
                    RemoteViews mContentView;
                    public Context mContext;
                    Bundle mExtras;
                    PendingIntent mFullScreenIntent;
                    int mGroupAlertBehavior;
                    String mGroupKey;
                    boolean mGroupSummary;
                    RemoteViews mHeadsUpContentView;
                    ArrayList<Action> mInvisibleActions;
                    Bitmap mLargeIcon;
                    boolean mLocalOnly;
                    Notification mNotification;
                    int mNumber;

                    @Deprecated
                    public ArrayList<String> mPeople;
                    int mPriority;
                    int mProgress;
                    boolean mProgressIndeterminate;
                    int mProgressMax;
                    Notification mPublicVersion;
                    CharSequence[] mRemoteInputHistory;
                    String mShortcutId;
                    boolean mShowWhen;
                    String mSortKey;
                    Style mStyle;
                    CharSequence mSubText;
                    RemoteViews mTickerView;
                    long mTimeout;
                    boolean mUseChronometer;
                    int mVisibility;

/* 738 */           public Builder(Context context, String str) {
/* 674 */               this.mActions = new ArrayList<>();
/* 680 */               this.mInvisibleActions = new ArrayList<>();
/* 691 */               this.mShowWhen = true;
/* 702 */               this.mLocalOnly = false;
/* 707 */               this.mColor = 0;
/* 708 */               this.mVisibility = 0;
/* 714 */               this.mBadgeIcon = 0;
/* 717 */               this.mGroupAlertBehavior = 0;
/* 718 */               this.mNotification = new Notification();
/* 740 */               this.mContext = context;
/* 741 */               this.mChannelId = str;
/* 744 */               this.mNotification.when = System.currentTimeMillis();
/* 745 */               this.mNotification.audioStreamType = -1;
/* 746 */               this.mPriority = 0;
/* 747 */               this.mPeople = new ArrayList<>();
                    }

                    @Deprecated
/* 755 */           public Builder(Context context) {
/* 756 */               this(context, null);
                    }

/* 763 */           public Builder setWhen(long j) {
/* 764 */               this.mNotification.when = j;
                        return this;
                    }

/* 772 */           public Builder setShowWhen(boolean z) {
/* 773 */               this.mShowWhen = z;
                        return this;
                    }

/* 788 */           public Builder setUsesChronometer(boolean z) {
/* 789 */               this.mUseChronometer = z;
                        return this;
                    }

/* 800 */           public Builder setSmallIcon(int i) {
/* 801 */               this.mNotification.icon = i;
                        return this;
                    }

/* 815 */           public Builder setSmallIcon(int i, int i2) {
/* 816 */               Notification notification = this.mNotification;
                        notification.icon = i;
/* 817 */               notification.iconLevel = i2;
                        return this;
                    }

/* 824 */           public Builder setContentTitle(CharSequence charSequence) {
/* 825 */               this.mContentTitle = limitCharSequenceLength(charSequence);
                        return this;
                    }

/* 832 */           public Builder setContentText(CharSequence charSequence) {
/* 833 */               this.mContentText = limitCharSequenceLength(charSequence);
                        return this;
                    }

/* 846 */           public Builder setSubText(CharSequence charSequence) {
/* 847 */               this.mSubText = limitCharSequenceLength(charSequence);
                        return this;
                    }

/* 865 */           public Builder setRemoteInputHistory(CharSequence[] charSequenceArr) {
/* 866 */               this.mRemoteInputHistory = charSequenceArr;
                        return this;
                    }

/* 875 */           public Builder setNumber(int i) {
/* 876 */               this.mNumber = i;
                        return this;
                    }

/* 883 */           public Builder setContentInfo(CharSequence charSequence) {
/* 884 */               this.mContentInfo = limitCharSequenceLength(charSequence);
                        return this;
                    }

/* 892 */           public Builder setProgress(int i, int i2, boolean z) {
/* 893 */               this.mProgressMax = i;
/* 894 */               this.mProgress = i2;
/* 895 */               this.mProgressIndeterminate = z;
                        return this;
                    }

/* 902 */           public Builder setContent(RemoteViews remoteViews) {
/* 903 */               this.mNotification.contentView = remoteViews;
                        return this;
                    }

/* 915 */           public Builder setContentIntent(PendingIntent pendingIntent) {
/* 916 */               this.mContentIntent = pendingIntent;
                        return this;
                    }

/* 927 */           public Builder setDeleteIntent(PendingIntent pendingIntent) {
/* 928 */               this.mNotification.deleteIntent = pendingIntent;
                        return this;
                    }

/* 950 */           public Builder setFullScreenIntent(PendingIntent pendingIntent, boolean z) {
/* 951 */               this.mFullScreenIntent = pendingIntent;
/* 952 */               setFlag(128, z);
                        return this;
                    }

/* 961 */           public Builder setTicker(CharSequence charSequence) {
/* 962 */               this.mNotification.tickerText = limitCharSequenceLength(charSequence);
                        return this;
                    }

/* 972 */           public Builder setTicker(CharSequence charSequence, RemoteViews remoteViews) {
/* 973 */               this.mNotification.tickerText = limitCharSequenceLength(charSequence);
/* 974 */               this.mTickerView = remoteViews;
                        return this;
                    }

/* 981 */           public Builder setLargeIcon(Bitmap bitmap) {
/* 982 */               this.mLargeIcon = reduceLargeIconSize(bitmap);
                        return this;
                    }

/* 990 */           private Bitmap reduceLargeIconSize(Bitmap bitmap) {
/* 991 */               if (bitmap == null || Build.VERSION.SDK_INT >= 27) {
                            return bitmap;
                        }
/* 995 */               Resources resources = this.mContext.getResources();
/* 997 */               int dimensionPixelSize = resources.getDimensionPixelSize(R.dimen.compat_notification_large_icon_max_width);
/* 999 */               int dimensionPixelSize2 = resources.getDimensionPixelSize(R.dimen.compat_notification_large_icon_max_height);
/* 1000 */              if (bitmap.getWidth() <= dimensionPixelSize && bitmap.getHeight() <= dimensionPixelSize2) {
                            return bitmap;
                        }
                        double d = dimensionPixelSize;
/* 1005 */              double dMax = Math.max(1, bitmap.getWidth());
                        Double.isNaN(d);
                        Double.isNaN(dMax);
                        double d2 = d / dMax;
                        double d3 = dimensionPixelSize2;
/* 1006 */              double dMax2 = Math.max(1, bitmap.getHeight());
                        Double.isNaN(d3);
                        Double.isNaN(dMax2);
/* 1004 */              double dMin = Math.min(d2, d3 / dMax2);
/* 1009 */              double width = bitmap.getWidth();
                        Double.isNaN(width);
                        int iCeil = (int) Math.ceil(width * dMin);
/* 1010 */              double height = bitmap.getHeight();
                        Double.isNaN(height);
/* 1007 */              return Bitmap.createScaledBitmap(bitmap, iCeil, (int) Math.ceil(height * dMin), true);
                    }

/* 1022 */          public Builder setSound(Uri uri) {
/* 1023 */              Notification notification = this.mNotification;
                        notification.sound = uri;
/* 1024 */              notification.audioStreamType = -1;
/* 1025 */              if (Build.VERSION.SDK_INT >= 21) {
/* 1029 */                  this.mNotification.audioAttributes = new AudioAttributes.Builder().setContentType(4).setUsage(5).build();
                        }
                        return this;
                    }

/* 1045 */          public Builder setSound(Uri uri, int i) {
/* 1046 */              Notification notification = this.mNotification;
                        notification.sound = uri;
/* 1047 */              notification.audioStreamType = i;
/* 1048 */              if (Build.VERSION.SDK_INT >= 21) {
/* 1052 */                  this.mNotification.audioAttributes = new AudioAttributes.Builder().setContentType(4).setLegacyStreamType(i).build();
                        }
                        return this;
                    }

/* 1068 */          public Builder setVibrate(long[] jArr) {
/* 1069 */              this.mNotification.vibrate = jArr;
                        return this;
                    }

/* 1078 */          public Builder setLights(int i, int i2, int i3) {
/* 1079 */              Notification notification = this.mNotification;
                        notification.ledARGB = i;
/* 1080 */              notification.ledOnMS = i2;
/* 1081 */              notification.ledOffMS = i3;
/* 1082 */              int i4 = (notification.ledOnMS == 0 || this.mNotification.ledOffMS == 0) ? 0 : 1;
/* 1083 */              Notification notification2 = this.mNotification;
                        notification2.flags = i4 | (notification2.flags & (-2));
                        return this;
                    }

/* 1099 */          public Builder setOngoing(boolean z) {
/* 1100 */              setFlag(2, z);
                        return this;
                    }

/* 1122 */          public Builder setColorized(boolean z) {
/* 1123 */              this.mColorized = z;
/* 1124 */              this.mColorizedSet = true;
                        return this;
                    }

/* 1132 */          public Builder setOnlyAlertOnce(boolean z) {
/* 1133 */              setFlag(8, z);
                        return this;
                    }

/* 1143 */          public Builder setAutoCancel(boolean z) {
/* 1144 */              setFlag(16, z);
                        return this;
                    }

/* 1154 */          public Builder setLocalOnly(boolean z) {
/* 1155 */              this.mLocalOnly = z;
                        return this;
                    }

/* 1166 */          public Builder setCategory(String str) {
/* 1167 */              this.mCategory = str;
                        return this;
                    }

/* 1181 */          public Builder setDefaults(int i) {
/* 1182 */              Notification notification = this.mNotification;
                        notification.defaults = i;
                        if ((i & 4) != 0) {
/* 1184 */                  notification.flags |= 1;
                        }
                        return this;
                    }

/* 1190 */          private void setFlag(int i, boolean z) {
                        if (z) {
/* 1191 */                  Notification notification = this.mNotification;
                            notification.flags = i | notification.flags;
                        } else {
/* 1193 */                  Notification notification2 = this.mNotification;
                            notification2.flags = (i ^ (-1)) & notification2.flags;
                        }
                    }

/* 1214 */          public Builder setPriority(int i) {
/* 1215 */              this.mPriority = i;
                        return this;
                    }

/* 1241 */          public Builder addPerson(String str) {
/* 1242 */              this.mPeople.add(str);
                        return this;
                    }

/* 1257 */          public Builder setGroup(String str) {
/* 1258 */              this.mGroupKey = str;
                        return this;
                    }

/* 1269 */          public Builder setGroupSummary(boolean z) {
/* 1270 */              this.mGroupSummary = z;
                        return this;
                    }

/* 1286 */          public Builder setSortKey(String str) {
/* 1287 */              this.mSortKey = str;
                        return this;
                    }

/* 1299 */          public Builder addExtras(Bundle bundle) {
                        if (bundle != null) {
/* 1300 */                  Bundle bundle2 = this.mExtras;
                            if (bundle2 == null) {
/* 1301 */                      this.mExtras = new Bundle(bundle);
                            } else {
/* 1303 */                      bundle2.putAll(bundle);
                            }
                        }
                        return this;
                    }

/* 1321 */          public Builder setExtras(Bundle bundle) {
/* 1322 */              this.mExtras = bundle;
                        return this;
                    }

/* 1336 */          public Bundle getExtras() {
/* 1337 */              if (this.mExtras == null) {
/* 1338 */                  this.mExtras = new Bundle();
                        }
/* 1340 */              return this.mExtras;
                    }

/* 1359 */          public Builder addAction(int i, CharSequence charSequence, PendingIntent pendingIntent) {
/* 1360 */              this.mActions.add(new Action(i, charSequence, pendingIntent));
                        return this;
                    }

/* 1378 */          public Builder addAction(Action action) {
/* 1379 */              this.mActions.add(action);
                        return this;
                    }

/* 1394 */          public Builder addInvisibleAction(int i, CharSequence charSequence, PendingIntent pendingIntent) {
/* 1395 */              return addInvisibleAction(new Action(i, charSequence, pendingIntent));
                    }

/* 1407 */          public Builder addInvisibleAction(Action action) {
/* 1408 */              this.mInvisibleActions.add(action);
                        return this;
                    }

/* 1420 */          public Builder setStyle(Style style) {
/* 1421 */              if (this.mStyle != style) {
/* 1422 */                  this.mStyle = style;
/* 1423 */                  Style style2 = this.mStyle;
                            if (style2 != null) {
/* 1424 */                      style2.setBuilder(this);
                            }
                        }
                        return this;
                    }

/* 1437 */          public Builder setColor(int i) {
/* 1438 */              this.mColor = i;
                        return this;
                    }

/* 1449 */          public Builder setVisibility(int i) {
/* 1450 */              this.mVisibility = i;
                        return this;
                    }

/* 1462 */          public Builder setPublicVersion(Notification notification) {
/* 1463 */              this.mPublicVersion = notification;
                        return this;
                    }

/* 1473 */          public Builder setCustomContentView(RemoteViews remoteViews) {
/* 1474 */              this.mContentView = remoteViews;
                        return this;
                    }

/* 1486 */          public Builder setCustomBigContentView(RemoteViews remoteViews) {
/* 1487 */              this.mBigContentView = remoteViews;
                        return this;
                    }

/* 1499 */          public Builder setCustomHeadsUpContentView(RemoteViews remoteViews) {
/* 1500 */              this.mHeadsUpContentView = remoteViews;
                        return this;
                    }

/* 1509 */          public Builder setChannelId(String str) {
/* 1510 */              this.mChannelId = str;
                        return this;
                    }

/* 1518 */          public Builder setTimeoutAfter(long j) {
/* 1519 */              this.mTimeout = j;
                        return this;
                    }

/* 1534 */          public Builder setShortcutId(String str) {
/* 1535 */              this.mShortcutId = str;
                        return this;
                    }

/* 1548 */          public Builder setBadgeIconType(int i) {
/* 1549 */              this.mBadgeIcon = i;
                        return this;
                    }

/* 1563 */          public Builder setGroupAlertBehavior(int i) {
/* 1564 */              this.mGroupAlertBehavior = i;
                        return this;
                    }

/* 1572 */          public Builder extend(Extender extender) {
/* 1573 */              extender.extend(this);
                        return this;
                    }

                    @Deprecated
/* 1581 */          public Notification getNotification() {
/* 1582 */              return build();
                    }

/* 1589 */          public Notification build() {
/* 1590 */              return new NotificationCompatBuilder(this).build();
                    }

/* 1594 */          protected static CharSequence limitCharSequenceLength(CharSequence charSequence) {
                        return (charSequence != null && charSequence.length() > MAX_CHARSEQUENCE_LENGTH) ? charSequence.subSequence(0, MAX_CHARSEQUENCE_LENGTH) : charSequence;
                    }

/* 1605 */          public RemoteViews getContentView() {
/* 1606 */              return this.mContentView;
                    }

/* 1613 */          public RemoteViews getBigContentView() {
/* 1614 */              return this.mBigContentView;
                    }

/* 1621 */          public RemoteViews getHeadsUpContentView() {
/* 1622 */              return this.mHeadsUpContentView;
                    }

/* 1631 */          public long getWhenIfShowing() {
/* 1632 */              if (this.mShowWhen) {
                            return this.mNotification.when;
                        }
                        return 0L;
                    }

/* 1641 */          public int getPriority() {
/* 1642 */              return this.mPriority;
                    }

/* 1651 */          public int getColor() {
/* 1652 */              return this.mColor;
                    }
                }

/* 1672 */      public static abstract class Style {
                    CharSequence mBigContentTitle;
                    protected Builder mBuilder;
                    CharSequence mSummaryText;
                    boolean mSummaryTextSet = false;

                    private static float constrain(float f, float f2, float f3) {
                        if (f < f2) {
                            return f2;
                        }
                        return f > f3 ? f3 : f;
                    }

                    public void addCompatExtras(Bundle bundle) {
                    }

                    public void apply(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
                    }

                    public RemoteViews makeBigContentView(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
                        return null;
                    }

                    public RemoteViews makeContentView(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
                        return null;
                    }

                    public RemoteViews makeHeadsUpContentView(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
                        return null;
                    }

                    protected void restoreFromCompatExtras(Bundle bundle) {
                    }

/* 1673 */          public void setBuilder(Builder builder) {
/* 1674 */              if (this.mBuilder != builder) {
/* 1675 */                  this.mBuilder = builder;
/* 1676 */                  Builder builder2 = this.mBuilder;
                            if (builder2 != null) {
/* 1677 */                      builder2.setStyle(this);
                            }
                        }
                    }

/* 1683 */          public Notification build() {
/* 1684 */              Builder builder = this.mBuilder;
                        if (builder != null) {
/* 1685 */                  return builder.build();
                        }
                        return null;
                    }

                    /* JADX WARN: Code duplicated, block: B:68:0x01b2  */
                    /* JADX WARN: Code duplicated, block: B:73:0x01bb  */
                    /* JADX WARN: Code duplicated, block: B:77:0x01dd  */
                    /* JADX WARN: Code duplicated, block: B:82:0x020b  */
                    /* JADX WARN: Code duplicated, block: B:86:0x0222  */
                    /* JADX WARN: Code duplicated, block: B:87:0x0224  */
                    /* JADX WARN: Code duplicated, block: B:91:0x022e  */
/* 1746 */          public RemoteViews applyStandardTemplate(boolean z, int i, boolean z2) {
                        boolean z3;
                        boolean z4;
                        int i2;
/* 1747 */              Resources resources = this.mBuilder.mContext.getResources();
/* 1748 */              RemoteViews remoteViews = new RemoteViews(this.mBuilder.mContext.getPackageName(), i);
/* 1752 */              boolean z5 = this.mBuilder.getPriority() < -1;
/* 1753 */              if (Build.VERSION.SDK_INT >= 16 && Build.VERSION.SDK_INT < 21) {
                            if (z5) {
/* 1756 */                      remoteViews.setInt(R.id.notification_background, "setBackgroundResource", R.drawable.notification_bg_low);
/* 1758 */                      remoteViews.setInt(R.id.icon, "setBackgroundResource", R.drawable.notification_template_icon_low_bg);
                            } else {
/* 1761 */                      remoteViews.setInt(R.id.notification_background, "setBackgroundResource", R.drawable.notification_bg);
/* 1763 */                      remoteViews.setInt(R.id.icon, "setBackgroundResource", R.drawable.notification_template_icon_bg);
                            }
                        }
/* 1768 */              if (this.mBuilder.mLargeIcon != null) {
/* 1771 */                  if (Build.VERSION.SDK_INT >= 16) {
/* 1772 */                      remoteViews.setViewVisibility(R.id.icon, 0);
/* 1773 */                      remoteViews.setImageViewBitmap(R.id.icon, this.mBuilder.mLargeIcon);
                            } else {
/* 1775 */                      remoteViews.setViewVisibility(R.id.icon, 8);
                            }
/* 1777 */                  if (z && this.mBuilder.mNotification.icon != 0) {
/* 1778 */                      int dimensionPixelSize = resources.getDimensionPixelSize(R.dimen.notification_right_icon_size);
/* 1780 */                      int dimensionPixelSize2 = dimensionPixelSize - (resources.getDimensionPixelSize(R.dimen.notification_small_icon_background_padding) * 2);
/* 1782 */                      if (Build.VERSION.SDK_INT >= 21) {
/* 1788 */                          remoteViews.setImageViewBitmap(R.id.right_icon, createIconWithBackground(this.mBuilder.mNotification.icon, dimensionPixelSize, dimensionPixelSize2, this.mBuilder.getColor()));
                                } else {
/* 1790 */                          remoteViews.setImageViewBitmap(R.id.right_icon, createColoredBitmap(this.mBuilder.mNotification.icon, -1));
                                }
/* 1793 */                      remoteViews.setViewVisibility(R.id.right_icon, 0);
                            }
                        } else if (z && this.mBuilder.mNotification.icon != 0) {
/* 1796 */                  remoteViews.setViewVisibility(R.id.icon, 0);
/* 1797 */                  if (Build.VERSION.SDK_INT >= 21) {
/* 1808 */                      remoteViews.setImageViewBitmap(R.id.icon, createIconWithBackground(this.mBuilder.mNotification.icon, resources.getDimensionPixelSize(R.dimen.notification_large_icon_width) - resources.getDimensionPixelSize(R.dimen.notification_big_circle_margin), resources.getDimensionPixelSize(R.dimen.notification_small_icon_size_as_large), this.mBuilder.getColor()));
                            } else {
/* 1810 */                      remoteViews.setImageViewBitmap(R.id.icon, createColoredBitmap(this.mBuilder.mNotification.icon, -1));
                            }
                        }
/* 1814 */              if (this.mBuilder.mContentTitle != null) {
/* 1815 */                  remoteViews.setTextViewText(R.id.title, this.mBuilder.mContentTitle);
                        }
/* 1817 */              if (this.mBuilder.mContentText != null) {
/* 1818 */                  remoteViews.setTextViewText(R.id.text, this.mBuilder.mContentText);
                            z3 = true;
                        } else {
                            z3 = false;
                        }
/* 1822 */              boolean z6 = Build.VERSION.SDK_INT < 21 && this.mBuilder.mLargeIcon != null;
/* 1823 */              if (this.mBuilder.mContentInfo != null) {
/* 1824 */                  remoteViews.setTextViewText(R.id.info, this.mBuilder.mContentInfo);
/* 1825 */                  remoteViews.setViewVisibility(R.id.info, 0);
                        } else {
/* 1828 */                  if (this.mBuilder.mNumber > 0) {
/* 1831 */                      if (this.mBuilder.mNumber > resources.getInteger(R.integer.status_bar_notification_info_maxnum)) {
/* 1832 */                          remoteViews.setTextViewText(R.id.info, resources.getString(R.string.status_bar_notification_info_overflow));
                                } else {
/* 1836 */                          remoteViews.setTextViewText(R.id.info, NumberFormat.getIntegerInstance().format(this.mBuilder.mNumber));
                                }
/* 1838 */                      remoteViews.setViewVisibility(R.id.info, 0);
                            } else {
/* 1842 */                      remoteViews.setViewVisibility(R.id.info, 8);
                            }
/* 1846 */                  if (this.mBuilder.mSubText != null || Build.VERSION.SDK_INT < 16) {
                                z4 = false;
                            } else {
/* 1847 */                      remoteViews.setTextViewText(R.id.text, this.mBuilder.mSubText);
/* 1848 */                      if (this.mBuilder.mContentText != null) {
/* 1849 */                          remoteViews.setTextViewText(R.id.text2, this.mBuilder.mContentText);
/* 1850 */                          remoteViews.setViewVisibility(R.id.text2, 0);
                                    z4 = true;
                                } else {
/* 1853 */                          remoteViews.setViewVisibility(R.id.text2, 8);
                                    z4 = false;
                                }
                            }
/* 1859 */                  if (z4 && Build.VERSION.SDK_INT >= 16) {
                                if (z2) {
/* 1864 */                          remoteViews.setTextViewTextSize(R.id.text, 0, resources.getDimensionPixelSize(R.dimen.notification_subtext_size));
                                }
/* 1868 */                      remoteViews.setViewPadding(R.id.line1, 0, 0, 0, 0);
                            }
                            if (this.mBuilder.getWhenIfShowing() != 0) {
/* 1872 */                      if (!this.mBuilder.mUseChronometer && Build.VERSION.SDK_INT >= 16) {
/* 1873 */                          remoteViews.setViewVisibility(R.id.chronometer, 0);
/* 1874 */                          remoteViews.setLong(R.id.chronometer, "setBase", this.mBuilder.getWhenIfShowing() + (SystemClock.elapsedRealtime() - System.currentTimeMillis()));
/* 1877 */                          remoteViews.setBoolean(R.id.chronometer, "setStarted", true);
                                } else {
/* 1879 */                          remoteViews.setViewVisibility(R.id.time, 0);
/* 1880 */                          remoteViews.setLong(R.id.time, "setTime", this.mBuilder.getWhenIfShowing());
                                }
                                z6 = true;
                            }
/* 1884 */                  int i3 = R.id.right_side;
                            if (z6) {
                                i2 = 0;
                            } else {
                                i2 = 8;
                            }
                            remoteViews.setViewVisibility(i3, i2);
/* 1885 */                  remoteViews.setViewVisibility(R.id.line3, z3 ? 0 : 8);
                            return remoteViews;
                        }
                        z3 = true;
                        z6 = true;
/* 1846 */              if (this.mBuilder.mSubText != null) {
                            z4 = false;
                        } else {
                            z4 = false;
                        }
                        if (z4) {
                            if (z2) {
/* 1864 */                      remoteViews.setTextViewTextSize(R.id.text, 0, resources.getDimensionPixelSize(R.dimen.notification_subtext_size));
                            }
/* 1868 */                  remoteViews.setViewPadding(R.id.line1, 0, 0, 0, 0);
                        }
                        if (this.mBuilder.getWhenIfShowing() != 0) {
/* 1872 */                  if (!this.mBuilder.mUseChronometer) {
/* 1879 */                      remoteViews.setViewVisibility(R.id.time, 0);
/* 1880 */                      remoteViews.setLong(R.id.time, "setTime", this.mBuilder.getWhenIfShowing());
                            } else {
/* 1879 */                      remoteViews.setViewVisibility(R.id.time, 0);
/* 1880 */                      remoteViews.setLong(R.id.time, "setTime", this.mBuilder.getWhenIfShowing());
                            }
                            z6 = true;
                        }
/* 1884 */              int i4 = R.id.right_side;
                        if (z6) {
                            i2 = 0;
                        } else {
                            i2 = 8;
                        }
                        remoteViews.setViewVisibility(i4, i2);
/* 1885 */              remoteViews.setViewVisibility(R.id.line3, z3 ? 0 : 8);
                        return remoteViews;
                    }

/* 1893 */          public Bitmap createColoredBitmap(int i, int i2) {
/* 1894 */              return createColoredBitmap(i, i2, 0);
                    }

/* 1897 */          private Bitmap createColoredBitmap(int i, int i2, int i3) {
/* 1898 */              Drawable drawable = this.mBuilder.mContext.getResources().getDrawable(i);
/* 1899 */              int intrinsicWidth = i3 == 0 ? drawable.getIntrinsicWidth() : i3;
                        if (i3 == 0) {
/* 1900 */                  i3 = drawable.getIntrinsicHeight();
                        }
/* 1901 */              Bitmap bitmapCreateBitmap = Bitmap.createBitmap(intrinsicWidth, i3, Bitmap.Config.ARGB_8888);
/* 1902 */              drawable.setBounds(0, 0, intrinsicWidth, i3);
                        if (i2 != 0) {
/* 1904 */                  drawable.mutate().setColorFilter(new PorterDuffColorFilter(i2, PorterDuff.Mode.SRC_IN));
                        }
/* 1908 */              drawable.draw(new Canvas(bitmapCreateBitmap));
                        return bitmapCreateBitmap;
                    }

/* 1913 */          private Bitmap createIconWithBackground(int i, int i2, int i3, int i4) {
/* 1914 */              int i5 = R.drawable.notification_icon_background;
                        if (i4 == 0) {
                            i4 = 0;
                        }
                        Bitmap bitmapCreateColoredBitmap = createColoredBitmap(i5, i4, i2);
/* 1916 */              Canvas canvas = new Canvas(bitmapCreateColoredBitmap);
/* 1917 */              Drawable drawableMutate = this.mBuilder.mContext.getResources().getDrawable(i).mutate();
/* 1918 */              drawableMutate.setFilterBitmap(true);
/* 1919 */              int i6 = (i2 - i3) / 2;
                        int i7 = i3 + i6;
/* 1920 */              drawableMutate.setBounds(i6, i6, i7, i7);
/* 1921 */              drawableMutate.setColorFilter(new PorterDuffColorFilter(-1, PorterDuff.Mode.SRC_ATOP));
/* 1922 */              drawableMutate.draw(canvas);
                        return bitmapCreateColoredBitmap;
                    }

/* 1933 */          public void buildIntoRemoteViews(RemoteViews remoteViews, RemoteViews remoteViews2) {
/* 1934 */              hideNormalContent(remoteViews);
/* 1935 */              remoteViews.removeAllViews(R.id.notification_main_column);
/* 1936 */              remoteViews.addView(R.id.notification_main_column, remoteViews2.clone());
/* 1937 */              remoteViews.setViewVisibility(R.id.notification_main_column, 0);
/* 1938 */              if (Build.VERSION.SDK_INT >= 21) {
/* 1940 */                  remoteViews.setViewPadding(R.id.notification_main_column_container, 0, calculateTopPadding(), 0, 0);
                        }
                    }

/* 1945 */          private void hideNormalContent(RemoteViews remoteViews) {
/* 1946 */              remoteViews.setViewVisibility(R.id.title, 8);
/* 1947 */              remoteViews.setViewVisibility(R.id.text2, 8);
/* 1948 */              remoteViews.setViewVisibility(R.id.text, 8);
                    }

/* 1951 */          private int calculateTopPadding() {
/* 1952 */              Resources resources = this.mBuilder.mContext.getResources();
/* 1953 */              int dimensionPixelSize = resources.getDimensionPixelSize(R.dimen.notification_top_pad);
/* 1954 */              int dimensionPixelSize2 = resources.getDimensionPixelSize(R.dimen.notification_top_pad_large_text);
/* 1957 */              float fConstrain = (constrain(resources.getConfiguration().fontScale, 1.0f, 1.3f) - 1.0f) / 0.29999995f;
/* 1961 */              return Math.round(((1.0f - fConstrain) * dimensionPixelSize) + (fConstrain * dimensionPixelSize2));
                    }
                }

/* 1992 */      public static class BigPictureStyle extends Style {
                    private Bitmap mBigLargeIcon;
                    private boolean mBigLargeIconSet;
                    private Bitmap mPicture;

/* 1993 */          public BigPictureStyle() {
                    }

/* 1996 */          public BigPictureStyle(Builder builder) {
/* 1998 */              setBuilder(builder);
                    }

/* 2005 */          public BigPictureStyle setBigContentTitle(CharSequence charSequence) {
/* 2006 */              this.mBigContentTitle = Builder.limitCharSequenceLength(charSequence);
                        return this;
                    }

/* 2013 */          public BigPictureStyle setSummaryText(CharSequence charSequence) {
/* 2014 */              this.mSummaryText = Builder.limitCharSequenceLength(charSequence);
/* 2015 */              this.mSummaryTextSet = true;
                        return this;
                    }

/* 2022 */          public BigPictureStyle bigPicture(Bitmap bitmap) {
/* 2023 */              this.mPicture = bitmap;
                        return this;
                    }

/* 2030 */          public BigPictureStyle bigLargeIcon(Bitmap bitmap) {
/* 2031 */              this.mBigLargeIcon = bitmap;
/* 2032 */              this.mBigLargeIconSet = true;
                        return this;
                    }

                    @Override // androidx.core.app.NotificationCompat.Style
/* 2041 */          public void apply(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
/* 2042 */              if (Build.VERSION.SDK_INT >= 16) {
/* 2046 */                  Notification.BigPictureStyle bigPictureStyleBigPicture = new Notification.BigPictureStyle(notificationBuilderWithBuilderAccessor.getBuilder()).setBigContentTitle(this.mBigContentTitle).bigPicture(this.mPicture);
/* 2047 */                  if (this.mBigLargeIconSet) {
/* 2048 */                      bigPictureStyleBigPicture.bigLargeIcon(this.mBigLargeIcon);
                            }
/* 2050 */                  if (this.mSummaryTextSet) {
/* 2051 */                      bigPictureStyleBigPicture.setSummaryText(this.mSummaryText);
                            }
                        }
                    }
                }

/* 2079 */      public static class BigTextStyle extends Style {
                    private CharSequence mBigText;

/* 2080 */          public BigTextStyle() {
                    }

/* 2083 */          public BigTextStyle(Builder builder) {
/* 2085 */              setBuilder(builder);
                    }

/* 2092 */          public BigTextStyle setBigContentTitle(CharSequence charSequence) {
/* 2093 */              this.mBigContentTitle = Builder.limitCharSequenceLength(charSequence);
                        return this;
                    }

/* 2100 */          public BigTextStyle setSummaryText(CharSequence charSequence) {
/* 2101 */              this.mSummaryText = Builder.limitCharSequenceLength(charSequence);
/* 2102 */              this.mSummaryTextSet = true;
                        return this;
                    }

/* 2110 */          public BigTextStyle bigText(CharSequence charSequence) {
/* 2111 */              this.mBigText = Builder.limitCharSequenceLength(charSequence);
                        return this;
                    }

                    @Override // androidx.core.app.NotificationCompat.Style
/* 2120 */          public void apply(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
/* 2121 */              if (Build.VERSION.SDK_INT >= 16) {
/* 2125 */                  Notification.BigTextStyle bigTextStyleBigText = new Notification.BigTextStyle(notificationBuilderWithBuilderAccessor.getBuilder()).setBigContentTitle(this.mBigContentTitle).bigText(this.mBigText);
/* 2126 */                  if (this.mSummaryTextSet) {
/* 2127 */                      bigTextStyleBigText.setSummaryText(this.mSummaryText);
                            }
                        }
                    }
                }

/* 2177 */      public static class MessagingStyle extends Style {
                    public static final int MAXIMUM_RETAINED_MESSAGES = 25;
                    private CharSequence mConversationTitle;
                    private Boolean mIsGroupConversation;
                    private final List<Message> mMessages = new ArrayList();
                    private Person mUser;

/* 2178 */          private MessagingStyle() {
                    }

                    @Deprecated
/* 2188 */          public MessagingStyle(CharSequence charSequence) {
/* 2190 */              this.mUser = new Person.Builder().setName(charSequence).build();
                    }

/* 2200 */          public MessagingStyle(Person person) {
/* 2202 */              if (TextUtils.isEmpty(person.getName())) {
/* 2203 */                  throw new IllegalArgumentException("User's name must not be empty.");
                        }
/* 2205 */              this.mUser = person;
                    }

                    @Deprecated
/* 2214 */          public CharSequence getUserDisplayName() {
/* 2215 */              return this.mUser.getName();
                    }

/* 2219 */          public Person getUser() {
/* 2220 */              return this.mUser;
                    }

/* 2236 */          public MessagingStyle setConversationTitle(CharSequence charSequence) {
/* 2237 */              this.mConversationTitle = charSequence;
                        return this;
                    }

/* 2245 */          public CharSequence getConversationTitle() {
/* 2246 */              return this.mConversationTitle;
                    }

                    @Deprecated
/* 2268 */          public MessagingStyle addMessage(CharSequence charSequence, long j, CharSequence charSequence2) {
/* 2269 */              this.mMessages.add(new Message(charSequence, j, new Person.Builder().setName(charSequence2).build()));
/* 2271 */              if (this.mMessages.size() > 25) {
/* 2272 */                  this.mMessages.remove(0);
                        }
                        return this;
                    }

/* 2285 */          public MessagingStyle addMessage(CharSequence charSequence, long j, Person person) {
/* 2286 */              addMessage(new Message(charSequence, j, person));
                        return this;
                    }

/* 2297 */          public MessagingStyle addMessage(Message message) {
/* 2298 */              this.mMessages.add(message);
/* 2299 */              if (this.mMessages.size() > 25) {
/* 2300 */                  this.mMessages.remove(0);
                        }
                        return this;
                    }

/* 2308 */          public List<Message> getMessages() {
/* 2309 */              return this.mMessages;
                    }

/* 2318 */          public MessagingStyle setGroupConversation(boolean z) {
/* 2319 */              this.mIsGroupConversation = Boolean.valueOf(z);
                        return this;
                    }

/* 2340 */          public boolean isGroupConversation() {
/* 2341 */              if (this.mBuilder != null && this.mBuilder.mContext.getApplicationInfo().targetSdkVersion < 28 && this.mIsGroupConversation == null) {
                            return this.mConversationTitle != null;
                        }
/* 2349 */              Boolean bool = this.mIsGroupConversation;
                        if (bool != null) {
                            return bool.booleanValue();
                        }
                        return false;
                    }

/* 2363 */          public static MessagingStyle extractMessagingStyleFromNotification(Notification notification) {
/* 2364 */              Bundle extras = NotificationCompat.getExtras(notification);
/* 2366 */              if (extras != null && !extras.containsKey(NotificationCompat.EXTRA_SELF_DISPLAY_NAME) && !extras.containsKey(NotificationCompat.EXTRA_MESSAGING_STYLE_USER)) {
                            return null;
                        }
                        try {
/* 2372 */                  MessagingStyle messagingStyle = new MessagingStyle();
/* 2373 */                  messagingStyle.restoreFromCompatExtras(extras);
                            return messagingStyle;
                        } catch (ClassCastException unused) {
                            return null;
                        }
                    }

                    @Override // androidx.core.app.NotificationCompat.Style
/* 2389 */          public void apply(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
                        CharSequence text;
                        Notification.MessagingStyle messagingStyle;
                        Notification.MessagingStyle.Message message;
/* 2390 */              setGroupConversation(isGroupConversation());
/* 2392 */              if (Build.VERSION.SDK_INT >= 24) {
/* 2394 */                  if (Build.VERSION.SDK_INT >= 28) {
/* 2395 */                      messagingStyle = new Notification.MessagingStyle(this.mUser.toAndroidPerson());
                            } else {
/* 2397 */                      messagingStyle = new Notification.MessagingStyle(this.mUser.getName());
                            }
/* 2406 */                  if (this.mIsGroupConversation.booleanValue() || Build.VERSION.SDK_INT >= 28) {
/* 2408 */                      messagingStyle.setConversationTitle(this.mConversationTitle);
                            }
/* 2413 */                  if (Build.VERSION.SDK_INT >= 28) {
/* 2414 */                      messagingStyle.setGroupConversation(this.mIsGroupConversation.booleanValue());
                            }
                            for (Message message2 : this.mMessages) {
/* 2421 */                      if (Build.VERSION.SDK_INT >= 28) {
/* 2422 */                          Person person = message2.getPerson();
/* 2423 */                          message = new Notification.MessagingStyle.Message(message2.getText(), message2.getTimestamp(), person == null ? null : person.toAndroidPerson());
                                } else {
/* 2434 */                          message = new Notification.MessagingStyle.Message(message2.getText(), message2.getTimestamp(), message2.getPerson() != null ? message2.getPerson().getName() : null);
                                }
/* 2438 */                      if (message2.getDataMimeType() != null) {
/* 2439 */                          message.setData(message2.getDataMimeType(), message2.getDataUri());
                                }
/* 2442 */                      messagingStyle.addMessage(message);
                            }
/* 2444 */                  messagingStyle.setBuilder(notificationBuilderWithBuilderAccessor.getBuilder());
                            return;
                        }
/* 2446 */              Message messageFindLatestIncomingMessage = findLatestIncomingMessage();
/* 2448 */              if (this.mConversationTitle != null && this.mIsGroupConversation.booleanValue()) {
/* 2449 */                  notificationBuilderWithBuilderAccessor.getBuilder().setContentTitle(this.mConversationTitle);
                        } else if (messageFindLatestIncomingMessage != null) {
/* 2451 */                  notificationBuilderWithBuilderAccessor.getBuilder().setContentTitle("");
/* 2452 */                  if (messageFindLatestIncomingMessage.getPerson() != null) {
/* 2453 */                      notificationBuilderWithBuilderAccessor.getBuilder().setContentTitle(messageFindLatestIncomingMessage.getPerson().getName());
                            }
                        }
                        if (messageFindLatestIncomingMessage != null) {
/* 2459 */                  Notification.Builder builder = notificationBuilderWithBuilderAccessor.getBuilder();
                            if (this.mConversationTitle != null) {
/* 2460 */                      text = makeMessageLine(messageFindLatestIncomingMessage);
                            } else {
/* 2461 */                      text = messageFindLatestIncomingMessage.getText();
                            }
/* 2459 */                  builder.setContentText(text);
                        }
/* 2464 */              if (Build.VERSION.SDK_INT >= 16) {
/* 2465 */                  SpannableStringBuilder spannableStringBuilder = new SpannableStringBuilder();
/* 2466 */                  boolean z = this.mConversationTitle != null || hasMessagesWithoutSender();
                            for (int size = this.mMessages.size() - 1; size >= 0; size--) {
/* 2469 */                      Message message3 = this.mMessages.get(size);
/* 2471 */                      CharSequence charSequenceMakeMessageLine = z ? makeMessageLine(message3) : message3.getText();
/* 2472 */                      if (size != this.mMessages.size() - 1) {
/* 2473 */                          spannableStringBuilder.insert(0, (CharSequence) "\n");
                                }
/* 2475 */                      spannableStringBuilder.insert(0, charSequenceMakeMessageLine);
                            }
/* 2479 */                  new Notification.BigTextStyle(notificationBuilderWithBuilderAccessor.getBuilder()).setBigContentTitle(null).bigText(spannableStringBuilder);
                        }
                    }

/* 2485 */          private Message findLatestIncomingMessage() {
                        for (int size = this.mMessages.size() - 1; size >= 0; size--) {
/* 2487 */                  Message message = this.mMessages.get(size);
/* 2489 */                  if (message.getPerson() != null && !TextUtils.isEmpty(message.getPerson().getName())) {
                                return message;
                            }
                        }
/* 2494 */              if (this.mMessages.isEmpty()) {
                            return null;
                        }
/* 2496 */              List<Message> list = this.mMessages;
                        return list.get(list.size() - 1);
                    }

/* 2501 */          private boolean hasMessagesWithoutSender() {
                        for (int size = this.mMessages.size() - 1; size >= 0; size--) {
/* 2503 */                  Message message = this.mMessages.get(size);
/* 2504 */                  if (message.getPerson() != null && message.getPerson().getName() == null) {
                                return true;
                            }
                        }
                        return false;
                    }

/* 2511 */          private CharSequence makeMessageLine(Message message) {
/* 2512 */              BidiFormatter bidiFormatter = BidiFormatter.getInstance();
/* 2513 */              SpannableStringBuilder spannableStringBuilder = new SpannableStringBuilder();
/* 2514 */              boolean z = Build.VERSION.SDK_INT >= 21;
                        int color = z ? ViewCompat.MEASURED_STATE_MASK : -1;
/* 2517 */              CharSequence name = message.getPerson() == null ? "" : message.getPerson().getName();
/* 2518 */              if (TextUtils.isEmpty(name)) {
/* 2519 */                  name = this.mUser.getName();
/* 2520 */                  if (z && this.mBuilder.getColor() != 0) {
/* 2521 */                      color = this.mBuilder.getColor();
                            }
                        }
/* 2524 */              CharSequence charSequenceUnicodeWrap = bidiFormatter.unicodeWrap(name);
/* 2525 */              spannableStringBuilder.append(charSequenceUnicodeWrap);
/* 2526 */              spannableStringBuilder.setSpan(makeFontColorSpan(color), spannableStringBuilder.length() - charSequenceUnicodeWrap.length(), spannableStringBuilder.length(), 33);
/* 2531 */              spannableStringBuilder.append((CharSequence) "  ").append(bidiFormatter.unicodeWrap(message.getText() != null ? message.getText() : ""));
                        return spannableStringBuilder;
                    }

/* 2536 */          private TextAppearanceSpan makeFontColorSpan(int i) {
/* 2537 */              return new TextAppearanceSpan(null, 0, 0, ColorStateList.valueOf(i), null);
                    }

                    @Override // androidx.core.app.NotificationCompat.Style
/* 2541 */          public void addCompatExtras(Bundle bundle) {
/* 2542 */              super.addCompatExtras(bundle);
/* 2543 */              bundle.putCharSequence(NotificationCompat.EXTRA_SELF_DISPLAY_NAME, this.mUser.getName());
/* 2544 */              bundle.putBundle(NotificationCompat.EXTRA_MESSAGING_STYLE_USER, this.mUser.toBundle());
/* 2546 */              bundle.putCharSequence(NotificationCompat.EXTRA_HIDDEN_CONVERSATION_TITLE, this.mConversationTitle);
/* 2547 */              if (this.mConversationTitle != null && this.mIsGroupConversation.booleanValue()) {
/* 2548 */                  bundle.putCharSequence(NotificationCompat.EXTRA_CONVERSATION_TITLE, this.mConversationTitle);
                        }
/* 2550 */              if (!this.mMessages.isEmpty()) {
/* 2551 */                  bundle.putParcelableArray(NotificationCompat.EXTRA_MESSAGES, Message.getBundleArrayForMessages(this.mMessages));
                        }
/* 2554 */              Boolean bool = this.mIsGroupConversation;
                        if (bool != null) {
/* 2555 */                  bundle.putBoolean(NotificationCompat.EXTRA_IS_GROUP_CONVERSATION, bool.booleanValue());
                        }
                    }

                    @Override // androidx.core.app.NotificationCompat.Style
/* 2564 */          protected void restoreFromCompatExtras(Bundle bundle) {
/* 2565 */              this.mMessages.clear();
/* 2567 */              if (bundle.containsKey(NotificationCompat.EXTRA_MESSAGING_STYLE_USER)) {
/* 2569 */                  this.mUser = Person.fromBundle(bundle.getBundle(NotificationCompat.EXTRA_MESSAGING_STYLE_USER));
                        } else {
/* 2574 */                  this.mUser = new Person.Builder().setName(bundle.getString(NotificationCompat.EXTRA_SELF_DISPLAY_NAME)).build();
                        }
/* 2577 */              this.mConversationTitle = bundle.getCharSequence(NotificationCompat.EXTRA_CONVERSATION_TITLE);
/* 2578 */              if (this.mConversationTitle == null) {
/* 2579 */                  this.mConversationTitle = bundle.getCharSequence(NotificationCompat.EXTRA_HIDDEN_CONVERSATION_TITLE);
                        }
/* 2581 */              Parcelable[] parcelableArray = bundle.getParcelableArray(NotificationCompat.EXTRA_MESSAGES);
                        if (parcelableArray != null) {
/* 2583 */                  this.mMessages.addAll(Message.getMessagesFromBundleArray(parcelableArray));
                        }
/* 2585 */              if (bundle.containsKey(NotificationCompat.EXTRA_IS_GROUP_CONVERSATION)) {
/* 2586 */                  this.mIsGroupConversation = Boolean.valueOf(bundle.getBoolean(NotificationCompat.EXTRA_IS_GROUP_CONVERSATION));
                        }
                    }

/* 2617 */          public static final class Message {
                        static final String KEY_DATA_MIME_TYPE = "type";
                        static final String KEY_DATA_URI = "uri";
                        static final String KEY_EXTRAS_BUNDLE = "extras";
                        static final String KEY_NOTIFICATION_PERSON = "sender_person";
                        static final String KEY_PERSON = "person";
                        static final String KEY_SENDER = "sender";
                        static final String KEY_TEXT = "text";
                        static final String KEY_TIMESTAMP = "time";
                        private String mDataMimeType;
                        private Uri mDataUri;
                        private Bundle mExtras;
                        private final Person mPerson;
                        private final CharSequence mText;
                        private final long mTimestamp;

/* 2618 */              public Message(CharSequence charSequence, long j, Person person) {
/* 2604 */                  this.mExtras = new Bundle();
/* 2620 */                  this.mText = charSequence;
/* 2621 */                  this.mTimestamp = j;
/* 2622 */                  this.mPerson = person;
                        }

                        @Deprecated
/* 2639 */              public Message(CharSequence charSequence, long j, CharSequence charSequence2) {
/* 2640 */                  this(charSequence, j, new Person.Builder().setName(charSequence2).build());
                        }

/* 2672 */              public Message setData(String str, Uri uri) {
/* 2673 */                  this.mDataMimeType = str;
/* 2674 */                  this.mDataUri = uri;
                            return this;
                        }

/* 2683 */              public CharSequence getText() {
/* 2684 */                  return this.mText;
                        }

/* 2688 */              public long getTimestamp() {
/* 2689 */                  return this.mTimestamp;
                        }

/* 2694 */              public Bundle getExtras() {
/* 2695 */                  return this.mExtras;
                        }

                        @Deprecated
/* 2705 */              public CharSequence getSender() {
/* 2706 */                  Person person = this.mPerson;
                            if (person == null) {
                                return null;
                            }
                            return person.getName();
                        }

/* 2711 */              public Person getPerson() {
/* 2712 */                  return this.mPerson;
                        }

/* 2717 */              public String getDataMimeType() {
/* 2718 */                  return this.mDataMimeType;
                        }

/* 2726 */              public Uri getDataUri() {
/* 2727 */                  return this.mDataUri;
                        }

/* 2730 */              private Bundle toBundle() {
/* 2731 */                  Bundle bundle = new Bundle();
/* 2732 */                  CharSequence charSequence = this.mText;
                            if (charSequence != null) {
/* 2733 */                      bundle.putCharSequence(KEY_TEXT, charSequence);
                            }
/* 2735 */                  bundle.putLong(KEY_TIMESTAMP, this.mTimestamp);
/* 2736 */                  Person person = this.mPerson;
                            if (person != null) {
/* 2739 */                      bundle.putCharSequence(KEY_SENDER, person.getName());
/* 2742 */                      if (Build.VERSION.SDK_INT >= 28) {
/* 2743 */                          bundle.putParcelable(KEY_NOTIFICATION_PERSON, this.mPerson.toAndroidPerson());
                                } else {
/* 2745 */                          bundle.putBundle(KEY_PERSON, this.mPerson.toBundle());
                                }
                            }
/* 2748 */                  String str = this.mDataMimeType;
                            if (str != null) {
/* 2749 */                      bundle.putString(KEY_DATA_MIME_TYPE, str);
                            }
/* 2751 */                  Uri uri = this.mDataUri;
                            if (uri != null) {
/* 2752 */                      bundle.putParcelable(KEY_DATA_URI, uri);
                            }
/* 2754 */                  Bundle bundle2 = this.mExtras;
                            if (bundle2 != null) {
/* 2755 */                      bundle.putBundle(KEY_EXTRAS_BUNDLE, bundle2);
                            }
                            return bundle;
                        }

/* 2761 */              static Bundle[] getBundleArrayForMessages(List<Message> list) {
/* 2762 */                  Bundle[] bundleArr = new Bundle[list.size()];
/* 2763 */                  int size = list.size();
                            for (int i = 0; i < size; i++) {
/* 2765 */                      bundleArr[i] = list.get(i).toBundle();
                            }
                            return bundleArr;
                        }

/* 2771 */              static List<Message> getMessagesFromBundleArray(Parcelable[] parcelableArr) {
                            Message messageFromBundle;
/* 2772 */                  ArrayList arrayList = new ArrayList(parcelableArr.length);
/* 2773 */                  for (int i = 0; i < parcelableArr.length; i++) {
/* 2774 */                      if ((parcelableArr[i] instanceof Bundle) && (messageFromBundle = getMessageFromBundle((Bundle) parcelableArr[i])) != null) {
/* 2777 */                          arrayList.add(messageFromBundle);
                                }
                            }
                            return arrayList;
                        }

/* 2786 */              static Message getMessageFromBundle(Bundle bundle) {
                            Person personBuild;
                            try {
/* 2787 */                      if (bundle.containsKey(KEY_TEXT) && bundle.containsKey(KEY_TIMESTAMP)) {
/* 2792 */                          if (bundle.containsKey(KEY_PERSON)) {
/* 2794 */                              personBuild = Person.fromBundle(bundle.getBundle(KEY_PERSON));
                                    } else if (bundle.containsKey(KEY_NOTIFICATION_PERSON) && Build.VERSION.SDK_INT >= 28) {
/* 2798 */                              personBuild = Person.fromAndroidPerson((android.app.Person) bundle.getParcelable(KEY_NOTIFICATION_PERSON));
                                    } else {
/* 2804 */                              personBuild = bundle.containsKey(KEY_SENDER) ? new Person.Builder().setName(bundle.getCharSequence(KEY_SENDER)).build() : null;
                                    }
/* 2807 */                          Message message = new Message(bundle.getCharSequence(KEY_TEXT), bundle.getLong(KEY_TIMESTAMP), personBuild);
/* 2812 */                          if (bundle.containsKey(KEY_DATA_MIME_TYPE) && bundle.containsKey(KEY_DATA_URI)) {
/* 2814 */                              message.setData(bundle.getString(KEY_DATA_MIME_TYPE), (Uri) bundle.getParcelable(KEY_DATA_URI));
                                    }
/* 2817 */                          if (bundle.containsKey(KEY_EXTRAS_BUNDLE)) {
/* 2818 */                              message.getExtras().putAll(bundle.getBundle(KEY_EXTRAS_BUNDLE));
                                    }
                                    return message;
                                }
                            } catch (ClassCastException unused) {
                            }
                            return null;
                        }
                    }
                }

/* 2853 */      public static class InboxStyle extends Style {
                    private ArrayList<CharSequence> mTexts = new ArrayList<>();

/* 2854 */          public InboxStyle() {
                    }

/* 2857 */          public InboxStyle(Builder builder) {
/* 2859 */              setBuilder(builder);
                    }

/* 2866 */          public InboxStyle setBigContentTitle(CharSequence charSequence) {
/* 2867 */              this.mBigContentTitle = Builder.limitCharSequenceLength(charSequence);
                        return this;
                    }

/* 2874 */          public InboxStyle setSummaryText(CharSequence charSequence) {
/* 2875 */              this.mSummaryText = Builder.limitCharSequenceLength(charSequence);
/* 2876 */              this.mSummaryTextSet = true;
                        return this;
                    }

/* 2883 */          public InboxStyle addLine(CharSequence charSequence) {
/* 2884 */              this.mTexts.add(Builder.limitCharSequenceLength(charSequence));
                        return this;
                    }

                    @Override // androidx.core.app.NotificationCompat.Style
/* 2893 */          public void apply(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
/* 2894 */              if (Build.VERSION.SDK_INT >= 16) {
/* 2897 */                  Notification.InboxStyle bigContentTitle = new Notification.InboxStyle(notificationBuilderWithBuilderAccessor.getBuilder()).setBigContentTitle(this.mBigContentTitle);
/* 2898 */                  if (this.mSummaryTextSet) {
/* 2899 */                      bigContentTitle.setSummaryText(this.mSummaryText);
                            }
/* 2901 */                  Iterator<CharSequence> it = this.mTexts.iterator();
                            while (it.hasNext()) {
/* 2902 */                      bigContentTitle.addLine(it.next());
                            }
                        }
                    }
                }

/* 2947 */      public static class DecoratedCustomViewStyle extends Style {
                    private static final int MAX_ACTION_BUTTONS = 3;

                    @Override // androidx.core.app.NotificationCompat.Style
/* 2948 */          public void apply(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
/* 2949 */              if (Build.VERSION.SDK_INT >= 24) {
/* 2950 */                  notificationBuilderWithBuilderAccessor.getBuilder().setStyle(new Notification.DecoratedCustomViewStyle());
                        }
                    }

                    @Override // androidx.core.app.NotificationCompat.Style
/* 2959 */          public RemoteViews makeContentView(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
/* 2960 */              if (Build.VERSION.SDK_INT < 24 && this.mBuilder.getContentView() != null) {
/* 2968 */                  return createRemoteViews(this.mBuilder.getContentView(), false);
                        }
                        return null;
                    }

                    @Override // androidx.core.app.NotificationCompat.Style
/* 2976 */          public RemoteViews makeBigContentView(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
/* 2977 */              if (Build.VERSION.SDK_INT >= 24) {
                            return null;
                        }
/* 2981 */              RemoteViews bigContentView = this.mBuilder.getBigContentView();
                        if (bigContentView == null) {
/* 2984 */                  bigContentView = this.mBuilder.getContentView();
                        }
                        if (bigContentView == null) {
                            return null;
                        }
/* 2989 */              return createRemoteViews(bigContentView, true);
                    }

                    @Override // androidx.core.app.NotificationCompat.Style
/* 2997 */          public RemoteViews makeHeadsUpContentView(NotificationBuilderWithBuilderAccessor notificationBuilderWithBuilderAccessor) {
/* 2998 */              if (Build.VERSION.SDK_INT >= 24) {
                            return null;
                        }
/* 3002 */              RemoteViews headsUpContentView = this.mBuilder.getHeadsUpContentView();
/* 3003 */              RemoteViews contentView = headsUpContentView != null ? headsUpContentView : this.mBuilder.getContentView();
                        if (headsUpContentView == null) {
                            return null;
                        }
/* 3008 */              return createRemoteViews(contentView, true);
                    }

/* 3011 */          private RemoteViews createRemoteViews(RemoteViews remoteViews, boolean z) {
                        int iMin;
                        boolean z2 = true;
/* 3012 */              RemoteViews remoteViewsApplyStandardTemplate = applyStandardTemplate(true, R.layout.notification_template_custom_big, false);
/* 3014 */              remoteViewsApplyStandardTemplate.removeAllViews(R.id.actions);
/* 3016 */              if (!z || this.mBuilder.mActions == null || (iMin = Math.min(this.mBuilder.mActions.size(), 3)) <= 0) {
                            z2 = false;
                        } else {
                            for (int i = 0; i < iMin; i++) {
/* 3022 */                      remoteViewsApplyStandardTemplate.addView(R.id.actions, generateActionButton(this.mBuilder.mActions.get(i)));
                            }
                        }
                        int i2 = z2 ? 0 : 8;
/* 3027 */              remoteViewsApplyStandardTemplate.setViewVisibility(R.id.actions, i2);
/* 3028 */              remoteViewsApplyStandardTemplate.setViewVisibility(R.id.action_divider, i2);
/* 3029 */              buildIntoRemoteViews(remoteViewsApplyStandardTemplate, remoteViews);
                        return remoteViewsApplyStandardTemplate;
                    }

/* 3033 */          private RemoteViews generateActionButton(Action action) {
/* 3034 */              boolean z = action.actionIntent == null;
/* 3035 */              RemoteViews remoteViews = new RemoteViews(this.mBuilder.mContext.getPackageName(), z ? R.layout.notification_action_tombstone : R.layout.notification_action);
/* 3038 */              remoteViews.setImageViewBitmap(R.id.action_image, createColoredBitmap(action.getIcon(), this.mBuilder.mContext.getResources().getColor(R.color.notification_action_color_filter)));
/* 3041 */              remoteViews.setTextViewText(R.id.action_text, action.title);
                        if (!z) {
/* 3043 */                  remoteViews.setOnClickPendingIntent(R.id.action_container, action.actionIntent);
                        }
/* 3045 */              if (Build.VERSION.SDK_INT >= 15) {
/* 3046 */                  remoteViews.setContentDescription(R.id.action_container, action.title);
                        }
                        return remoteViews;
                    }
                }

/* 3160 */      public static class Action {
                    static final String EXTRA_SEMANTIC_ACTION = "android.support.action.semanticAction";
                    static final String EXTRA_SHOWS_USER_INTERFACE = "android.support.action.showsUserInterface";
                    public static final int SEMANTIC_ACTION_ARCHIVE = 5;
                    public static final int SEMANTIC_ACTION_CALL = 10;
                    public static final int SEMANTIC_ACTION_DELETE = 4;
                    public static final int SEMANTIC_ACTION_MARK_AS_READ = 2;
                    public static final int SEMANTIC_ACTION_MARK_AS_UNREAD = 3;
                    public static final int SEMANTIC_ACTION_MUTE = 6;
                    public static final int SEMANTIC_ACTION_NONE = 0;
                    public static final int SEMANTIC_ACTION_REPLY = 1;
                    public static final int SEMANTIC_ACTION_THUMBS_DOWN = 9;
                    public static final int SEMANTIC_ACTION_THUMBS_UP = 8;
                    public static final int SEMANTIC_ACTION_UNMUTE = 7;
                    public PendingIntent actionIntent;
                    public int icon;
                    private boolean mAllowGeneratedReplies;
                    private final RemoteInput[] mDataOnlyRemoteInputs;
                    final Bundle mExtras;
                    private final RemoteInput[] mRemoteInputs;
                    private final int mSemanticAction;
                    boolean mShowsUserInterface;
                    public CharSequence title;

                    public interface Extender {
                        Builder extend(Builder builder);
                    }

                    @Retention(RetentionPolicy.SOURCE)
                    public @interface SemanticAction {
                    }

/* 3161 */          public Action(int i, CharSequence charSequence, PendingIntent pendingIntent) {
/* 3162 */              this(i, charSequence, pendingIntent, new Bundle(), null, null, true, 0, true);
                    }

/* 3167 */          Action(int i, CharSequence charSequence, PendingIntent pendingIntent, Bundle bundle, RemoteInput[] remoteInputArr, RemoteInput[] remoteInputArr2, boolean z, int i2, boolean z2) {
/* 3143 */              this.mShowsUserInterface = true;
/* 3169 */              this.icon = i;
/* 3170 */              this.title = Builder.limitCharSequenceLength(charSequence);
/* 3171 */              this.actionIntent = pendingIntent;
/* 3172 */              this.mExtras = bundle == null ? new Bundle() : bundle;
/* 3173 */              this.mRemoteInputs = remoteInputArr;
/* 3174 */              this.mDataOnlyRemoteInputs = remoteInputArr2;
/* 3175 */              this.mAllowGeneratedReplies = z;
/* 3176 */              this.mSemanticAction = i2;
/* 3177 */              this.mShowsUserInterface = z2;
                    }

/* 3180 */          public int getIcon() {
/* 3181 */              return this.icon;
                    }

/* 3184 */          public CharSequence getTitle() {
/* 3185 */              return this.title;
                    }

/* 3188 */          public PendingIntent getActionIntent() {
/* 3189 */              return this.actionIntent;
                    }

/* 3195 */          public Bundle getExtras() {
/* 3196 */              return this.mExtras;
                    }

/* 3203 */          public boolean getAllowGeneratedReplies() {
/* 3204 */              return this.mAllowGeneratedReplies;
                    }

/* 3212 */          public RemoteInput[] getRemoteInputs() {
/* 3213 */              return this.mRemoteInputs;
                    }

/* 3223 */          public int getSemanticAction() {
/* 3224 */              return this.mSemanticAction;
                    }

/* 3237 */          public RemoteInput[] getDataOnlyRemoteInputs() {
/* 3238 */              return this.mDataOnlyRemoteInputs;
                    }

/* 3245 */          public boolean getShowsUserInterface() {
/* 3246 */              return this.mShowsUserInterface;
                    }

/* 3267 */          public static final class Builder {
                        private boolean mAllowGeneratedReplies;
                        private final Bundle mExtras;
                        private final int mIcon;
                        private final PendingIntent mIntent;
                        private ArrayList<RemoteInput> mRemoteInputs;
                        private int mSemanticAction;
                        private boolean mShowsUserInterface;
                        private final CharSequence mTitle;

/* 3268 */              public Builder(int i, CharSequence charSequence, PendingIntent pendingIntent) {
/* 3269 */                  this(i, charSequence, pendingIntent, new Bundle(), null, true, 0, true);
                        }

/* 3277 */              public Builder(Action action) {
/* 3278 */                  this(action.icon, action.title, action.actionIntent, new Bundle(action.mExtras), action.getRemoteInputs(), action.getAllowGeneratedReplies(), action.getSemanticAction(), action.mShowsUserInterface);
                        }

/* 3284 */              private Builder(int i, CharSequence charSequence, PendingIntent pendingIntent, Bundle bundle, RemoteInput[] remoteInputArr, boolean z, int i2, boolean z2) {
/* 3256 */                  this.mAllowGeneratedReplies = true;
/* 3260 */                  this.mShowsUserInterface = true;
/* 3286 */                  this.mIcon = i;
/* 3287 */                  this.mTitle = Builder.limitCharSequenceLength(charSequence);
/* 3288 */                  this.mIntent = pendingIntent;
/* 3289 */                  this.mExtras = bundle;
/* 3290 */                  this.mRemoteInputs = remoteInputArr == null ? null : new ArrayList<>(Arrays.asList(remoteInputArr));
/* 3292 */                  this.mAllowGeneratedReplies = z;
/* 3293 */                  this.mSemanticAction = i2;
/* 3294 */                  this.mShowsUserInterface = z2;
                        }

/* 3305 */              public Builder addExtras(Bundle bundle) {
                            if (bundle != null) {
/* 3306 */                      this.mExtras.putAll(bundle);
                            }
                            return this;
                        }

/* 3316 */              public Bundle getExtras() {
/* 3317 */                  return this.mExtras;
                        }

/* 3327 */              public Builder addRemoteInput(RemoteInput remoteInput) {
/* 3328 */                  if (this.mRemoteInputs == null) {
/* 3329 */                      this.mRemoteInputs = new ArrayList<>();
                            }
/* 3331 */                  this.mRemoteInputs.add(remoteInput);
                            return this;
                        }

/* 3344 */              public Builder setAllowGeneratedReplies(boolean z) {
/* 3345 */                  this.mAllowGeneratedReplies = z;
                            return this;
                        }

/* 3357 */              public Builder setSemanticAction(int i) {
/* 3358 */                  this.mSemanticAction = i;
                            return this;
                        }

/* 3370 */              public Builder setShowsUserInterface(boolean z) {
/* 3371 */                  this.mShowsUserInterface = z;
                            return this;
                        }

/* 3379 */              public Builder extend(Extender extender) {
/* 3380 */                  extender.extend(this);
                            return this;
                        }

/* 3389 */              public Action build() {
/* 3390 */                  ArrayList arrayList = new ArrayList();
/* 3391 */                  ArrayList arrayList2 = new ArrayList();
/* 3392 */                  ArrayList<RemoteInput> arrayList3 = this.mRemoteInputs;
                            if (arrayList3 != null) {
                                for (RemoteInput remoteInput : arrayList3) {
/* 3394 */                          if (remoteInput.isDataOnly()) {
/* 3395 */                              arrayList.add(remoteInput);
                                    } else {
/* 3397 */                              arrayList2.add(remoteInput);
                                    }
                                }
                            }
/* 3402 */                  RemoteInput[] remoteInputArr = arrayList.isEmpty() ? null : (RemoteInput[]) arrayList.toArray(new RemoteInput[arrayList.size()]);
/* 3405 */                  return new Action(this.mIcon, this.mTitle, this.mIntent, this.mExtras, arrayList2.isEmpty() ? null : (RemoteInput[]) arrayList2.toArray(new RemoteInput[arrayList2.size()]), remoteInputArr, this.mAllowGeneratedReplies, this.mSemanticAction, this.mShowsUserInterface);
                        }
                    }

/* 3465 */          public static final class WearableExtender implements Extender {
                        private static final int DEFAULT_FLAGS = 1;
                        private static final String EXTRA_WEARABLE_EXTENSIONS = "android.wearable.EXTENSIONS";
                        private static final int FLAG_AVAILABLE_OFFLINE = 1;
                        private static final int FLAG_HINT_DISPLAY_INLINE = 4;
                        private static final int FLAG_HINT_LAUNCHES_ACTIVITY = 2;
                        private static final String KEY_CANCEL_LABEL = "cancelLabel";
                        private static final String KEY_CONFIRM_LABEL = "confirmLabel";
                        private static final String KEY_FLAGS = "flags";
                        private static final String KEY_IN_PROGRESS_LABEL = "inProgressLabel";
                        private CharSequence mCancelLabel;
                        private CharSequence mConfirmLabel;
                        private int mFlags;
                        private CharSequence mInProgressLabel;

/* 3466 */              public WearableExtender() {
/* 3457 */                  this.mFlags = 1;
                        }

/* 3474 */              public WearableExtender(Action action) {
/* 3457 */                  this.mFlags = 1;
/* 3476 */                  Bundle bundle = action.getExtras().getBundle(EXTRA_WEARABLE_EXTENSIONS);
                            if (bundle != null) {
/* 3478 */                      this.mFlags = bundle.getInt(KEY_FLAGS, 1);
/* 3479 */                      this.mInProgressLabel = bundle.getCharSequence(KEY_IN_PROGRESS_LABEL);
/* 3480 */                      this.mConfirmLabel = bundle.getCharSequence(KEY_CONFIRM_LABEL);
/* 3481 */                      this.mCancelLabel = bundle.getCharSequence(KEY_CANCEL_LABEL);
                            }
                        }

                        @Override // androidx.core.app.NotificationCompat.Action.Extender
/* 3491 */              public Builder extend(Builder builder) {
/* 3492 */                  Bundle bundle = new Bundle();
/* 3494 */                  int i = this.mFlags;
                            if (i != 1) {
/* 3495 */                      bundle.putInt(KEY_FLAGS, i);
                            }
/* 3497 */                  CharSequence charSequence = this.mInProgressLabel;
                            if (charSequence != null) {
/* 3498 */                      bundle.putCharSequence(KEY_IN_PROGRESS_LABEL, charSequence);
                            }
/* 3500 */                  CharSequence charSequence2 = this.mConfirmLabel;
                            if (charSequence2 != null) {
/* 3501 */                      bundle.putCharSequence(KEY_CONFIRM_LABEL, charSequence2);
                            }
/* 3503 */                  CharSequence charSequence3 = this.mCancelLabel;
                            if (charSequence3 != null) {
/* 3504 */                      bundle.putCharSequence(KEY_CANCEL_LABEL, charSequence3);
                            }
/* 3507 */                  builder.getExtras().putBundle(EXTRA_WEARABLE_EXTENSIONS, bundle);
                            return builder;
                        }

                        /* JADX INFO: renamed from: clone, reason: merged with bridge method [inline-methods] */
/* 3512 */              public WearableExtender m2clone() {
/* 3513 */                  WearableExtender wearableExtender = new WearableExtender();
/* 3514 */                  wearableExtender.mFlags = this.mFlags;
/* 3515 */                  wearableExtender.mInProgressLabel = this.mInProgressLabel;
/* 3516 */                  wearableExtender.mConfirmLabel = this.mConfirmLabel;
/* 3517 */                  wearableExtender.mCancelLabel = this.mCancelLabel;
                            return wearableExtender;
                        }

/* 3527 */              public WearableExtender setAvailableOffline(boolean z) {
/* 3528 */                  setFlag(1, z);
                            return this;
                        }

/* 3538 */              public boolean isAvailableOffline() {
                            return (this.mFlags & 1) != 0;
                        }

/* 3543 */              private void setFlag(int i, boolean z) {
                            if (z) {
/* 3544 */                      this.mFlags = i | this.mFlags;
                            } else {
/* 3546 */                      this.mFlags = (i ^ (-1)) & this.mFlags;
                            }
                        }

                        @Deprecated
/* 3560 */              public WearableExtender setInProgressLabel(CharSequence charSequence) {
/* 3561 */                  this.mInProgressLabel = charSequence;
                            return this;
                        }

                        @Deprecated
/* 3574 */              public CharSequence getInProgressLabel() {
/* 3575 */                  return this.mInProgressLabel;
                        }

                        @Deprecated
/* 3588 */              public WearableExtender setConfirmLabel(CharSequence charSequence) {
/* 3589 */                  this.mConfirmLabel = charSequence;
                            return this;
                        }

                        @Deprecated
/* 3602 */              public CharSequence getConfirmLabel() {
/* 3603 */                  return this.mConfirmLabel;
                        }

                        @Deprecated
/* 3616 */              public WearableExtender setCancelLabel(CharSequence charSequence) {
/* 3617 */                  this.mCancelLabel = charSequence;
                            return this;
                        }

                        @Deprecated
/* 3630 */              public CharSequence getCancelLabel() {
/* 3631 */                  return this.mCancelLabel;
                        }

/* 3642 */              public WearableExtender setHintLaunchesActivity(boolean z) {
/* 3643 */                  setFlag(2, z);
                            return this;
                        }

/* 3654 */              public boolean getHintLaunchesActivity() {
                            return (this.mFlags & 2) != 0;
                        }

/* 3668 */              public WearableExtender setHintDisplayActionInline(boolean z) {
/* 3669 */                  setFlag(4, z);
                            return this;
                        }

/* 3681 */              public boolean getHintDisplayActionInline() {
                            return (this.mFlags & 4) != 0;
                        }
                    }
                }

/* 3904 */      public static final class WearableExtender implements Extender {
                    private static final int DEFAULT_CONTENT_ICON_GRAVITY = 8388613;
                    private static final int DEFAULT_FLAGS = 1;
                    private static final int DEFAULT_GRAVITY = 80;
                    private static final String EXTRA_WEARABLE_EXTENSIONS = "android.wearable.EXTENSIONS";
                    private static final int FLAG_BIG_PICTURE_AMBIENT = 32;
                    private static final int FLAG_CONTENT_INTENT_AVAILABLE_OFFLINE = 1;
                    private static final int FLAG_HINT_AVOID_BACKGROUND_CLIPPING = 16;
                    private static final int FLAG_HINT_CONTENT_INTENT_LAUNCHES_ACTIVITY = 64;
                    private static final int FLAG_HINT_HIDE_ICON = 2;
                    private static final int FLAG_HINT_SHOW_BACKGROUND_ONLY = 4;
                    private static final int FLAG_START_SCROLL_BOTTOM = 8;
                    private static final String KEY_ACTIONS = "actions";
                    private static final String KEY_BACKGROUND = "background";
                    private static final String KEY_BRIDGE_TAG = "bridgeTag";
                    private static final String KEY_CONTENT_ACTION_INDEX = "contentActionIndex";
                    private static final String KEY_CONTENT_ICON = "contentIcon";
                    private static final String KEY_CONTENT_ICON_GRAVITY = "contentIconGravity";
                    private static final String KEY_CUSTOM_CONTENT_HEIGHT = "customContentHeight";
                    private static final String KEY_CUSTOM_SIZE_PRESET = "customSizePreset";
                    private static final String KEY_DISMISSAL_ID = "dismissalId";
                    private static final String KEY_DISPLAY_INTENT = "displayIntent";
                    private static final String KEY_FLAGS = "flags";
                    private static final String KEY_GRAVITY = "gravity";
                    private static final String KEY_HINT_SCREEN_TIMEOUT = "hintScreenTimeout";
                    private static final String KEY_PAGES = "pages";

                    @Deprecated
                    public static final int SCREEN_TIMEOUT_LONG = -1;

                    @Deprecated
                    public static final int SCREEN_TIMEOUT_SHORT = 0;

                    @Deprecated
                    public static final int SIZE_DEFAULT = 0;

                    @Deprecated
                    public static final int SIZE_FULL_SCREEN = 5;

                    @Deprecated
                    public static final int SIZE_LARGE = 4;

                    @Deprecated
                    public static final int SIZE_MEDIUM = 3;

                    @Deprecated
                    public static final int SIZE_SMALL = 2;

                    @Deprecated
                    public static final int SIZE_XSMALL = 1;
                    public static final int UNSET_ACTION_INDEX = -1;
                    private ArrayList<Action> mActions;
                    private Bitmap mBackground;
                    private String mBridgeTag;
                    private int mContentActionIndex;
                    private int mContentIcon;
                    private int mContentIconGravity;
                    private int mCustomContentHeight;
                    private int mCustomSizePreset;
                    private String mDismissalId;
                    private PendingIntent mDisplayIntent;
                    private int mFlags;
                    private int mGravity;
                    private int mHintScreenTimeout;
                    private ArrayList<Notification> mPages;

/* 3905 */          public WearableExtender() {
/* 3887 */              this.mActions = new ArrayList<>();
/* 3888 */              this.mFlags = 1;
/* 3890 */              this.mPages = new ArrayList<>();
/* 3893 */              this.mContentIconGravity = 8388613;
/* 3894 */              this.mContentActionIndex = -1;
/* 3895 */              this.mCustomSizePreset = 0;
/* 3897 */              this.mGravity = 80;
                    }

/* 3908 */          public WearableExtender(Notification notification) {
/* 3887 */              this.mActions = new ArrayList<>();
/* 3888 */              this.mFlags = 1;
/* 3890 */              this.mPages = new ArrayList<>();
/* 3893 */              this.mContentIconGravity = 8388613;
/* 3894 */              this.mContentActionIndex = -1;
/* 3895 */              this.mCustomSizePreset = 0;
/* 3897 */              this.mGravity = 80;
/* 3910 */              Bundle extras = NotificationCompat.getExtras(notification);
/* 3911 */              Bundle bundle = extras != null ? extras.getBundle(EXTRA_WEARABLE_EXTENSIONS) : null;
                        if (bundle != null) {
/* 3915 */                  ArrayList parcelableArrayList = bundle.getParcelableArrayList(KEY_ACTIONS);
/* 3916 */                  if (Build.VERSION.SDK_INT >= 16 && parcelableArrayList != null) {
/* 3917 */                      Action[] actionArr = new Action[parcelableArrayList.size()];
/* 3918 */                      for (int i = 0; i < actionArr.length; i++) {
/* 3919 */                          if (Build.VERSION.SDK_INT >= 20) {
/* 3920 */                              actionArr[i] = NotificationCompat.getActionCompatFromAction((Notification.Action) parcelableArrayList.get(i));
                                    } else if (Build.VERSION.SDK_INT >= 16) {
/* 3923 */                              actionArr[i] = NotificationCompatJellybean.getActionFromBundle((Bundle) parcelableArrayList.get(i));
                                    }
                                }
/* 3927 */                      Collections.addAll(this.mActions, actionArr);
                            }
/* 3930 */                  this.mFlags = bundle.getInt(KEY_FLAGS, 1);
/* 3931 */                  this.mDisplayIntent = (PendingIntent) bundle.getParcelable(KEY_DISPLAY_INTENT);
/* 3933 */                  Notification[] notificationArrayFromBundle = NotificationCompat.getNotificationArrayFromBundle(bundle, KEY_PAGES);
                            if (notificationArrayFromBundle != null) {
/* 3936 */                      Collections.addAll(this.mPages, notificationArrayFromBundle);
                            }
/* 3939 */                  this.mBackground = (Bitmap) bundle.getParcelable(KEY_BACKGROUND);
/* 3940 */                  this.mContentIcon = bundle.getInt(KEY_CONTENT_ICON);
/* 3941 */                  this.mContentIconGravity = bundle.getInt(KEY_CONTENT_ICON_GRAVITY, 8388613);
/* 3943 */                  this.mContentActionIndex = bundle.getInt(KEY_CONTENT_ACTION_INDEX, -1);
/* 3945 */                  this.mCustomSizePreset = bundle.getInt(KEY_CUSTOM_SIZE_PRESET, 0);
/* 3947 */                  this.mCustomContentHeight = bundle.getInt(KEY_CUSTOM_CONTENT_HEIGHT);
/* 3948 */                  this.mGravity = bundle.getInt(KEY_GRAVITY, 80);
/* 3949 */                  this.mHintScreenTimeout = bundle.getInt(KEY_HINT_SCREEN_TIMEOUT);
/* 3950 */                  this.mDismissalId = bundle.getString(KEY_DISMISSAL_ID);
/* 3951 */                  this.mBridgeTag = bundle.getString(KEY_BRIDGE_TAG);
                        }
                    }

                    @Override // androidx.core.app.NotificationCompat.Extender
/* 3961 */          public Builder extend(Builder builder) {
/* 3962 */              Bundle bundle = new Bundle();
/* 3964 */              if (!this.mActions.isEmpty()) {
/* 3965 */                  if (Build.VERSION.SDK_INT >= 16) {
/* 3966 */                      ArrayList<? extends Parcelable> arrayList = new ArrayList<>(this.mActions.size());
                                for (Action action : this.mActions) {
/* 3968 */                          if (Build.VERSION.SDK_INT >= 20) {
/* 3969 */                              arrayList.add(getActionFromActionCompat(action));
                                    } else if (Build.VERSION.SDK_INT >= 16) {
/* 3972 */                              arrayList.add(NotificationCompatJellybean.getBundleForAction(action));
                                    }
                                }
/* 3975 */                      bundle.putParcelableArrayList(KEY_ACTIONS, arrayList);
                            } else {
/* 3977 */                      bundle.putParcelableArrayList(KEY_ACTIONS, null);
                            }
                        }
/* 3980 */              int i = this.mFlags;
                        if (i != 1) {
/* 3981 */                  bundle.putInt(KEY_FLAGS, i);
                        }
/* 3983 */              PendingIntent pendingIntent = this.mDisplayIntent;
                        if (pendingIntent != null) {
/* 3984 */                  bundle.putParcelable(KEY_DISPLAY_INTENT, pendingIntent);
                        }
/* 3986 */              if (!this.mPages.isEmpty()) {
/* 3987 */                  ArrayList<Notification> arrayList2 = this.mPages;
/* 3987 */                  bundle.putParcelableArray(KEY_PAGES, (Parcelable[]) arrayList2.toArray(new Notification[arrayList2.size()]));
                        }
/* 3990 */              Bitmap bitmap = this.mBackground;
                        if (bitmap != null) {
/* 3991 */                  bundle.putParcelable(KEY_BACKGROUND, bitmap);
                        }
/* 3993 */              int i2 = this.mContentIcon;
                        if (i2 != 0) {
/* 3994 */                  bundle.putInt(KEY_CONTENT_ICON, i2);
                        }
/* 3996 */              int i3 = this.mContentIconGravity;
                        if (i3 != 8388613) {
/* 3997 */                  bundle.putInt(KEY_CONTENT_ICON_GRAVITY, i3);
                        }
/* 3999 */              int i4 = this.mContentActionIndex;
                        if (i4 != -1) {
/* 4000 */                  bundle.putInt(KEY_CONTENT_ACTION_INDEX, i4);
                        }
/* 4003 */              int i5 = this.mCustomSizePreset;
                        if (i5 != 0) {
/* 4004 */                  bundle.putInt(KEY_CUSTOM_SIZE_PRESET, i5);
                        }
/* 4006 */              int i6 = this.mCustomContentHeight;
                        if (i6 != 0) {
/* 4007 */                  bundle.putInt(KEY_CUSTOM_CONTENT_HEIGHT, i6);
                        }
/* 4009 */              int i7 = this.mGravity;
                        if (i7 != 80) {
/* 4010 */                  bundle.putInt(KEY_GRAVITY, i7);
                        }
/* 4012 */              int i8 = this.mHintScreenTimeout;
                        if (i8 != 0) {
/* 4013 */                  bundle.putInt(KEY_HINT_SCREEN_TIMEOUT, i8);
                        }
/* 4015 */              String str = this.mDismissalId;
                        if (str != null) {
/* 4016 */                  bundle.putString(KEY_DISMISSAL_ID, str);
                        }
/* 4018 */              String str2 = this.mBridgeTag;
                        if (str2 != null) {
/* 4019 */                  bundle.putString(KEY_BRIDGE_TAG, str2);
                        }
/* 4022 */              builder.getExtras().putBundle(EXTRA_WEARABLE_EXTENSIONS, bundle);
                        return builder;
                    }

/* 4027 */          private static Notification.Action getActionFromActionCompat(Action action) {
                        Bundle bundle;
/* 4028 */              Notification.Action.Builder builder = new Notification.Action.Builder(action.getIcon(), action.getTitle(), action.getActionIntent());
/* 4032 */              if (action.getExtras() != null) {
/* 4033 */                  bundle = new Bundle(action.getExtras());
                        } else {
/* 4035 */                  bundle = new Bundle();
                        }
/* 4037 */              bundle.putBoolean("android.support.allowGeneratedReplies", action.getAllowGeneratedReplies());
/* 4039 */              if (Build.VERSION.SDK_INT >= 24) {
/* 4040 */                  builder.setAllowGeneratedReplies(action.getAllowGeneratedReplies());
                        }
/* 4042 */              builder.addExtras(bundle);
/* 4043 */              RemoteInput[] remoteInputs = action.getRemoteInputs();
                        if (remoteInputs != null) {
                            for (android.app.RemoteInput remoteInput : RemoteInput.fromCompat(remoteInputs)) {
/* 4047 */                      builder.addRemoteInput(remoteInput);
                            }
                        }
/* 4050 */              return builder.build();
                    }

                    /* JADX INFO: renamed from: clone, reason: merged with bridge method [inline-methods] */
/* 4054 */          public WearableExtender m3clone() {
/* 4055 */              WearableExtender wearableExtender = new WearableExtender();
/* 4056 */              wearableExtender.mActions = new ArrayList<>(this.mActions);
/* 4057 */              wearableExtender.mFlags = this.mFlags;
/* 4058 */              wearableExtender.mDisplayIntent = this.mDisplayIntent;
/* 4059 */              wearableExtender.mPages = new ArrayList<>(this.mPages);
/* 4060 */              wearableExtender.mBackground = this.mBackground;
/* 4061 */              wearableExtender.mContentIcon = this.mContentIcon;
/* 4062 */              wearableExtender.mContentIconGravity = this.mContentIconGravity;
/* 4063 */              wearableExtender.mContentActionIndex = this.mContentActionIndex;
/* 4064 */              wearableExtender.mCustomSizePreset = this.mCustomSizePreset;
/* 4065 */              wearableExtender.mCustomContentHeight = this.mCustomContentHeight;
/* 4066 */              wearableExtender.mGravity = this.mGravity;
/* 4067 */              wearableExtender.mHintScreenTimeout = this.mHintScreenTimeout;
/* 4068 */              wearableExtender.mDismissalId = this.mDismissalId;
/* 4069 */              wearableExtender.mBridgeTag = this.mBridgeTag;
                        return wearableExtender;
                    }

/* 4085 */          public WearableExtender addAction(Action action) {
/* 4086 */              this.mActions.add(action);
                        return this;
                    }

/* 4102 */          public WearableExtender addActions(List<Action> list) {
/* 4103 */              this.mActions.addAll(list);
                        return this;
                    }

/* 4112 */          public WearableExtender clearActions() {
/* 4113 */              this.mActions.clear();
                        return this;
                    }

/* 4120 */          public List<Action> getActions() {
/* 4121 */              return this.mActions;
                    }

                    @Deprecated
/* 4156 */          public WearableExtender setDisplayIntent(PendingIntent pendingIntent) {
/* 4157 */              this.mDisplayIntent = pendingIntent;
                        return this;
                    }

                    @Deprecated
/* 4168 */          public PendingIntent getDisplayIntent() {
/* 4169 */              return this.mDisplayIntent;
                    }

                    @Deprecated
/* 4184 */          public WearableExtender addPage(Notification notification) {
/* 4185 */              this.mPages.add(notification);
                        return this;
                    }

                    @Deprecated
/* 4201 */          public WearableExtender addPages(List<Notification> list) {
/* 4202 */              this.mPages.addAll(list);
                        return this;
                    }

                    @Deprecated
/* 4213 */          public WearableExtender clearPages() {
/* 4214 */              this.mPages.clear();
                        return this;
                    }

                    @Deprecated
/* 4227 */          public List<Notification> getPages() {
/* 4228 */              return this.mPages;
                    }

                    @Deprecated
/* 4242 */          public WearableExtender setBackground(Bitmap bitmap) {
/* 4243 */              this.mBackground = bitmap;
                        return this;
                    }

                    @Deprecated
/* 4257 */          public Bitmap getBackground() {
/* 4258 */              return this.mBackground;
                    }

                    @Deprecated
/* 4267 */          public WearableExtender setContentIcon(int i) {
/* 4268 */              this.mContentIcon = i;
                        return this;
                    }

                    @Deprecated
/* 4278 */          public int getContentIcon() {
/* 4279 */              return this.mContentIcon;
                    }

                    @Deprecated
/* 4291 */          public WearableExtender setContentIconGravity(int i) {
/* 4292 */              this.mContentIconGravity = i;
                        return this;
                    }

                    @Deprecated
/* 4305 */          public int getContentIconGravity() {
/* 4306 */              return this.mContentIconGravity;
                    }

/* 4319 */          public WearableExtender setContentAction(int i) {
/* 4320 */              this.mContentActionIndex = i;
                        return this;
                    }

/* 4333 */          public int getContentAction() {
/* 4334 */              return this.mContentActionIndex;
                    }

                    @Deprecated
/* 4346 */          public WearableExtender setGravity(int i) {
/* 4347 */              this.mGravity = i;
                        return this;
                    }

                    @Deprecated
/* 4360 */          public int getGravity() {
/* 4361 */              return this.mGravity;
                    }

                    @Deprecated
/* 4376 */          public WearableExtender setCustomSizePreset(int i) {
/* 4377 */              this.mCustomSizePreset = i;
                        return this;
                    }

                    @Deprecated
/* 4392 */          public int getCustomSizePreset() {
/* 4393 */              return this.mCustomSizePreset;
                    }

                    @Deprecated
/* 4406 */          public WearableExtender setCustomContentHeight(int i) {
/* 4407 */              this.mCustomContentHeight = i;
                        return this;
                    }

                    @Deprecated
/* 4420 */          public int getCustomContentHeight() {
/* 4421 */              return this.mCustomContentHeight;
                    }

/* 4429 */          public WearableExtender setStartScrollBottom(boolean z) {
/* 4430 */              setFlag(8, z);
                        return this;
                    }

/* 4439 */          public boolean getStartScrollBottom() {
                        return (this.mFlags & 8) != 0;
                    }

/* 4450 */          public WearableExtender setContentIntentAvailableOffline(boolean z) {
/* 4451 */              setFlag(1, z);
                        return this;
                    }

/* 4461 */          public boolean getContentIntentAvailableOffline() {
                        return (this.mFlags & 1) != 0;
                    }

                    @Deprecated
/* 4473 */          public WearableExtender setHintHideIcon(boolean z) {
/* 4474 */              setFlag(2, z);
                        return this;
                    }

                    @Deprecated
/* 4486 */          public boolean getHintHideIcon() {
                        return (this.mFlags & 2) != 0;
                    }

                    @Deprecated
/* 4498 */          public WearableExtender setHintShowBackgroundOnly(boolean z) {
/* 4499 */              setFlag(4, z);
                        return this;
                    }

                    @Deprecated
/* 4511 */          public boolean getHintShowBackgroundOnly() {
                        return (this.mFlags & 4) != 0;
                    }

                    @Deprecated
/* 4526 */          public WearableExtender setHintAvoidBackgroundClipping(boolean z) {
/* 4527 */              setFlag(16, z);
                        return this;
                    }

                    @Deprecated
/* 4541 */          public boolean getHintAvoidBackgroundClipping() {
                        return (this.mFlags & 16) != 0;
                    }

                    @Deprecated
/* 4555 */          public WearableExtender setHintScreenTimeout(int i) {
/* 4556 */              this.mHintScreenTimeout = i;
                        return this;
                    }

                    @Deprecated
/* 4569 */          public int getHintScreenTimeout() {
/* 4570 */              return this.mHintScreenTimeout;
                    }

                    @Deprecated
/* 4582 */          public WearableExtender setHintAmbientBigPicture(boolean z) {
/* 4583 */              setFlag(32, z);
                        return this;
                    }

                    @Deprecated
/* 4596 */          public boolean getHintAmbientBigPicture() {
                        return (this.mFlags & 32) != 0;
                    }

/* 4608 */          public WearableExtender setHintContentIntentLaunchesActivity(boolean z) {
/* 4609 */              setFlag(64, z);
                        return this;
                    }

/* 4619 */          public boolean getHintContentIntentLaunchesActivity() {
                        return (this.mFlags & 64) != 0;
                    }

/* 4632 */          public WearableExtender setDismissalId(String str) {
/* 4633 */              this.mDismissalId = str;
                        return this;
                    }

/* 4641 */          public String getDismissalId() {
/* 4642 */              return this.mDismissalId;
                    }

/* 4653 */          public WearableExtender setBridgeTag(String str) {
/* 4654 */              this.mBridgeTag = str;
                        return this;
                    }

/* 4662 */          public String getBridgeTag() {
/* 4663 */              return this.mBridgeTag;
                    }

/* 4667 */          private void setFlag(int i, boolean z) {
                        if (z) {
/* 4668 */                  this.mFlags = i | this.mFlags;
                        } else {
/* 4670 */                  this.mFlags = (i ^ (-1)) & this.mFlags;
                        }
                    }
                }

/* 4729 */      public static final class CarExtender implements Extender {
                    static final String EXTRA_CAR_EXTENDER = "android.car.EXTENSIONS";
                    private static final String EXTRA_COLOR = "app_color";
                    private static final String EXTRA_CONVERSATION = "car_conversation";
                    static final String EXTRA_INVISIBLE_ACTIONS = "invisible_actions";
                    private static final String EXTRA_LARGE_ICON = "large_icon";
                    private static final String KEY_AUTHOR = "author";
                    private static final String KEY_MESSAGES = "messages";
                    private static final String KEY_ON_READ = "on_read";
                    private static final String KEY_ON_REPLY = "on_reply";
                    private static final String KEY_PARTICIPANTS = "participants";
                    private static final String KEY_REMOTE_INPUT = "remote_input";
                    private static final String KEY_TEXT = "text";
                    private static final String KEY_TIMESTAMP = "timestamp";
                    private int mColor;
                    private Bitmap mLargeIcon;
                    private UnreadConversation mUnreadConversation;

/* 4730 */          public CarExtender() {
/* 4726 */              this.mColor = 0;
                    }

/* 4738 */          public CarExtender(Notification notification) {
/* 4726 */              this.mColor = 0;
/* 4740 */              if (Build.VERSION.SDK_INT < 21) {
                            return;
                        }
/* 4745 */              Bundle bundle = NotificationCompat.getExtras(notification) == null ? null : NotificationCompat.getExtras(notification).getBundle(EXTRA_CAR_EXTENDER);
                        if (bundle != null) {
/* 4747 */                  this.mLargeIcon = (Bitmap) bundle.getParcelable(EXTRA_LARGE_ICON);
/* 4748 */                  this.mColor = bundle.getInt(EXTRA_COLOR, 0);
/* 4751 */                  this.mUnreadConversation = getUnreadConversationFromBundle(bundle.getBundle(EXTRA_CONVERSATION));
                        }
                    }

/* 4759 */          private static UnreadConversation getUnreadConversationFromBundle(Bundle bundle) {
                        String[] strArr;
                        if (bundle == null) {
                            return null;
                        }
/* 4760 */              Parcelable[] parcelableArray = bundle.getParcelableArray(KEY_MESSAGES);
                        if (parcelableArray != null) {
/* 4763 */                  String[] strArr2 = new String[parcelableArray.length];
                            boolean z = false;
                            int i = 0;
                            while (true) {
/* 4765 */                      if (i >= strArr2.length) {
                                    z = true;
                                    break;
                                }
/* 4766 */                      if (!(parcelableArray[i] instanceof Bundle)) {
                                    break;
                                }
/* 4770 */                      strArr2[i] = ((Bundle) parcelableArray[i]).getString(KEY_TEXT);
/* 4771 */                      if (strArr2[i] == null) {
                                    break;
                                }
                                i++;
                            }
                            if (!z) {
                                return null;
                            }
                            strArr = strArr2;
                        } else {
                            strArr = null;
                        }
/* 4783 */              PendingIntent pendingIntent = (PendingIntent) bundle.getParcelable(KEY_ON_READ);
/* 4784 */              PendingIntent pendingIntent2 = (PendingIntent) bundle.getParcelable(KEY_ON_REPLY);
/* 4786 */              android.app.RemoteInput remoteInput = (android.app.RemoteInput) bundle.getParcelable(KEY_REMOTE_INPUT);
/* 4788 */              String[] stringArray = bundle.getStringArray(KEY_PARTICIPANTS);
/* 4789 */              if (stringArray == null || stringArray.length != 1) {
                            return null;
                        }
/* 4802 */              return new UnreadConversation(strArr, remoteInput != null ? new RemoteInput(remoteInput.getResultKey(), remoteInput.getLabel(), remoteInput.getChoices(), remoteInput.getAllowFreeFormInput(), remoteInput.getExtras(), null) : null, pendingIntent2, pendingIntent, stringArray, bundle.getLong(KEY_TIMESTAMP));
                    }

/* 4807 */          private static Bundle getBundleForUnreadConversation(UnreadConversation unreadConversation) {
/* 4808 */              Bundle bundle = new Bundle();
/* 4811 */              String str = (unreadConversation.getParticipants() == null || unreadConversation.getParticipants().length <= 1) ? null : unreadConversation.getParticipants()[0];
/* 4813 */              Parcelable[] parcelableArr = new Parcelable[unreadConversation.getMessages().length];
/* 4814 */              for (int i = 0; i < parcelableArr.length; i++) {
/* 4815 */                  Bundle bundle2 = new Bundle();
/* 4816 */                  bundle2.putString(KEY_TEXT, unreadConversation.getMessages()[i]);
/* 4817 */                  bundle2.putString(KEY_AUTHOR, str);
/* 4818 */                  parcelableArr[i] = bundle2;
                        }
/* 4820 */              bundle.putParcelableArray(KEY_MESSAGES, parcelableArr);
/* 4821 */              RemoteInput remoteInput = unreadConversation.getRemoteInput();
                        if (remoteInput != null) {
/* 4830 */                  bundle.putParcelable(KEY_REMOTE_INPUT, new android.app.RemoteInput.Builder(remoteInput.getResultKey()).setLabel(remoteInput.getLabel()).setChoices(remoteInput.getChoices()).setAllowFreeFormInput(remoteInput.getAllowFreeFormInput()).addExtras(remoteInput.getExtras()).build());
                        }
/* 4832 */              bundle.putParcelable(KEY_ON_REPLY, unreadConversation.getReplyPendingIntent());
/* 4833 */              bundle.putParcelable(KEY_ON_READ, unreadConversation.getReadPendingIntent());
/* 4834 */              bundle.putStringArray(KEY_PARTICIPANTS, unreadConversation.getParticipants());
/* 4835 */              bundle.putLong(KEY_TIMESTAMP, unreadConversation.getLatestTimestamp());
                        return bundle;
                    }

                    @Override // androidx.core.app.NotificationCompat.Extender
/* 4845 */          public Builder extend(Builder builder) {
/* 4846 */              if (Build.VERSION.SDK_INT < 21) {
                            return builder;
                        }
/* 4850 */              Bundle bundle = new Bundle();
/* 4852 */              Bitmap bitmap = this.mLargeIcon;
                        if (bitmap != null) {
/* 4853 */                  bundle.putParcelable(EXTRA_LARGE_ICON, bitmap);
                        }
/* 4855 */              int i = this.mColor;
                        if (i != 0) {
/* 4856 */                  bundle.putInt(EXTRA_COLOR, i);
                        }
/* 4859 */              UnreadConversation unreadConversation = this.mUnreadConversation;
                        if (unreadConversation != null) {
/* 4861 */                  bundle.putBundle(EXTRA_CONVERSATION, getBundleForUnreadConversation(unreadConversation));
                        }
/* 4864 */              builder.getExtras().putBundle(EXTRA_CAR_EXTENDER, bundle);
                        return builder;
                    }

/* 4876 */          public CarExtender setColor(int i) {
/* 4877 */              this.mColor = i;
                        return this;
                    }

/* 4887 */          public int getColor() {
/* 4888 */              return this.mColor;
                    }

/* 4900 */          public CarExtender setLargeIcon(Bitmap bitmap) {
/* 4901 */              this.mLargeIcon = bitmap;
                        return this;
                    }

/* 4911 */          public Bitmap getLargeIcon() {
/* 4912 */              return this.mLargeIcon;
                    }

/* 4921 */          public CarExtender setUnreadConversation(UnreadConversation unreadConversation) {
/* 4922 */              this.mUnreadConversation = unreadConversation;
                        return this;
                    }

/* 4930 */          public UnreadConversation getUnreadConversation() {
/* 4931 */              return this.mUnreadConversation;
                    }

/* 4945 */          public static class UnreadConversation {
                        private final long mLatestTimestamp;
                        private final String[] mMessages;
                        private final String[] mParticipants;
                        private final PendingIntent mReadPendingIntent;
                        private final RemoteInput mRemoteInput;
                        private final PendingIntent mReplyPendingIntent;

/* 4946 */              UnreadConversation(String[] strArr, RemoteInput remoteInput, PendingIntent pendingIntent, PendingIntent pendingIntent2, String[] strArr2, long j) {
/* 4948 */                  this.mMessages = strArr;
/* 4949 */                  this.mRemoteInput = remoteInput;
/* 4950 */                  this.mReadPendingIntent = pendingIntent2;
/* 4951 */                  this.mReplyPendingIntent = pendingIntent;
/* 4952 */                  this.mParticipants = strArr2;
/* 4953 */                  this.mLatestTimestamp = j;
                        }

/* 4959 */              public String[] getMessages() {
/* 4960 */                  return this.mMessages;
                        }

/* 4967 */              public RemoteInput getRemoteInput() {
/* 4968 */                  return this.mRemoteInput;
                        }

/* 4975 */              public PendingIntent getReplyPendingIntent() {
/* 4976 */                  return this.mReplyPendingIntent;
                        }

/* 4983 */              public PendingIntent getReadPendingIntent() {
/* 4984 */                  return this.mReadPendingIntent;
                        }

/* 4990 */              public String[] getParticipants() {
/* 4991 */                  return this.mParticipants;
                        }

/* 4997 */              public String getParticipant() {
/* 4998 */                  String[] strArr = this.mParticipants;
                            if (strArr.length > 0) {
                                return strArr[0];
                            }
                            return null;
                        }

/* 5004 */              public long getLatestTimestamp() {
/* 5005 */                  return this.mLatestTimestamp;
                        }

/* 5022 */              public static class Builder {
                            private long mLatestTimestamp;
                            private final List<String> mMessages = new ArrayList();
                            private final String mParticipant;
                            private PendingIntent mReadPendingIntent;
                            private RemoteInput mRemoteInput;
                            private PendingIntent mReplyPendingIntent;

/* 5023 */                  public Builder(String str) {
/* 5025 */                      this.mParticipant = str;
                            }

/* 5036 */                  public Builder addMessage(String str) {
/* 5037 */                      this.mMessages.add(str);
                                return this;
                            }

/* 5053 */                  public Builder setReplyAction(PendingIntent pendingIntent, RemoteInput remoteInput) {
/* 5054 */                      this.mRemoteInput = remoteInput;
/* 5055 */                      this.mReplyPendingIntent = pendingIntent;
                                return this;
                            }

/* 5067 */                  public Builder setReadPendingIntent(PendingIntent pendingIntent) {
/* 5068 */                      this.mReadPendingIntent = pendingIntent;
                                return this;
                            }

/* 5083 */                  public Builder setLatestTimestamp(long j) {
/* 5084 */                      this.mLatestTimestamp = j;
                                return this;
                            }

/* 5093 */                  public UnreadConversation build() {
/* 5094 */                      List<String> list = this.mMessages;
/* 5096 */                      return new UnreadConversation((String[]) list.toArray(new String[list.size()]), this.mRemoteInput, this.mReplyPendingIntent, this.mReadPendingIntent, new String[]{this.mParticipant}, this.mLatestTimestamp);
                            }
                        }
                    }
                }

/* 5109 */      static Notification[] getNotificationArrayFromBundle(Bundle bundle, String str) {
/* 5110 */          Parcelable[] parcelableArray = bundle.getParcelableArray(str);
/* 5111 */          if ((parcelableArray instanceof Notification[]) || parcelableArray == null) {
/* 5112 */              return (Notification[]) parcelableArray;
                    }
/* 5114 */          Notification[] notificationArr = new Notification[parcelableArray.length];
/* 5115 */          for (int i = 0; i < parcelableArray.length; i++) {
/* 5116 */              notificationArr[i] = (Notification) parcelableArray[i];
                    }
/* 5118 */          bundle.putParcelableArray(str, notificationArr);
                    return notificationArr;
                }

/* 5128 */      public static Bundle getExtras(Notification notification) {
/* 5129 */          if (Build.VERSION.SDK_INT >= 19) {
/* 5130 */              return notification.extras;
                    }
/* 5131 */          if (Build.VERSION.SDK_INT >= 16) {
/* 5132 */              return NotificationCompatJellybean.getExtras(notification);
                    }
                    return null;
                }

/* 5142 */      public static int getActionCount(Notification notification) {
/* 5143 */          if (Build.VERSION.SDK_INT >= 19) {
/* 5144 */              if (notification.actions != null) {
                            return notification.actions.length;
                        }
                        return 0;
                    }
/* 5145 */          if (Build.VERSION.SDK_INT >= 16) {
/* 5146 */              return NotificationCompatJellybean.getActionCount(notification);
                    }
                    return 0;
                }

/* 5158 */      public static Action getAction(Notification notification, int i) {
/* 5159 */          if (Build.VERSION.SDK_INT >= 20) {
/* 5160 */              return getActionCompatFromAction(notification.actions[i]);
                    }
/* 5161 */          if (Build.VERSION.SDK_INT >= 19) {
/* 5162 */              Notification.Action action = notification.actions[i];
/* 5164 */              SparseArray sparseParcelableArray = notification.extras.getSparseParcelableArray(NotificationCompatExtras.EXTRA_ACTION_EXTRAS);
/* 5169 */              return NotificationCompatJellybean.readAction(action.icon, action.title, action.actionIntent, sparseParcelableArray != null ? (Bundle) sparseParcelableArray.get(i) : null);
                    }
/* 5171 */          if (Build.VERSION.SDK_INT >= 16) {
/* 5172 */              return NotificationCompatJellybean.getAction(notification, i);
                    }
                    return null;
                }

/* 5180 */      static Action getActionCompatFromAction(Notification.Action action) {
                    RemoteInput[] remoteInputArr;
                    boolean z;
                    int semanticAction;
/* 5181 */          android.app.RemoteInput[] remoteInputs = action.getRemoteInputs();
                    if (remoteInputs == null) {
                        remoteInputArr = null;
                    } else {
/* 5185 */              RemoteInput[] remoteInputArr2 = new RemoteInput[remoteInputs.length];
/* 5186 */              for (int i = 0; i < remoteInputs.length; i++) {
/* 5187 */                  android.app.RemoteInput remoteInput = remoteInputs[i];
/* 5188 */                  remoteInputArr2[i] = new RemoteInput(remoteInput.getResultKey(), remoteInput.getLabel(), remoteInput.getChoices(), remoteInput.getAllowFreeFormInput(), remoteInput.getExtras(), null);
                        }
                        remoteInputArr = remoteInputArr2;
                    }
/* 5194 */          if (Build.VERSION.SDK_INT >= 24) {
/* 5195 */              z = action.getExtras().getBoolean("android.support.allowGeneratedReplies") || action.getAllowGeneratedReplies();
                    } else {
/* 5199 */              z = action.getExtras().getBoolean("android.support.allowGeneratedReplies");
                    }
                    boolean z2 = z;
/* 5204 */          boolean z3 = action.getExtras().getBoolean("android.support.action.showsUserInterface", true);
/* 5207 */          if (Build.VERSION.SDK_INT >= 28) {
/* 5208 */              semanticAction = action.getSemanticAction();
                    } else {
/* 5210 */              semanticAction = action.getExtras().getInt("android.support.action.semanticAction", 0);
                    }
/* 5214 */          return new Action(action.icon, action.title, action.actionIntent, action.getExtras(), remoteInputArr, null, z2, semanticAction, z3);
                }

/* 5221 */      public static List<Action> getInvisibleActions(Notification notification) {
                    Bundle bundle;
/* 5222 */          ArrayList arrayList = new ArrayList();
/* 5224 */          Bundle bundle2 = notification.extras.getBundle("android.car.EXTENSIONS");
                    if (bundle2 != null && (bundle = bundle2.getBundle("invisible_actions")) != null) {
/* 5231 */              for (int i = 0; i < bundle.size(); i++) {
/* 5232 */                  arrayList.add(NotificationCompatJellybean.getActionFromBundle(bundle.getBundle(Integer.toString(i))));
                        }
                    }
                    return arrayList;
                }

/* 5241 */      public static CharSequence getContentTitle(Notification notification) {
/* 5242 */          return notification.extras.getCharSequence(EXTRA_TITLE);
                }

/* 5250 */      public static String getCategory(Notification notification) {
/* 5251 */          if (Build.VERSION.SDK_INT >= 21) {
/* 5252 */              return notification.category;
                    }
                    return null;
                }

/* 5264 */      public static boolean getLocalOnly(Notification notification) {
/* 5265 */          if (Build.VERSION.SDK_INT >= 20) {
                        return (notification.flags & 256) != 0;
                    }
/* 5267 */          if (Build.VERSION.SDK_INT >= 19) {
/* 5268 */              return notification.extras.getBoolean(NotificationCompatExtras.EXTRA_LOCAL_ONLY);
                    }
/* 5269 */          if (Build.VERSION.SDK_INT >= 16) {
/* 5270 */              return NotificationCompatJellybean.getExtras(notification).getBoolean(NotificationCompatExtras.EXTRA_LOCAL_ONLY);
                    }
                    return false;
                }

/* 5281 */      public static String getGroup(Notification notification) {
/* 5282 */          if (Build.VERSION.SDK_INT >= 20) {
/* 5283 */              return notification.getGroup();
                    }
/* 5284 */          if (Build.VERSION.SDK_INT >= 19) {
/* 5285 */              return notification.extras.getString(NotificationCompatExtras.EXTRA_GROUP_KEY);
                    }
/* 5286 */          if (Build.VERSION.SDK_INT >= 16) {
/* 5287 */              return NotificationCompatJellybean.getExtras(notification).getString(NotificationCompatExtras.EXTRA_GROUP_KEY);
                    }
                    return null;
                }

/* 5300 */      public static boolean isGroupSummary(Notification notification) {
/* 5301 */          if (Build.VERSION.SDK_INT >= 20) {
                        return (notification.flags & 512) != 0;
                    }
/* 5303 */          if (Build.VERSION.SDK_INT >= 19) {
/* 5304 */              return notification.extras.getBoolean(NotificationCompatExtras.EXTRA_GROUP_SUMMARY);
                    }
/* 5305 */          if (Build.VERSION.SDK_INT >= 16) {
/* 5306 */              return NotificationCompatJellybean.getExtras(notification).getBoolean(NotificationCompatExtras.EXTRA_GROUP_SUMMARY);
                    }
                    return false;
                }

/* 5325 */      public static String getSortKey(Notification notification) {
/* 5326 */          if (Build.VERSION.SDK_INT >= 20) {
/* 5327 */              return notification.getSortKey();
                    }
/* 5328 */          if (Build.VERSION.SDK_INT >= 19) {
/* 5329 */              return notification.extras.getString(NotificationCompatExtras.EXTRA_SORT_KEY);
                    }
/* 5330 */          if (Build.VERSION.SDK_INT >= 16) {
/* 5331 */              return NotificationCompatJellybean.getExtras(notification).getString(NotificationCompatExtras.EXTRA_SORT_KEY);
                    }
                    return null;
                }

/* 5341 */      public static String getChannelId(Notification notification) {
/* 5342 */          if (Build.VERSION.SDK_INT >= 26) {
/* 5343 */              return notification.getChannelId();
                    }
                    return null;
                }

/* 5353 */      public static long getTimeoutAfter(Notification notification) {
/* 5354 */          if (Build.VERSION.SDK_INT >= 26) {
/* 5355 */              return notification.getTimeoutAfter();
                    }
                    return 0L;
                }

/* 5366 */      public static int getBadgeIconType(Notification notification) {
/* 5367 */          if (Build.VERSION.SDK_INT >= 26) {
/* 5368 */              return notification.getBadgeIconType();
                    }
                    return 0;
                }

/* 5378 */      public static String getShortcutId(Notification notification) {
/* 5379 */          if (Build.VERSION.SDK_INT >= 26) {
/* 5380 */              return notification.getShortcutId();
                    }
                    return null;
                }

/* 5392 */      public static int getGroupAlertBehavior(Notification notification) {
/* 5393 */          if (Build.VERSION.SDK_INT >= 26) {
/* 5394 */              return notification.getGroupAlertBehavior();
                    }
                    return 0;
                }

                @Deprecated
/* 5402 */      public NotificationCompat() {
                }
            }
