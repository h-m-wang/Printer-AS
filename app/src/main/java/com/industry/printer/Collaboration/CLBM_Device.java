package com.industry.printer.Collaboration;

import com.industry.printer.Utils.Configs;
import com.industry.printer.Utils.Debug;

import java.net.Socket;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public class CLBM_Device {
    private static final String TAG = CLBM_Device.class.getSimpleName();

    private String mDevID;
    private String mIPAddress;
    private CLBM_Transport mTransport;
    private boolean mConnected;
    private ExecutorService mCmdExecutor;

    public CLBM_Device(String id, String ip, Socket socket) {
        mDevID = id;
        mIPAddress = ip;
        mTransport = new CLBM_Transport(socket);
        mConnected = false;
        mCmdExecutor = Executors.newFixedThreadPool(10);     // 同时只允许一个命令执行
    }

    public void setDevID(String id) {
        mDevID = id;
    }

    public String getDevID() {
        return mDevID;
    }

    public void setIPAddress(String addr) {
        mIPAddress = addr;
    }

    public String getIPAddress() {
        return mIPAddress;
    }

    public void setSocket(Socket socket) {
        mTransport.setSocket(socket);
    }

    public Socket getSocket() {
        return mTransport.getSocket();
    }

    public void setConnected(boolean conState) {
        mConnected = conState;
    }

    public boolean isConnected() {
        return mConnected;
    }

    public void getPrinterStatus(final CLBM_CmdTransferListener l) {
        Debug.d(TAG, "Enter getPrinterStatus");
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                String cmd = "000C|0000|" + CLB_Contants.CMD_GET_PRINTER_STATUS + "|0000|0000|0000|0|0000|0D0A";
                mTransport.sendCmd(cmd, l);
                Debug.d(TAG, "getPrinterStatus done");
            }
        });
    }

    public void getPrinterData(final CLBM_CmdTransferListener l) {
        Debug.d(TAG, "Enter getPrinterData");
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                String cmd = "000C|0000|" + CLB_Contants.CMD_GET_PRINTER_DATA + "|0000|0000|0000|0|0000|0D0A";
                mTransport.sendCmd(cmd, l);
                Debug.d(TAG, "getPrinterData done");
            }
        });
    }

    public void getMessageList(final CLBM_CmdTransferListener l) {
        Debug.d(TAG, "Enter getMessageList");
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                String cmd = "000C|0000|" + CLB_Contants.CMD_GET_MSG_LIST + "|0000|0000|0000|0|0000|0D0A";
                mTransport.sendCmd(cmd, l);
                Debug.d(TAG, "getMessageList done");
            }
        });
    }

    public void getMessagePreview(final String title, final String savePath, final CLBM_FileTransferListener l) {
        Debug.d(TAG, "Enter getMessagePreview");
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                String cmd = "000C|0000|" + CLB_Contants.CMD_GET_MSG_PREVIEW + "|" + title + "|0000|0000|0|0000|0D0A";
                mTransport.recvFile(cmd, savePath, l);
                Debug.d(TAG, "getMessagePreview done");
            }
        });
    }

    public void sendFileToRemote(final String src, final String dst, final CLBM_FileTransferListener l) {
        Debug.d(TAG, "Enter sendFileToRemote");
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                String cmd = "000B|0000|300|%s|%d|0000|0|0000|0D0A";
                mTransport.sendFile(cmd, src, dst, l);
                Debug.d(TAG, "sendFileToRemote done");
            }
        });
    }

    public void selectRemoteMessage(final String msg, final CLBM_CmdTransferListener l) {
        Debug.d(TAG, "Enter selectRemoteMessage");
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                String cmd = "000C|0000|" + CLB_Contants.CMD_SEL_MSG + "|" + msg + "|0000|0000|0|0000|0D0A";
                mTransport.sendCmd(cmd, l);
                Debug.d(TAG, "selectRemoteMessage done");
            }
        });
    }

    public void startPrint(final CLBM_CmdTransferListener l) {
        Debug.d(TAG, "Enter startPrint");
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                String cmd = "000B|0000|100|/mnt/sdcard/MSG/1/|0|0000|0|0000|0D0A";
                mTransport.sendCmd(cmd, l);
            }
        });
    }

    public void sendSettings(final CLBM_FileTransferListener l) {
        Debug.d(TAG, "Enter sendSettings");
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                final String src = Configs.CONFIG_PATH_FLASH + Configs.SYSTEM_CONFIG_DIR + "/system_config.1.xml";
                String cmd = "000B|0000|300|%s|%d|0000|0|0000|0D0A";
//                    dev.sendFile(cmd, src, "/mnt/sdcard/system/system_config.xml", new FileTransferListener() {
                mTransport.sendFile(cmd, src, "/mnt/sdcard/system/system_config_test.xml", new CLBM_FileTransferListener() {
                    @Override
                    public void onRecv(String recv) {
                        Debug.d(TAG, recv);
                        if (null != l) l.onRecv(recv);
                    }

                    @Override
                    public void onProgress(float percentage) {
//                            Debug.d(TAG, "Progress: " + String.format("%.2f%%", percentage * 100.0f));
                        if (null != l) l.onProgress(percentage);
                    }
                });
            }
        });
    }

    public void upgradeAPK(final CLBM_FileTransferListener l) {
        Debug.d(TAG, "Enter upgradeAPK");
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
//                    if(ConfigPath.getUpgradePath() == null) return;
//                    String src = ConfigPath.getUpgradePath() + Configs.UPGRADE_APK_FILE;
                String src = "/sdcard/Printer.apk";
                String cmd = "000C|0000|UpgradeAPK|%s|%d|0000|0|0000|0D0A";
//                    dev.sendFile(cmd, src, "/data/audio_d/Printer.apk", new FileTransferListener() {
                mTransport.sendFile(cmd, src, "/sdcard/PrinterTest.apk", new CLBM_FileTransferListener() {
                    @Override
                    public void onRecv(String recv) {
                        Debug.d(TAG, recv);
                        if(null != l) l.onRecv(recv);
                    }
                    @Override
                    public void onProgress(float percentage) {
//                            Debug.d(TAG, "Progress: " + String.format("%.2f%%", percentage * 100.0f));
                        if(null != l) l.onProgress(percentage);
                    }
                });
            }
        });
    }
}
