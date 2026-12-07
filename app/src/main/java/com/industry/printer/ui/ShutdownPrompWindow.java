package com.industry.printer.ui;

import android.app.Activity;
import android.app.AlertDialog;
import android.content.Context;
import android.content.DialogInterface;
import android.graphics.Color;
import android.graphics.Matrix;
import android.graphics.drawable.ColorDrawable;
import android.view.GestureDetector;
import android.view.Gravity;
import android.view.LayoutInflater;
import android.view.MotionEvent;
import android.view.View;
import android.view.ViewGroup;
import android.view.Window;
import android.view.WindowManager;
import android.widget.ImageView;
import android.widget.PopupWindow;
import android.widget.RadioButton;
import android.widget.RelativeLayout;
import android.widget.TextView;

import com.industry.printer.DataTransferThread;
import com.industry.printer.FileFormat.SystemConfigFile;
import com.industry.printer.PHeader.PrinterNozzle;
import com.industry.printer.R;
import com.industry.printer.Utils.Debug;
import com.industry.printer.Utils.PackageInstaller;
import com.industry.printer.Utils.ToastUtil;
import com.industry.printer.WelcomeActivity;
import com.industry.printer.hardware.FpgaGpioOperation;
import com.industry.printer.hardware.Hp22mm;
import com.industry.printer.hardware.Hp22mmSCManager;
import com.industry.printer.hardware.IInkDevice;
import com.industry.printer.hardware.InkManagerFactory;
import com.industry.printer.ui.CustomerDialog.ConfirmDialog;
import com.industry.printer.ui.CustomerDialog.DialogListener;

import java.util.concurrent.CountDownLatch;

public class ShutdownPrompWindow {
    public static final String TAG = ShutdownPrompWindow.class.getSimpleName();

//    private Context mContext;
    private Activity mActivity;
    private PopupWindow mPopupWindow;
    private TextView mShutdownBtn;
    private boolean mIsShutdown;
    private float mLastBrightness;
    private View mPopupView;
    private RelativeLayout mShowArea;
    private View mAnchorView;

    private static ShutdownPrompWindow mInstance;

    public static ShutdownPrompWindow getInstance(Activity act) {
        if(null == mInstance) {
            mInstance = new ShutdownPrompWindow(act);
        }
        return mInstance;
    }

    private ShutdownPrompWindow(Activity act) {
        mActivity = act;
        mIsShutdown = false;
    }

