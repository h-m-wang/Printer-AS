package com.industry.printer.Collaboration;

import android.content.Context;
import android.os.Bundle;
import android.os.Handler;
import android.os.Message;

import com.industry.printer.Constants.Constants;
import com.industry.printer.ControlTabActivity;
import com.industry.printer.DataTransferThread;
import com.industry.printer.FileFormat.SystemConfigFile;
import com.industry.printer.Utils.ConfigPath;
import com.industry.printer.Utils.Configs;
import com.industry.printer.Utils.Debug;
import com.industry.printer.Utils.ExportLog2Usb;
import com.industry.printer.Utils.LibUpgrade;
import com.industry.printer.Utils.PackageInstaller;
import com.industry.printer.Utils.PlatformInfo;
import com.industry.printer.WelcomeActivity;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.BufferedWriter;
import java.io.DataOutputStream;
import java.io.File;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.OutputStreamWriter;
import java.net.ServerSocket;
import java.net.Socket;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public class CLBS_SlaveManager {
    private static final String TAG = CLBS_SlaveManager.class.getSimpleName();

    private Context mContext;
    private boolean mRunning;
    private ServerSocket mServerSocket;
    private CLBS_Transport mTransport;
    private ExecutorService mExecutor;
    private Handler mCtrlTabHandler;

    private static CLBS_SlaveManager mInstance = null;

    public static CLBS_SlaveManager getInstance(Context ctx) {
        if(null == mInstance) {
            mInstance = new CLBS_SlaveManager(ctx);
        }
        return mInstance;
    }

    private CLBS_SlaveManager(Context ctx) {
        mContext = ctx;
        mTransport = null;
        mExecutor = Executors.newFixedThreadPool(3);
    }

    public void setControlTabActivityHandler(Handler hdl) {
        mCtrlTabHandler = hdl;
    }

    public void start() {
        Debug.i(TAG, "Start as Slave");
        mServerSocket = null;

        mExecutor.execute(new Runnable() {
            @Override
            public void run() {
                try {
                    mServerSocket = new ServerSocket(CLB_Constants.PORT);
                    mRunning = true;

                    while(mRunning) {
                        try {
                            Debug.i(TAG, "Waiting connection");
                            Socket socket = mServerSocket.accept();
                            Debug.i(TAG, "Incoming connection");
                            socket.setSoTimeout(15*1000);
                            work(socket);
                        } catch(IOException e) {
                            e.printStackTrace();
                        }
                        try {Thread.sleep(1000);} catch(Exception e){}
                    }
                } catch(IOException e) {
                    e.printStackTrace();
                }
            }
        });
    }

    public void close() {
        mRunning = false;
        try {
            if(null != mTransport) {
                mTransport.close();
            }
            if(null != mServerSocket && !mServerSocket.isClosed()) mServerSocket.close();

        } catch(IOException e) {
            e.printStackTrace();
        }
    }

    private void work(final Socket socket) {
        Debug.i(TAG, "Started to work");
        if(null != mTransport) {
            mTransport.close();
            mTransport.setSocket(socket);
        } else {
            mTransport = new CLBS_Transport(socket);
        }

        mExecutor.execute(new Runnable() {
            @Override
            public void run() {
                while(true) {
                    String cmd = mTransport.readCmd();
                    if(null != cmd) {       // 连接还在
                        if(!cmd.isEmpty()) process(cmd); // 收到了实际数据
                    } else {                // 连接已经关闭
                        break;
                    }
                    try{Thread.sleep(10);}catch(Exception e){};
                }
                Debug.i(TAG, "Connection Closed");
            }
        });
    }

    private void process(String msg) {
        Debug.i(TAG, "--->from Master: " + msg);
        try {
            JSONObject cmdJson = new JSONObject(msg);
            handle(cmdJson);
        } catch(Exception e) {
            e.printStackTrace();
            mTransport.writeResponse(CLB_Constants.RESULT_FAILED);
        }
    }

    private void handle(JSONObject msg) throws Exception {
        String cmd = msg.getString(CLB_Constants.JSON_CMD);

        if(CLB_Constants.CMD_SAY_HELLO.equals(cmd)) {
            mTransport.writeResponse(cmd + " " + SystemConfigFile.getInstance(mContext).getParam(SystemConfigFile.INDEX_LOCAL_ID));
        } else if(CLB_Constants.CMD_GET_PRINTER_STATUS.equalsIgnoreCase(cmd)) { // 读取打印机状态（包括info）
            mTransport.writeResponse(buildStatusRessult());
        } else if(CLB_Constants.CMD_GET_PRINTER_DATA.equalsIgnoreCase(cmd)) { // 读取DT,Barcode即计数器数值
            mTransport.writeResponse(buildDataRessult());
        } else if(CLB_Constants.CMD_GET_MSG_LIST.equalsIgnoreCase(cmd)) { // 读取本地信息清单
            mTransport.writeResponse(buildMsgListRessult());
        } else if(CLB_Constants.CMD_GET_MSG_PREVIEW.equalsIgnoreCase(cmd)) { // 读取本地信息的预览图
            mTransport.sendFile(ConfigPath.getTlkDir(msg.getString(CLB_Constants.JSON_PARAM1)) + "/1.bmp");
        } else if(CLB_Constants.CMD_SEND_MESSAGE.equalsIgnoreCase(cmd)) { // 保存信息
            String fullPath = msg.getString(CLB_Constants.JSON_PARAM1);
            String path = fullPath.substring(0, fullPath.lastIndexOf("/"));
            File f = new File(path);
            if(!f.exists()) f.mkdir();
            int length = Integer.valueOf(msg.getString(CLB_Constants.JSON_PARAM2));
            Debug.d(TAG, "--->length: " + length);

            if(mTransport.recvFile(fullPath, length) == 0) {
                mTransport.writeResponse(CLB_Constants.RESULT_OK);
            } else {
                mTransport.writeResponse(CLB_Constants.RESULT_FAILED);
            }
        } else if(CLB_Constants.CMD_SEL_MSG.equalsIgnoreCase(cmd)) { // 选择信息
            Message mesg = mCtrlTabHandler.obtainMessage(ControlTabActivity.MESSAGE_OPEN_PREVIEW);
            Bundle bundle = new Bundle();
            bundle.putString("file", msg.getString(CLB_Constants.JSON_PARAM1));
            mesg.setData(bundle);
            if(null != mCtrlTabHandler) mCtrlTabHandler.sendMessage(mesg);
            mTransport.writeResponse(CLB_Constants.RESULT_OK);
        } else if(CLB_Constants.CMD_GET_SETTINGS.equalsIgnoreCase(cmd)) { // 向主机发送设置参数
            SystemConfigFile systemConfigFile = SystemConfigFile.getInstance(mContext);
            int[] params = systemConfigFile.getParams();
            StringBuilder sb = new StringBuilder();
            for (int i=0; i<params.length; i++) {
                if (i > 0) sb.append(",");
                sb.append(params[i]);
            }
            mTransport.writeResponse(sb.toString());
        } else if(CLB_Constants.CMD_SEND_SETTINGS.equalsIgnoreCase(cmd)) { // 从主机接收到设置参数
//            try {
                SystemConfigFile systemConfigFile = SystemConfigFile.getInstance(mContext);
                String[] recvArray = msg.getString(CLB_Constants.JSON_PARAM1).split(",");
                for(int i=0; i<recvArray.length; i++) {
                    systemConfigFile.setParam(i, Integer.parseInt(recvArray[i]));
                }
                systemConfigFile.saveConfig();
                mTransport.writeResponse(CLB_Constants.RESULT_OK);
//            } catch(NumberFormatException e) {
//                Debug.e(TAG, e.getMessage());
//                mTransport.writeResponse(CLB_Constants.RESULT_FAILED);
//            }
        } else if(CLB_Constants.CMD_DOWNLOAD_APKLOG.equalsIgnoreCase(cmd)) { // 下载apklog
            String localFile = Configs.CONFIG_PATH_FLASH + "/apklog.txt";
            ExportLog2Usb.exportLog(localFile);
            mTransport.sendFile(localFile);
        } else if(CLB_Constants.CMD_DOWNLOAD_IMGLOG.equalsIgnoreCase(cmd)) { // 下载imglog
            mTransport.sendFile(Configs.FPGA_KO_LOG);
        } else if(CLB_Constants.CMD_DOWNLOAD_HP22MMERRLOG.equalsIgnoreCase(cmd)) { // 下载hp22mmerrlog
            mTransport.sendFile(Configs.CONFIG_PATH_FLASH + "/hp22mm_err_log.txt");
        } else if(CLB_Constants.CMD_UPGRADE_APK.equalsIgnoreCase(cmd)) { // 升级apk
            String retString;
            String savePath = Configs.CONFIG_PATH_FLASH + Configs.UPGRADE_APK_FILE;
            Debug.d(TAG, "--->save to: " + savePath);
            int length = Integer.valueOf(msg.getString(CLB_Constants.JSON_PARAM2));
            Debug.d(TAG, "--->length: " + length);

            if(mTransport.recvFile(savePath, length) == 0) {
                if(PlatformInfo.isA133Product()) {
                    PackageInstaller installer = PackageInstaller.getInstance(mContext);
                    boolean ret;
                    if (WelcomeActivity.AVOID_CROSS_UPGRADE) {
                        ret = installer.silentUpgrade3();
                    } else {
                        ret = installer.silentUpgrade();
                    }
                    if (ret) {
                        retString = CLB_Constants.RESULT_OK;
                    } else {
                        retString = CLB_Constants.RESULT_FAILED + "\nInstall failed";
                    }
                } else {
                    retString = CLB_Constants.RESULT_FAILED + "\nNot A133 platform";
                }
            } else {
                retString = CLB_Constants.RESULT_FAILED + "\nRecv failed";
            }
            Debug.d(TAG, retString);
            mTransport.writeResponse(retString);
            new File(savePath).delete();
        } else if(CLB_Constants.CMD_UPGRADE_FPGA_KO.equalsIgnoreCase(cmd)) { // 升级FPGA的KO
            String retString;
            String savePath = Configs.CONFIG_PATH_FLASH + File.separator + Configs.KOUPDATE_FOLDER;
            File saveFile = new File(savePath);
            if(!saveFile.exists()) saveFile.mkdir();

            final String saveKoFile = savePath + File.separator + Configs.PREFIX_FPGA_SUNXI_KO + "_tmp.ko";
            final String saveMD5File = savePath + File.separator + Configs.PREFIX_FPGA_SUNXI_KO + "_tmp.txt";
            final String md5Text = msg.getString(CLB_Constants.JSON_PARAM1);

            Debug.d(TAG, "--->save to: " + savePath);
            int length = Integer.valueOf(msg.getString(CLB_Constants.JSON_PARAM2));
            Debug.d(TAG, "--->length: " + length);

            if(mTransport.recvFile(saveKoFile, length) == 0) {
                try {
                    File file = new File(saveMD5File);
                    if(!file.exists()) file.createNewFile();
                    BufferedWriter bw = new BufferedWriter(new OutputStreamWriter(new FileOutputStream(file)));
                    bw.write(md5Text + "\n");
                    bw.flush();
                    bw.close();
                    Process process = Runtime.getRuntime().exec("su");
                    DataOutputStream os = new DataOutputStream(process.getOutputStream());
                    Thread.sleep(100);
                    LibUpgrade libUp = new LibUpgrade();
                    boolean ret = libUp.upgradeKO(os, Configs.PREFIX_FPGA_SUNXI_KO, Configs.FPGA_SUNXI_KO);

                    if (ret) {
                        retString = CLB_Constants.RESULT_OK;
                    } else {
                        retString = CLB_Constants.RESULT_FAILED + "\nUpgrade failed";
                    }
                } catch(Exception e) {
                    retString = CLB_Constants.RESULT_FAILED + "\nProcess failed";
                }
            } else {
                retString = CLB_Constants.RESULT_FAILED + "\nRecv failed";
            }
            Debug.d(TAG, retString);
            mTransport.writeResponse(retString);
            new File(saveKoFile).delete();
            new File(saveMD5File).delete();
            new File(savePath).delete();
        } else if(CLB_Constants.CMD_UPGRADE_GPIO_KO.equalsIgnoreCase(cmd)) { // 升级FPGA的KO
            String retString;
            String savePath = Configs.CONFIG_PATH_FLASH + File.separator + Configs.KOUPDATE_FOLDER;
            File saveFile = new File(savePath);
            if(!saveFile.exists()) saveFile.mkdir();

            final String saveKoFile = savePath + File.separator + Configs.PREFIX_EXT_GPIO_KO + "_tmp.ko";
            final String saveMD5File = savePath + File.separator + Configs.PREFIX_EXT_GPIO_KO + "_tmp.txt";
            final String md5Text = msg.getString(CLB_Constants.JSON_PARAM1);

            Debug.d(TAG, "--->save to: " + savePath);
            int length = Integer.valueOf(msg.getString(CLB_Constants.JSON_PARAM2));
            Debug.d(TAG, "--->length: " + length);

            if(mTransport.recvFile(saveKoFile, length) == 0) {
                try {
                    File file = new File(saveMD5File);
                    if(!file.exists()) file.createNewFile();
                    BufferedWriter bw = new BufferedWriter(new OutputStreamWriter(new FileOutputStream(file)));
                    bw.write(md5Text + "\n");
                    bw.flush();
                    bw.close();
                    Process process = Runtime.getRuntime().exec("su");
                    DataOutputStream os = new DataOutputStream(process.getOutputStream());
                    Thread.sleep(100);
                    LibUpgrade libUp = new LibUpgrade();
                    boolean ret = libUp.upgradeKO(os, Configs.PREFIX_EXT_GPIO_KO, Configs.EXT_GPIO_KO);

                    if (ret) {
                        retString = CLB_Constants.RESULT_OK;
                    } else {
                        retString = CLB_Constants.RESULT_FAILED + "\nUpgrade failed";
                    }
                } catch(Exception e) {
                    retString = CLB_Constants.RESULT_FAILED + "\nProcess failed";
                }
            } else {
                retString = CLB_Constants.RESULT_FAILED + "\nRecv failed";
            }
            Debug.d(TAG, retString);
            mTransport.writeResponse(retString);
            new File(saveKoFile).delete();
            new File(saveMD5File).delete();
            new File(savePath).delete();
        } else if(CLB_Constants.CMD_START_PRINT.equalsIgnoreCase(cmd)) { // 开始打印
            DataTransferThread aDTThread = DataTransferThread.getInstance(mContext);
            if(!aDTThread.isRunning() && !aDTThread.isPurging && !aDTThread.isCleaning) {
                Message message = mCtrlTabHandler.obtainMessage(ControlTabActivity.MESSAGE_OPEN_TLKFILE);
                mCtrlTabHandler.sendMessage(message);
            } else {
                mTransport.writeResponse(CLB_Constants.RESULT_FAILED + "\nAlready in printing/purging/cleaning");
            }
        } else if(CLB_Constants.CMD_STOP_PRINT.equalsIgnoreCase(cmd)) { // 开始打印
            Message message = mCtrlTabHandler.obtainMessage(ControlTabActivity.MESSAGE_PRINT_STOP);
            mCtrlTabHandler.sendMessage(message);
            mTransport.writeResponse(CLB_Constants.RESULT_OK);
        }
    }

    public void sendPrintResponse(boolean success, String err) {
        if(null == mTransport) return;
        if(success)
            mTransport.writeResponse(CLB_Constants.RESULT_OK + "\n" + err);
        else
            mTransport.writeResponse(CLB_Constants.RESULT_FAILED + "\n" + err);
    }

    private String buildMsgListRessult() {
        JSONObject retJSON = new JSONObject();
        try {
            CLB_LocalMessage localMessage = CLB_LocalMessage.getInstance();
            localMessage.createMessageList();
            retJSON.put(CLB_Constants.JSON_TAG_CURRENT_MSG, localMessage.getCurrentMessage());
            JSONArray jsonArray = new JSONArray();
            String[] msgList = localMessage.getMessageList();
            for(int i=0; i<msgList.length; i++) {
                jsonArray.put(msgList[i]);
            }
            retJSON.put(CLB_Constants.JSON_TAG_MSG_LIST, jsonArray);
        } catch (JSONException e) {
            Debug.e(TAG, "Add printer status failed");
        }
        return retJSON.toString();
    }

    private String buildStatusRessult() {
        JSONObject retJSON = new JSONObject();
        try {
            retJSON.put(CLB_Constants.StatusKeys[0], CLBS_PrinterStatus.RunningStatus);
            for(int i=0; i<8; i++) {
                if(!CLBS_PrinterStatus.PenStatus[i].isEmpty()) {
                    retJSON.put(CLB_Constants.StatusKeys[i+1], CLBS_PrinterStatus.PenStatus[i]);
                }
            }
            if(!CLBS_PrinterStatus.BagStatus.isEmpty()) {
                retJSON.put(CLB_Constants.StatusKeys[9], CLBS_PrinterStatus.BagStatus);
            }
            retJSON.put(CLB_Constants.StatusKeys[10], CLBS_PrinterStatus.PrintedCount);
            retJSON.put(CLB_Constants.StatusKeys[11], CLBS_PrinterStatus.ImgVersion);
            retJSON.put(CLB_Constants.StatusKeys[12], CLBS_PrinterStatus.ApkVersion);
            retJSON.put(CLB_Constants.StatusKeys[13], CLBS_PrinterStatus.FPGAVersion);
            retJSON.put(CLB_Constants.StatusKeys[14], CLBS_PrinterStatus.KO_FPGA_Version);
            retJSON.put(CLB_Constants.StatusKeys[15], CLBS_PrinterStatus.KO_GPIO_Version);
        } catch (JSONException e) {
            Debug.e(TAG, "Add printer status failed");
        }
        return retJSON.toString();
    }

    private String buildDataRessult() {
        JSONObject retJSON = new JSONObject();
        try {
            for(int i=0; i<32; i++) {
                String dt = SystemConfigFile.getInstance().getDTBuffer(i);
                if(i<10 || !dt.equals("#####")) {
                    retJSON.put(CLB_Constants.DataKeys[i], dt);
                }
            }
            retJSON.put(CLB_Constants.DataKeys[32], SystemConfigFile.getInstance().getBarcodeBuffer());

            for(int i=0; i<10; i++) {
                retJSON.put(CLB_Constants.DataKeys[i+33], Integer.toString(SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_COUNT_1+i)));
            }
        } catch (JSONException e) {
            Debug.e(TAG, "Add printer data failed");
        }
        return retJSON.toString();
    }
}
