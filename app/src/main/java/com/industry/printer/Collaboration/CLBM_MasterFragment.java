package com.industry.printer.Collaboration;

import android.app.ActionBar;
import android.app.Fragment;
import android.content.ContentValues;
import android.content.Context;
import android.os.Bundle;
import android.os.Handler;
import android.os.Message;
import android.util.Patterns;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.LinearLayout;
import android.widget.TextView;

import com.industry.printer.Constants.Constants;
import com.industry.printer.MainActivity;
import com.industry.printer.R;
import com.industry.printer.Socket_Server.PCCommand;
import com.industry.printer.Utils.Debug;
import com.industry.printer.Utils.StringUtil;
import com.industry.printer.Utils.ToastUtil;

import org.json.JSONObject;

import java.io.File;
import java.io.IOException;
import java.net.InetAddress;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.util.ArrayList;
import java.util.List;
import java.util.Timer;
import java.util.TimerTask;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

/*
onAttach()          → 关联到 Activity（Context 可用）
onCreate()          → Fragment 初始化（savedInstanceState 可用）
onCreateView()      → 创建视图（返回 View）
onViewCreated()     → 视图创建完成（推荐在此初始化 View）
onActivityCreated() → 已废弃
onViewStateRestored() → 视图状态恢复完成
onStart()           → 可见（与 Activity onStart 对应）
onResume()          → 可交互（与 Activity onResume 对应）
onPause()           → 失去焦点
onStop()            → 不可见
onSaveInstanceState() → 保存状态
onDestroyView()     → 销毁视图（View 置空）
onDestroy()         → Fragment 销毁
onDetach()          → 与 Activity 解绑（Context 失效）
 */
public class CLBM_MasterFragment extends Fragment {
    private static final String TAG = CLBM_MasterFragment.class.getSimpleName();

    private Context mContext;

    private LinearLayout mClientView;
    private TextView mStartPrintBtn;
    private TextView mStopPrintBtn;

    private ExecutorService mFindExecutor;
    private Timer mTimer;
    private volatile int mFindingCount;      // 记录搜索完成数量，当==0时表示搜索完成，未完成之前不再启用新的搜索
    private String mSelfIpAddress;
    private List<CLBM_Device> mDevices;

    public static final int MSG_ADD_DEVICE = 10001;
    public static final int MSG_REMOVE_DEVICE = 10002;
    public static final int MSG_CMD_FAILED = 10003;
    public static final int MSG_CMD_SUCCEEDED = 10004;

    public Handler mHandler = new Handler() {
        public void handleMessage(Message msg) {
            switch(msg.what) {
                case MSG_ADD_DEVICE:
                    addDevice((CLBM_Device) msg.obj);
                    break;
                case MSG_REMOVE_DEVICE:
                    break;
                case MSG_CMD_SUCCEEDED:
                    ToastUtil.show(mContext, (String)msg.obj);
                    break;
                case MSG_CMD_FAILED:
                    ToastUtil.show(mContext, (String)msg.obj);
                    break;
                default:
                    break;
            }
        }
    };

