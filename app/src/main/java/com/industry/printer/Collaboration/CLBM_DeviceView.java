package com.industry.printer.Collaboration;

import android.content.Context;
import android.graphics.Color;
import android.os.Handler;
import android.os.Message;
import android.view.LayoutInflater;
import android.view.View;
import android.widget.AdapterView;
import android.widget.LinearLayout;
import android.widget.ListView;
import android.widget.ProgressBar;
import android.widget.ScrollView;
import android.widget.TextView;

import com.industry.printer.R;
import com.industry.printer.ui.KZListView.KZListView;

import java.util.HashMap;
import java.util.Timer;
import java.util.TimerTask;

public class CLBM_DeviceView {
    private static final String TAG = CLBM_DeviceView.class.getSimpleName();

    private Context mContext;

    private CLBM_Device mDevice;

    private View mRootView;
    private LinearLayout mTitleArea;
    private TextView mDeleteBtn;
    private TextView mDeviceName;
    private TextView mDeviceSubName;
    private TextView mRefreshBtn;

    private ListView mDevStatusList;
    private CLBM_DevStatusLVAdapter mDevStatusLVAdapter;

    private ListView mDevDataList;
    private CLBM_DevDataLVAdapter mDevDataLVAdapter;

    private LinearLayout mMessagePage;
    private KZListView mMessageList;
    private CLBM_DevMessageLVAdapter mDevMessageLVAdapter;
    private TextView mPullRemoteMessage;
    private TextView mOpenLocalMessage;
    private TextView mPushLocalMessage;

    private LinearLayout mSettingsPage;
    private ListView mSettingsList;
    private TextView mPullRemoteSettings;
    private TextView mOpenLocalSettings;
    private TextView mPushLocalSettings;

    private ScrollView mMaintainancePage;
    private TextView mDownloadAPKLog;
    private TextView mUpgradeApkBtn;
    private TextView mUpgradeFpgaKoBtn;
    private TextView mUpgradeGpioKoBtn;
    private TextView mUpgradeIDSS19;
    private TextView mUpgradePDS19;
    private TextView mUpgradeFPGA19;

    private LinearLayout mProcessArea;
    private ProgressBar mProcessBar;
    private TextView mProcessPercentage;
    private TextView mProcessNote;

    private TextView mAlertMsg;

    private TextView mStatusBtn;
    private TextView mDataBtn;
    private TextView mMessageBtn;
    private TextView mSettingsBtn;
    private TextView mMaintainanceBtn;

    private View mCurrentBtn;          // mStatusBtn, mDataBtn, mMessageBtn, mSettingsBtn, mMaintainanceBtn 其中的一个
    private HashMap<View, View> mBtn2Page; // 保存按键与页面的对应关系。即：mStatusBtn: mDevStatusList, mDataBtn: mDevDataList, mMessageBtn: mMessagePage, mSettingsBtn: mSettingsPage, mMaintainanceBtn: mMaintainancePage

    private Handler mCallback;
    private Timer mTimer;

    public static final int MSG_DEVICE_CONNECTED = 10001;
    public static final int MSG_DEVICE_DISCONNECTED = 10002;
    public static final int MSG_TRANSFER_TIMEOUT = 10003;
    public static final int MSG_SHOW_NOTICE = 10004;
    public static final int MSG_STATUS_UPDATED = 10005;
    public static final int MSG_DATA_UPDATED = 10006;
    public static final int MSG_MESSAGE_UPDATED = 10007;

    public static final int MSG_START_PROGRESS = 20001;
    public static final int MSG_UPDATE_PROGRESS = 20002;
    public static final int MSG_FINISH_PROGRESS = 20003;

    public Handler mHandler = new Handler() {
        public void handleMessage(Message msg) {
            switch(msg.what) {
                case MSG_DEVICE_CONNECTED:
                    mAlertMsg.setVisibility(View.GONE);
                    break;
                case MSG_STATUS_UPDATED:
                    mAlertMsg.setVisibility(View.GONE);
                    mDevStatusLVAdapter.notifyDataChanged();
                    break;
                case MSG_DATA_UPDATED:
                    mAlertMsg.setVisibility(View.GONE);
                    mDevDataLVAdapter.notifyDataChanged();
                    break;
                case MSG_MESSAGE_UPDATED:
                    mAlertMsg.setVisibility(View.GONE);
                    mDevMessageLVAdapter.notifyDataChanged();
                    break;
                case MSG_DEVICE_DISCONNECTED:
                    mAlertMsg.setBackgroundResource(R.color.red);
                    mAlertMsg.setText(CLB_Contants.ERR_DISCONNECTED);
                    mAlertMsg.setTextColor(Color.WHITE);
                    mAlertMsg.setVisibility(View.VISIBLE);
                    break;
                case MSG_TRANSFER_TIMEOUT:
                    mAlertMsg.setBackgroundResource(R.color.orange);
                    mAlertMsg.setText(CLB_Contants.ERR_TIMEOUT);
                    mAlertMsg.setTextColor(Color.BLACK);
                    mAlertMsg.setVisibility(View.VISIBLE);
                    break;
                case MSG_SHOW_NOTICE:
                    mAlertMsg.setBackgroundResource(R.color.white);
                    mAlertMsg.setText((String)msg.obj);
                    mAlertMsg.setTextColor(Color.BLACK);
                    mAlertMsg.setVisibility(View.VISIBLE);
                    break;
                case MSG_START_PROGRESS:
                    mProcessArea.setVisibility(View.VISIBLE);
                    mProcessPercentage.setText(String.format("%02d.%02d%%", msg.arg1/100, msg.arg1%100));
                    mProcessNote.setText((String)msg.obj);
                    break;
                case MSG_UPDATE_PROGRESS:
                    mProcessPercentage.setText(String.format("%02d.%02d%%", msg.arg1/100, msg.arg1%100));
                    break;
                case MSG_FINISH_PROGRESS:
                    mProcessArea.setVisibility(View.GONE);
                    break;
                default:
                    break;
            }
        }
    };


