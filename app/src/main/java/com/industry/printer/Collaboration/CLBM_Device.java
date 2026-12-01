package com.industry.printer.Collaboration;

import com.industry.printer.Utils.ConfigPath;
import com.industry.printer.Utils.Configs;
import com.industry.printer.Utils.Debug;
import com.industry.printer.Utils.StringUtil;

import org.json.JSONException;
import org.json.JSONObject;

import java.io.BufferedReader;
import java.io.File;
import java.io.FileReader;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.util.ArrayList;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public class CLBM_Device {
    private static final String TAG = CLBM_Device.class.getSimpleName();

    private String mDevID;
    private String mIPAddress;
    private CLBM_Transport mTransport;
    private boolean mConnected;
    private ExecutorService mCmdExecutor;
    private boolean mIsSelf;

    public CLBM_Device(String id, String ip, Socket socket, boolean self) {
        mDevID = id;
        mIPAddress = ip;
        mTransport = new CLBM_Transport(socket);
        mConnected = true;
        mCmdExecutor = Executors.newFixedThreadPool(1);     // 同时只允许一个命令执行
        mIsSelf = self;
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

    public boolean isSelfDevice() {
        return mIsSelf;
    }

    public void tryReconnect() {
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                if(!mConnected) {
                    try {
                        final Socket socket = new Socket();
                        socket.setSoTimeout(30*1000);

                        Debug.d(TAG, "Connect to: [" + mIPAddress + "]");
                        socket.connect(new InetSocketAddress(mIPAddress, CLB_Constants.PORT),1000);
                        mTransport = new CLBM_Transport(socket);
                        mConnected = true;
                    } catch (Exception e) {
                        Debug.d(TAG, "Connection failed to: [" + mIPAddress + "]");
                    }
                }
            }
        });
    }

    public void getPrinterStatus(final CLBM_CmdTransferListener l) {
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter getPrinterStatus <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_GET_PRINTER_STATUS);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    int lastTimeout = mTransport.getSocketTimeout();
                    mTransport.setSocketTimeout(1000);
                    mTransport.sendCmd(jsonObject.toString(), l);
                    mTransport.setSocketTimeout(lastTimeout);
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "getPrinterStatus done <- " + mIPAddress);
            }
        });
    }

    public void getPrinterData(final CLBM_CmdTransferListener l) {
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter getPrinterData <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_GET_PRINTER_DATA);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.sendCmd(jsonObject.toString(), l);
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "getPrinterData done <- " + mIPAddress);
            }
        });
    }

    public void getMessageList(final CLBM_CmdTransferListener l) {
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter getMessageList <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_GET_MSG_LIST);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.sendCmd(jsonObject.toString(), l);
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "getMessageList done <- " + mIPAddress);
            }
        });
    }

    public void getMessagePreview(final String title, final String savePath, final CLBM_FileTransferListener l) {
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter getMessagePreview <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_GET_MSG_PREVIEW);
                    jsonObject.put(CLB_Constants.JSON_PARAM1, title);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.recvFile(jsonObject.toString(), savePath, l);     // 数据组织完成前无限等待对方回复
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
           }
        });
    }

    public void sendMsgToRemote(final String src, final String dst, final CLBM_FileTransferListener l) {
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter sendFileToRemote <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_SEND_MESSAGE);
                    jsonObject.put(CLB_Constants.JSON_PARAM1, "%s");
                    jsonObject.put(CLB_Constants.JSON_PARAM2, "%d");
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.sendFile(jsonObject.toString(), src, dst, l);
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "sendFileToRemote done <- " + mIPAddress);
            }
        });
    }

    public void selectRemoteMessage(final String msg, final CLBM_CmdTransferListener l) {
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter selectRemoteMessage <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_SEL_MSG);
                    jsonObject.put(CLB_Constants.JSON_PARAM1, msg);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.sendCmd(jsonObject.toString(), l);
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "selectRemoteMessage done <- " + mIPAddress);
            }
        });
    }

    public void getSettings(final CLBM_CmdTransferListener l) {
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter getSettings <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_GET_SETTINGS);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.sendCmd(jsonObject.toString(), l);
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "getSettings done <- " + mIPAddress);
            }
        });
    }

    public void sendSettingsToRemote(final String settings, final CLBM_CmdTransferListener l) {
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter sendSettingsToRemote <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_SEND_SETTINGS);
                    jsonObject.put(CLB_Constants.JSON_PARAM1, settings);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.sendCmd(jsonObject.toString(), l);
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "sendSettingsToRemote done <- " + mIPAddress);
            }
        });
    }

    public void downloadApkLog(final CLBM_FileTransferListener l) {
        String rootPath;
        ArrayList<String> usbs = ConfigPath.getMountedUsb();
        if (usbs.size() > 0) {
            rootPath = usbs.get(0);
        } else {
            rootPath = CLB_Constants.CollaborationWorkPath;
        }
        final String dstPath = rootPath + File.separator + mIPAddress + "_export.log";
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter downloadApkLog <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_DOWNLOAD_APKLOG);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.recvFile(jsonObject.toString(), dstPath, l);     // 数据组织完成前无限等待对方回复
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "downloadApkLog done <- " + mIPAddress);
            }
        });
    }

    public void downloadImgLog(final CLBM_FileTransferListener l) {
        String rootPath;
        ArrayList<String> usbs = ConfigPath.getMountedUsb();
        if (usbs.size() > 0) {
            rootPath = usbs.get(0);
        } else {
            rootPath = CLB_Constants.CollaborationWorkPath;
        }
        final String dstPath = rootPath + File.separator + mIPAddress + "_fpga-sunxi-ko.log";
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter downloadImgLog <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_DOWNLOAD_IMGLOG);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.recvFile(jsonObject.toString(), dstPath, l);     // 数据组织完成前无限等待对方回复
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "downloadImgLog done <- " + mIPAddress);
            }
        });
    }

    public void downloadHp22mmErrLog(final CLBM_FileTransferListener l) {
        String rootPath;
        ArrayList<String> usbs = ConfigPath.getMountedUsb();
        if (usbs.size() > 0) {
            rootPath = usbs.get(0);
        } else {
            rootPath = CLB_Constants.CollaborationWorkPath;
        }
        final String dstPath = rootPath + File.separator + mIPAddress + "_hp22mm_err_log.txt";
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter downloadHp22mmErrLog <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_DOWNLOAD_HP22MMERRLOG);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.recvFile(jsonObject.toString(), dstPath, l);     // 数据组织完成前无限等待对方回复
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "downloadHp22mmErrLog done <- " + mIPAddress);
            }
        });
    }

    public void upgradeAPK(final CLBM_FileTransferListener l) {
        String rootPath;
        ArrayList<String> usbs = ConfigPath.getMountedUsb();
        if (usbs.size() > 0) {
            rootPath = usbs.get(0) + Configs.UPGRADE_APK_FILE;
        } else {
            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\nApk file not found");
            return;
        }

        final String srcPath = rootPath;
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter upgradeAPK <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_UPGRADE_APK);
                    jsonObject.put(CLB_Constants.JSON_PARAM1, "%s");
                    jsonObject.put(CLB_Constants.JSON_PARAM2, "%d");
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.sendFile(jsonObject.toString(), srcPath, "", l);
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "upgradeAPK done <- " + mIPAddress);
            }
        });
    }

    public void upgradeFpgaKO(final CLBM_FileTransferListener l) {
        String rootPath = ConfigPath.getKoPath(Configs.PREFIX_FPGA_SUNXI_KO);
        if (null == rootPath) {
            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\nFile not found");
            return;
        }

        File srcKoFile = new File(rootPath.substring(0, rootPath.lastIndexOf(".")) + ".ko");
        File srcMD5File = new File(rootPath.substring(0, rootPath.lastIndexOf(".")) + ".txt");

        if(!srcKoFile.exists() || !srcMD5File.exists()) {
            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\nSource ko or md5 not exists.");
            return;
        }

        String srcMD5Read;
        try {
            BufferedReader br = new BufferedReader(new FileReader(srcMD5File));
            srcMD5Read = br.readLine();
        } catch(Exception e) {
            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
            return;
        }

        final String finalSrcPath = srcKoFile.getAbsolutePath();
        final String finalSrcMD5Read = srcMD5Read;
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter upgradeFpgaKO <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_UPGRADE_FPGA_KO);
                    jsonObject.put(CLB_Constants.JSON_PARAM1, "%s");
                    jsonObject.put(CLB_Constants.JSON_PARAM2, "%d");
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.sendFile(jsonObject.toString(), finalSrcPath, finalSrcMD5Read, l);
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "upgradeFpgaKO done <- " + mIPAddress);
            }
        });
    }

    public void upgradeGpioKO(final CLBM_FileTransferListener l) {
        String rootPath = ConfigPath.getKoPath(Configs.PREFIX_EXT_GPIO_KO);
        if (null == rootPath) {
            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\nFile not found");
            return;
        }

        File srcKoFile = new File(rootPath.substring(0, rootPath.lastIndexOf(".")) + ".ko");
        File srcMD5File = new File(rootPath.substring(0, rootPath.lastIndexOf(".")) + ".txt");

        if(!srcKoFile.exists() || !srcMD5File.exists()) {
            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\nSource ko or md5 not exists.");
            return;
        }

        String srcMD5Read;
        try {
            BufferedReader br = new BufferedReader(new FileReader(srcMD5File));
            srcMD5Read = br.readLine();
        } catch(Exception e) {
            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
            return;
        }

        final String finalSrcPath = srcKoFile.getAbsolutePath();
        final String finalSrcMD5Read = srcMD5Read;
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter upgradeGpioKO <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_UPGRADE_GPIO_KO);
                    jsonObject.put(CLB_Constants.JSON_PARAM1, "%s");
                    jsonObject.put(CLB_Constants.JSON_PARAM2, "%d");
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.sendFile(jsonObject.toString(), finalSrcPath, finalSrcMD5Read, l);
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "upgradeGpioKO done <- " + mIPAddress);
            }
        });
    }

    public void startPrint(final CLBM_CmdTransferListener l) {
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter startPrint <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_START_PRINT);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.sendCmd(jsonObject.toString(), l);      // 启动打印可能比较费时，必定会有回复
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "startPrint done <- " + mIPAddress);
            }
        });
    }

    public void stopPrint(final CLBM_CmdTransferListener l) {
        mCmdExecutor.execute(new Runnable() {
            @Override
            public void run() {
                Debug.d(TAG, "Enter stopPrint <- " + mIPAddress);
                try {
                    JSONObject jsonObject = new JSONObject();
                    jsonObject.put(CLB_Constants.JSON_CMD, CLB_Constants.CMD_STOP_PRINT);
                    jsonObject.put(CLB_Constants.JSON_TO_ID, mDevID);
                    jsonObject.put(CLB_Constants.JSON_TO_ADDRESS, mIPAddress);
                    mTransport.sendCmd(jsonObject.toString(), l);      // 结束打印可能比较费时，必定会有回复
                } catch (JSONException e) {
                    e.printStackTrace();
                    if(null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
                }
                Debug.d(TAG, "stopPrint done <- " + mIPAddress);
            }
        });
    }
}