    public void show(final View v) {
        mAnchorView = v;
        mPopupView = LayoutInflater.from(mActivity).inflate(R.layout.shutdown_popwin_layout, null);

        mPopupWindow = new PopupWindow(mPopupView, ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT, true);
        mPopupWindow.setBackgroundDrawable(new ColorDrawable(Color.parseColor("#CC000000")));
        mPopupWindow.setOutsideTouchable(true);
        mPopupWindow.setTouchable(true);
        mPopupWindow.update();

        mShowArea = (RelativeLayout) mPopupView.findViewById(R.id.show_area);

        ImageView cancel = (ImageView) mPopupView.findViewById(R.id.cancel);
        cancel.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                mPopupWindow.dismiss();
                if(mAnchorView instanceof RadioButton) ((RadioButton)mAnchorView).setChecked(true);
            }
        });

        mShutdownBtn = (TextView) mPopupView.findViewById(R.id.shutdown_btn);
        mShutdownBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                DataTransferThread dt = DataTransferThread.getInstance(mActivity);
                if(null != dt && dt.isRunning()) {
                    ToastUtil.show(mActivity, R.string.str_state_printing);
                    return;
                }

                ConfirmDialog cDialog = new ConfirmDialog(mActivity, R.string.str_shutdown_alert_msg);
                cDialog.setListener(new DialogListener() {
                    @Override
                    public void onConfirm() {
                        if(SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_HEAD_TYPE) == PrinterNozzle.MessageType.NOZZLE_INDEX_108MM) {
                            Hp22mm.gUartErrorTimeout = true;        // 借用Hp22mm.gUartErrorTimeout这个变量来调整R0下发的内容，R10的内容用来决定墨袋的供电。=true停止供电，=false开始供电
                            FpgaGpioOperation.updateSettings(mActivity, null, FpgaGpioOperation.SETTING_TYPE_NORMAL);
                        }
                        final IInkDevice scm = InkManagerFactory.inkManager(mActivity);
                        if(scm instanceof Hp22mmSCManager) {
                            ((Hp22mmSCManager) scm).standby();
                        }
                        Window window = mActivity.getWindow();
                        WindowManager.LayoutParams localLP = window.getAttributes();
                        mLastBrightness = localLP.screenBrightness;
                        float f = 0f;
                        localLP.screenBrightness = f;
                        window.setAttributes(localLP);
                        mShowArea.setVisibility(View.GONE);
                        mIsShutdown = true;
                    }
                    @Override
                    public void onCancel() {
                    }
                });
                cDialog.show();
            }
        });

        mPopupView.setOnTouchListener(new View.OnTouchListener() {
            @Override
            public boolean onTouch(View v, MotionEvent event) {
                Debug.d(TAG, "Double Clicked");
                return mGestureDetector.onTouchEvent(event);
            }
        });

        mPopupWindow.showAtLocation(v, Gravity.NO_GRAVITY, 0, 0);
    }
    private int Count = 0;
    private GestureDetector mGestureDetector = new GestureDetector(mActivity, new GestureDetector.SimpleOnGestureListener() {
        @Override
        public boolean onDown(MotionEvent e) {
            return true;
        }
        @Override
        public boolean onDoubleTap(MotionEvent e) {
            Debug.d(TAG, "Double Clicked");
            if(mIsShutdown) {
                Count = 0;
                final AlertDialog d = new AlertDialog.Builder(mActivity)
                        .setMessage("Waking up..." + (++Count))
                        .setOnDismissListener(new DialogInterface.OnDismissListener() {
                            @Override
                            public void onDismiss(DialogInterface dialog) {
                            }
                        })
                        .create();
                d.show();
                final IInkDevice scm = InkManagerFactory.inkManager(mActivity);
                if(scm instanceof Hp22mmSCManager) {
                    if(((Hp22mmSCManager) scm).mReInitialization == 1) return true;
                    ((Hp22mmSCManager) scm).mReInitialization = 3;
                    new Thread(new Runnable() {
                        @Override
                        public void run() {
                            while(((Hp22mmSCManager) scm).mReInitialization != 2) {
                                if(((Hp22mmSCManager) scm).mReInitialization == 3) {
                                    ((Hp22mmSCManager) scm).mReInitialization = 1;
                                    mAnchorView.post(new Runnable() {
                                        @Override
                                        public void run() {
                                            d.setMessage("Waking up..." + (++Count));
                                        }
                                    });
                                    if(SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_HEAD_TYPE) == PrinterNozzle.MessageType.NOZZLE_INDEX_108MM) {
                                        Hp22mm.gUartErrorTimeout = true;        // 借用Hp22mm.gUartErrorTimeout这个变量来调整R0下发的内容，R10的内容用来决定墨袋的供电。=true停止供电，=false开始供电
                                        FpgaGpioOperation.updateSettings(mActivity, null, FpgaGpioOperation.SETTING_TYPE_NORMAL);
                                        try {Thread.sleep(1000);} catch (Exception e) {}
                                        Hp22mm.gUartErrorTimeout = false;
                                        FpgaGpioOperation.updateSettings(mActivity, null, FpgaGpioOperation.SETTING_TYPE_NORMAL);
                                        try {Thread.sleep(3000);} catch (Exception e) {}
                                    }
                                    ((Hp22mmSCManager) scm).reInit();
                                }
                                try{Thread.sleep(1000);} catch(Exception e){}
                            }
                            ((Hp22mmSCManager) scm).mReInitialization = 0;
                            mAnchorView.post(new Runnable() {
                                @Override
                                public void run() {
                                    Window window = mActivity.getWindow();
                                    WindowManager.LayoutParams localLP = window.getAttributes();
                                    localLP.screenBrightness = mLastBrightness;
                                    window.setAttributes(localLP);
                                    mShowArea.setVisibility(View.VISIBLE);
                                    mIsShutdown = false;
                                    mPopupWindow.dismiss();
                                    if(mAnchorView instanceof RadioButton) ((RadioButton)mAnchorView).setChecked(true);
                                }
                            });
                        }
                    }).start();
                }
            }
            return true;
        }
        @Override
        public boolean onSingleTapConfirmed(MotionEvent e) {
            return super.onSingleTapUp(e);
        }
    });
}