    public CLBM_DeviceView(Context ctx, CLBM_Device dev) {
        mContext = ctx;
        mDevice = dev;
        mBtn2Page = new HashMap<>();
    }

    public CLBM_Device getDevice() {
        return mDevice;
    }

    public View createView() {
        mRootView = LayoutInflater.from(mContext).inflate(R.layout.clb_device, null);

        mTitleArea = (LinearLayout)mRootView.findViewById(R.id.title_area);
        mDeleteBtn = (TextView)mRootView.findViewById(R.id.btn_delete);
        mDeviceName = (TextView)mRootView.findViewById(R.id.device_name);
        mDeviceSubName = (TextView)mRootView.findViewById(R.id.device_subname);
        if(!mDevice.getDevID().isEmpty()) {
            mDeviceName.setText(mDevice.getDevID());
            mDeviceSubName.setText(mDevice.getIPAddress());
        } else {
            mDeviceName.setText(mDevice.getIPAddress());
        }
        mRefreshBtn = (TextView)mRootView.findViewById(R.id.btn_refresh);

        mDevStatusList = (ListView)mRootView.findViewById(R.id.status_list);
        mDevStatusLVAdapter = new CLBM_DevStatusLVAdapter(mContext);
        mDevStatusList.setAdapter(mDevStatusLVAdapter);

        mDevDataList = (ListView)mRootView.findViewById(R.id.data_list);
        mDevDataLVAdapter = new CLBM_DevDataLVAdapter(mContext);
        mDevDataList.setAdapter(mDevDataLVAdapter);

        mMessagePage = (LinearLayout)mRootView.findViewById(R.id.message_page);
        mMessageList = (KZListView)mRootView.findViewById(R.id.message_list);
        mDevMessageLVAdapter = new CLBM_DevMessageLVAdapter(mContext, mDevice, mHandler);
        mMessageList.setAdapter(mDevMessageLVAdapter);
        mMessageList.setOnItemClickListener(new AdapterView.OnItemClickListener() {
            @Override
            public void onItemClick(AdapterView<?> parent, View view, int position, long id) {
                mDevMessageLVAdapter.onItemSelected(position);
                mHandler.sendEmptyMessage(MSG_MESSAGE_UPDATED);
            }
        });

        mPullRemoteMessage = (TextView)mRootView.findViewById(R.id.btn_pull_message);
        mPullRemoteMessage.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                mOpenLocalMessage.setBackgroundResource(R.drawable.bg_small_button_normal);
                mPullRemoteMessage.setBackgroundResource(R.drawable.bg_small_button_selected);
                mDevMessageLVAdapter.setActiveSide(CLBM_DevMessageLVAdapter.MESSAGE_SIDE_REMOTE);
                mPushLocalMessage.setText("Select");
            }
        });

        mOpenLocalMessage = (TextView)mRootView.findViewById(R.id.btn_open_local_message);
        mOpenLocalMessage.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                mPullRemoteMessage.setBackgroundResource(R.drawable.bg_small_button_normal);
                mOpenLocalMessage.setBackgroundResource(R.drawable.bg_small_button_selected);
                mDevMessageLVAdapter.setActiveSide(CLBM_DevMessageLVAdapter.MESSAGE_SIDE_LOCAL);
                mPushLocalMessage.setText("Send");
            }
        });
        mPushLocalMessage = (TextView)mRootView.findViewById(R.id.btn_push_local_message);
        mPushLocalMessage.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                mDevMessageLVAdapter.onActionBtnPushed();
            }
        });

        mSettingsPage = (LinearLayout) mRootView.findViewById(R.id.settings_page);
        mSettingsList = (ListView)mRootView.findViewById(R.id.settings_list);
        mPullRemoteSettings = (TextView)mRootView.findViewById(R.id.btn_pull_settings);
        mOpenLocalSettings = (TextView)mRootView.findViewById(R.id.btn_open_local_settings);
        mPushLocalSettings = (TextView)mRootView.findViewById(R.id.btn_push_local_settings);

        mMaintainancePage = (ScrollView)mRootView.findViewById(R.id.maintenance_page);
        mDownloadAPKLog = (TextView)mRootView.findViewById(R.id.btn_download_apklog);
        mUpgradeApkBtn = (TextView)mRootView.findViewById(R.id.btn_upgrade_apk);
        mUpgradeFpgaKoBtn = (TextView)mRootView.findViewById(R.id.btn_upgrade_fpga_ko);
        mUpgradeGpioKoBtn = (TextView)mRootView.findViewById(R.id.btn_upgrade_extgpio_ko);
        mUpgradeIDSS19 = (TextView)mRootView.findViewById(R.id.btn_upgrade_ids_s19);
        mUpgradePDS19 = (TextView)mRootView.findViewById(R.id.btn_upgrade_pd_s19);
        mUpgradeFPGA19 = (TextView)mRootView.findViewById(R.id.btn_upgrade_fpga_bin);

        mProcessArea = (LinearLayout)mRootView.findViewById(R.id.progress_area);
        mProcessBar = (ProgressBar)mRootView.findViewById(R.id.processing);
        mProcessPercentage = (TextView)mRootView.findViewById(R.id.progress_percentage);
        mProcessNote = (TextView)mRootView.findViewById(R.id.progress_note);

        mAlertMsg = (TextView)mRootView.findViewById(R.id.alert_message);

        mStatusBtn = (TextView)mRootView.findViewById(R.id.btn_status);
        mBtn2Page.put(mStatusBtn, mDevStatusList);
        mStatusBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                onPageSelectBtnClicked(mStatusBtn);
            }
        });
        mDataBtn = (TextView)mRootView.findViewById(R.id.btn_data);
        mBtn2Page.put(mDataBtn, mDevDataList);
        mDataBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                onPageSelectBtnClicked(mDataBtn);
            }
        });
        mMessageBtn = (TextView)mRootView.findViewById(R.id.btn_message);
        mBtn2Page.put(mMessageBtn, mMessagePage);
        mMessageBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                onPageSelectBtnClicked(mMessageBtn);
            }
        });
        mSettingsBtn = (TextView)mRootView.findViewById(R.id.btn_settings);
        mBtn2Page.put(mSettingsBtn, mSettingsPage);
        mSettingsBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                onPageSelectBtnClicked(mSettingsBtn);
            }
        });
        mMaintainanceBtn = (TextView)mRootView.findViewById(R.id.btn_maintainance);
        mBtn2Page.put(mMaintainanceBtn, mMaintainancePage);
        mMaintainanceBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                onPageSelectBtnClicked(mMaintainanceBtn);
            }
        });

        mCurrentBtn = null;
        onPageSelectBtnClicked(mStatusBtn);

        mTimer = new Timer();
        mTimer.scheduleAtFixedRate(new TimerTask() {
            @Override
            public void run() {
                mDevice.getPrinterStatus(new CLBM_CmdTransferListener() {
                    @Override
                    public void onRecv(String recv) {
                        if(null == recv) {
                            mHandler.sendEmptyMessage(MSG_DEVICE_DISCONNECTED);
                        } else if(recv.isEmpty()) {
                            mHandler.sendEmptyMessage(MSG_TRANSFER_TIMEOUT);
                        } else {
                            if(mDevStatusLVAdapter.updateStatusData(recv))
                            mHandler.sendEmptyMessage(MSG_STATUS_UPDATED);
                        }
                    }
                });
            }
        }, 1000L, 3000L);

        return mRootView;
    }

    public void setCallback(Handler handler) {
        mCallback = handler;
    }

    private void onPageSelectBtnClicked(View btnView) {
        if(null != mCurrentBtn) {
            mCurrentBtn.setBackgroundResource(R.drawable.bg_small_button_normal);
            mBtn2Page.get(mCurrentBtn).setVisibility(View.GONE);
        }
        mCurrentBtn = btnView;
        if(null != mCurrentBtn) {
            mCurrentBtn.setBackgroundResource(R.drawable.bg_small_button_selected);
            mBtn2Page.get(mCurrentBtn).setVisibility(View.VISIBLE);
            if(mBtn2Page.get(mCurrentBtn).equals(mDevDataList)) {
                mDevice.getPrinterData(new CLBM_CmdTransferListener() {
                    @Override
                    public void onRecv(String recv) {
                        if(null == recv) {
                            mHandler.sendEmptyMessage(MSG_DEVICE_DISCONNECTED);
                        } else if(recv.isEmpty()) {
                            mHandler.sendEmptyMessage(MSG_TRANSFER_TIMEOUT);
                        } else {
                            if(mDevDataLVAdapter.updatePrinterData(recv))
                                mHandler.sendEmptyMessage(MSG_DATA_UPDATED);
                        }
                    }
                });
            }
            if(mBtn2Page.get(mCurrentBtn).equals(mMessagePage)) {
                mHandler.sendEmptyMessage(MSG_MESSAGE_UPDATED);
            }
        }
    }
}