    public CLBM_MasterFragment() {
        mSelfIpAddress = null;
        mFindingCount = 0;
        mTimer = new Timer();
        mDevices = new ArrayList<CLBM_Device>();
    }

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
    }

    @Override
    public View onCreateView(LayoutInflater inflater, ViewGroup container, Bundle savedInstanceState) {
        return inflater.inflate(R.layout.clb_master, container, false);
    }

    @Override
    public void onViewCreated(View view, Bundle savedInstanceState) {
        super.onViewCreated(view, savedInstanceState);

        mContext = this.getActivity();

        mClientView = (LinearLayout) view.findViewById(R.id.client_area);
        mStartPrintBtn = (TextView) view.findViewById(R.id.tv_start);
        mStartPrintBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                final CountDownLatch cdl = new CountDownLatch(mDevices.size());
                final ContentValues cv = new ContentValues();
                cv.put("Result", true);
                for(final CLBM_Device dev : mDevices) {
                    dev.startPrint(new CLBM_CmdTransferListener() {
                        @Override
                        public void onRecv(String recv) {
                            cdl.countDown();
                            if(recv.startsWith(Constants.PC_RESULT_ERR)) {
                                mHandler.obtainMessage(MSG_CMD_FAILED, dev.getIPAddress() + " failed to launch print");
                                cv.put("Result", false);
                            }
                        }
                    });
                }
                try {
                    cdl.await();
                } catch(InterruptedException e) {
                    e.printStackTrace();
                }
                if(cv.getAsBoolean("Result")) {
                    mHandler.obtainMessage(MSG_CMD_SUCCEEDED, "Succeeded to launch print").sendToTarget();
                }
            }
        });
        mStopPrintBtn = (TextView) view.findViewById(R.id.tv_stop);
        mStopPrintBtn.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View v) {
                final CountDownLatch cdl = new CountDownLatch(mDevices.size());
                final ContentValues cv = new ContentValues();
                cv.put("Result", true);
                for(final CLBM_Device dev : mDevices) {
                    dev.stopPrint(new CLBM_CmdTransferListener() {
                        @Override
                        public void onRecv(String recv) {
                            cdl.countDown();
                            if(recv.startsWith(Constants.PC_RESULT_ERR)) {
                                mHandler.obtainMessage(MSG_CMD_FAILED, dev.getIPAddress() + " failed to stop print");
                                cv.put("Result", false);
                            }
                        }
                    });
                }
                try {
                    cdl.await();
                } catch(InterruptedException e) {
                    e.printStackTrace();
                }
                if(cv.getAsBoolean("Result")) {
                    mHandler.obtainMessage(MSG_CMD_SUCCEEDED, "Succeeded to stop print").sendToTarget();
                }
            }
        });

        mFindExecutor = Executors.newFixedThreadPool(20);
        clearMessageTmpFolder();
        mTimer.schedule(new TimerTask() {
            @Override
            public void run() {
                findPrinters();
            }
        }, 3000L, 3000L);
        Debug.i(TAG, "Start as Master");
    }

    private void clearMessageTmpFolder() {
        File rootFile = new File(CLB_Constants.CollaborationWorkPath);
        if(rootFile.exists()) {
            String[] files = rootFile.list();
            for(String f : files) {
                File file = new File(CLB_Constants.CollaborationWorkPath + File.separator + f);
                file.delete();
            }
        } else {
            rootFile.mkdir();
        }
    }

    @Override
    public void onResume() {
        super.onResume();
        CLB_LocalMessage lm = CLB_LocalMessage.getInstance();
        lm.createMessageList();
    }

    private CLBM_Device findDevice(String ipAddr) {
        for(CLBM_Device dev : mDevices) {
            if(dev.getIPAddress().equals(ipAddr)) {
                return dev;
            }
        }
        return null;
    }

    private void addDevice(CLBM_Device dev) {
        if(dev.getIPAddress().equals(mSelfIpAddress)) dev.setDevID("Self");
        for(CLBM_Device d : mDevices) {
            if(d.getIPAddress().equals(dev.getIPAddress())) {
                d.setSocket(dev.getSocket());
                return;
            }
        }
        mDevices.add(dev);
        CLBM_DeviceView devViewClass = new CLBM_DeviceView(mContext, dev);
        View devView = devViewClass.createView();
        LinearLayout.LayoutParams lp = new LinearLayout.LayoutParams(LinearLayout.LayoutParams.WRAP_CONTENT, LinearLayout.LayoutParams.MATCH_PARENT);
        devView.setLayoutParams(lp);
        mClientView.addView(devView);
    }

    private void findPrinters() {
        if(mFindingCount > 0) return;          // 前面的查找打印操作还没有完成，跳过一次

        if(null == mSelfIpAddress) {            // 还没有本机的IP地址，先取得本机的IP地址
            String addr = MainActivity.getLocalIpAddress();
            if(null != addr && Patterns.IP_ADDRESS.matcher(addr).matches()) {
                Debug.d(TAG, "本机IP: " + addr);
                mSelfIpAddress = addr;
                handShakeWith(addr);
            } else {
                return;                         // 获得本机IP地址失败，返回
            }
        }

        String subnet = mSelfIpAddress.substring(0, mSelfIpAddress.lastIndexOf('.'));
        Debug.d(TAG, "扫描网段: " + subnet + ".1~254");

        mFindingCount = 254;
        for (int i=0; i<254; i++) {
            final String targetIp = subnet + "." + (i+1);
            mFindExecutor.execute(new Runnable() {
                @Override
                public void run() {
                    try {
                        if (!targetIp.equals(mSelfIpAddress) && findDevice(targetIp) == null) {        // 如果发现的IP地址还没有被记录为合格设备，则尝试预期对话
                            InetAddress addr = InetAddress.getByName(targetIp);
                            if (addr.isReachable(1000)) {
                                Debug.d(TAG, "发现设备: " + targetIp);
                                handShakeWith(targetIp);
                            }
                        }
                    } catch (Exception e) {
                        e.printStackTrace();
                    } finally {
                        synchronized (mTimer) {
                            mFindingCount--;
                        }
                    }
                }
            });
        }
        Debug.d(TAG, "Done. ");
    }

    public void handShakeWith(final String ipAddr) {
        mFindExecutor.execute(new Runnable() {
            @Override
            public void run() {
                try {
                    final Socket socket = new Socket();
                    socket.setSoTimeout(30*1000);

                    Debug.d(TAG, "Connect to: [" + ipAddr + "]");
                    socket.connect(new InetSocketAddress(ipAddr, CLB_Constants.PORT),1000);
                    CLBM_Transport transport = new CLBM_Transport(socket);

                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_SAY_HELLO);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, "");
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, ipAddr);
                    transport.sendCmd(jsonObject.toString(), new CLBM_CmdTransferListener() {
                        @Override
                        public void onRecv(String recv) {
                            if (!StringUtil.isEmpty(recv) && recv.startsWith(CLB_Constants.CMD_SAY_HELLO)) {
                                mHandler.obtainMessage(MSG_ADD_DEVICE, new CLBM_Device("", ipAddr, socket, ipAddr.equals(mSelfIpAddress))).sendToTarget();
                            }
                        }
                    });
                } catch (Exception e) {
                    Debug.d(TAG, "Connection failed to: [" + ipAddr + "]");
//                    e.printStackTrace();
                }
            }
        });
    }
}
