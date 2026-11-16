package com.industry.printer.Collaboration;

import android.content.Context;
import android.os.Bundle;
import android.os.Handler;
import android.os.Message;

import com.industry.printer.Constants.Constants;
import com.industry.printer.ControlTabActivity;
import com.industry.printer.FileFormat.SystemConfigFile;
import com.industry.printer.Socket_Server.PCCommand;
import com.industry.printer.Socket_Server.Paths_Create;
import com.industry.printer.Utils.ConfigPath;
import com.industry.printer.Utils.Debug;
import com.industry.printer.Utils.StreamTransport;
import com.industry.printer.pccommand.PCCommandHandler;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.net.ServerSocket;
import java.net.Socket;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public class CLBS_SlaveManager {
    private static final String TAG = CLBS_SlaveManager.class.getSimpleName();

    private Context mContext;
    private boolean mRunning;
    private ServerSocket mServerSocket;
    private Socket mWorkingSocket;
    private StreamTransport mStreamTransport;
    private ExecutorService mExecutor;
    private ControlTabActivity mControlTabActivity;

    public CLBS_SlaveManager(Context ctx, ControlTabActivity act) {
        mContext = ctx;
        mExecutor = Executors.newFixedThreadPool(3);
        mControlTabActivity = act;
    }

    public void start() {
        Debug.i(TAG, "Start as Slave");
        mServerSocket = null;
        mWorkingSocket = null;
        mStreamTransport = null;

        mExecutor.execute(new Runnable() {
            @Override
            public void run() {
                try {
                    mServerSocket = new ServerSocket(CLB_Contants.PORT);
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
            if(null != mWorkingSocket && !mWorkingSocket.isClosed()) mWorkingSocket.close();
            if(null != mServerSocket && !mServerSocket.isClosed()) mServerSocket.close();
            if(null != mStreamTransport) mStreamTransport.close();

        } catch(IOException e) {
            e.printStackTrace();
        }
    }

    private void work(final Socket socket) {
        Debug.i(TAG, "Started to work");
        if(null != mWorkingSocket && !mWorkingSocket.isClosed()) {
            try {
                mWorkingSocket.close();
            } catch(IOException e) {
                e.printStackTrace();
            }
        }
        mWorkingSocket = socket;
        try {
            mStreamTransport = new StreamTransport(socket.getInputStream(), socket.getOutputStream());
            mExecutor.execute(new Runnable() {
                @Override
                public void run() {
                    while(true) {
                        String cmd = mStreamTransport.readLine();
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
        } catch(IOException e) {
            e.printStackTrace();
        }
    }

    private final String HelloKitty = "Hello Kitty";
    private final String CMD_RECOGNIZER = "000C";
    PCCommandHandler pcCmdHdl;
    private Handler mHandler = new Handler() {
        public void handleMessage(Message msg) {
            pcCmdHdl.handleReCreateResult(msg);
        }
    };

    private void process(String msg) {
        Debug.i(TAG, "--->from Master: " + msg);
        try {
            if(HelloKitty.equals(msg)) {
                mStreamTransport.writeLine(msg + " " + SystemConfigFile.getInstance(mContext).getParam(SystemConfigFile.INDEX_LOCAL_ID));
            } else if(msg.startsWith(CMD_RECOGNIZER)){
                handle(msg);
            } else if(msg.startsWith("000B")){
                pcCmdHdl = new PCCommandHandler(
                        mContext,
                        new StreamTransport(mWorkingSocket.getInputStream(), mWorkingSocket.getOutputStream()),
                        mControlTabActivity,
                        mHandler);
                pcCmdHdl.handle(msg);
            }
        } catch(Exception e) {
            e.printStackTrace();
        }
    }

    private int sendFile(String savePath) {
        FileInputStream fis = null;

        try {
            fis = new FileInputStream(savePath);
            int length = fis.available();

            JSONObject retJSON = new JSONObject();
            retJSON.put(CLB_Contants.JSON_TAG_FILESIZE, length);
            mStreamTransport.writeLine(retJSON.toString());

            byte[] buffer = new byte[CLB_Contants.SOCKET_BUFFER_SIZE];

            int bytesSent = 0;
            while (bytesSent < length) {
                int sendBytes = Math.min(length-bytesSent, CLB_Contants.SOCKET_BUFFER_SIZE);
                fis.read(buffer, 0, sendBytes);
                mStreamTransport.write(buffer, 0, sendBytes);
                bytesSent += sendBytes;
            }
            Debug.d(TAG, "--->sent: " + bytesSent + "; total: " + length);
            return 0;
        } catch(Exception e){
            Debug.e(TAG, e.getMessage());
        } finally {
            try {
                if(null != fis) {
                    fis.close();
                }
            } catch(Exception e) {
                Debug.e(TAG, e.getMessage());
            }
        }

        return -1;
    }

    private int recvFile(String savePath, int length) {
        FileOutputStream fos = null;

        try {
            fos = new FileOutputStream(savePath, false);

            byte[] buffer = new byte[CLB_Contants.SOCKET_BUFFER_SIZE];
            int totalReceived = 0;

            while (totalReceived < length) {
                int readBytes = Math.min(length-totalReceived, CLB_Contants.SOCKET_BUFFER_SIZE);

                readBytes = mStreamTransport.read(buffer, 0, readBytes);
                if(readBytes == -1) break;
                fos.write(buffer, 0, readBytes);
                totalReceived += readBytes;
            }
            Debug.d(TAG, "--->read: " + totalReceived + "; total: " + length);
            return 0;
        } catch(Exception e){
            Debug.e(TAG, e.getMessage());
        } finally {
            try {
                if(null != fos) {
                    fos.flush();
                    fos.close();
                }
            } catch(Exception e) {
                Debug.e(TAG, e.getMessage());
            }
        }

        return -1;
    }

    private void handle(String msg) throws IOException {
        PCCommand cmd = PCCommand.fromString(msg);
        if(null == cmd) return;

        if("UpgradeAPK".equalsIgnoreCase(cmd.command)) { // 升级apk
            int length = Integer.valueOf(cmd.size);
            Debug.d(TAG, "--->length: " + length);

            String tmpFiles = msg.substring(msg.lastIndexOf("/"));
            tmpFiles = tmpFiles.substring(tmpFiles.indexOf("/")+1, tmpFiles.indexOf("|"));

            Paths_Create paths = new Paths_Create();
            String TmpsavePath= paths.CreateDir(msg);

            String savePath = TmpsavePath + tmpFiles;

            if(recvFile(savePath, length) == 0) {
                Debug.d(TAG, Constants.pcOk(msg));
                mStreamTransport.writeLine(Constants.pcOk(msg));
            } else {
                Debug.d(TAG, Constants.pcErr(msg));
                mStreamTransport.writeLine(Constants.pcErr(msg));
            }
        } else if(CLB_Contants.CMD_GET_PRINTER_STATUS.equalsIgnoreCase(cmd.command)) { // 读取打印机状态（包括info）
            mStreamTransport.writeLine(buildStatusRessult());
        } else if(CLB_Contants.CMD_GET_PRINTER_DATA.equalsIgnoreCase(cmd.command)) { // 读取DT,Barcode即计数器数值
            mStreamTransport.writeLine(buildDataRessult());
        } else if(CLB_Contants.CMD_GET_MSG_LIST.equalsIgnoreCase(cmd.command)) { // 读取本地信息清单
            mStreamTransport.writeLine(buildMsgListRessult());
        } else if(CLB_Contants.CMD_GET_MSG_PREVIEW.equalsIgnoreCase(cmd.command)) { // 读取本地信息的预览图
            sendFile(ConfigPath.getTlkDir(cmd.content) + "/1.bmp");
        } else if(CLB_Contants.CMD_SEL_MSG.equalsIgnoreCase(cmd.command)) { // 选择信息
            Message mesg = mHandler.obtainMessage(ControlTabActivity.MESSAGE_OPEN_PREVIEW);
            Bundle bundle = new Bundle();
            bundle.putString("file", cmd.content);
            mesg.setData(bundle);
            mControlTabActivity.mHandler.sendMessage(mesg);
            mStreamTransport.writeLine("done");
        }
    }

    private String buildMsgListRessult() {
        JSONObject retJSON = new JSONObject();
        try {
            CLB_LocalMessage localMessage = CLB_LocalMessage.getInstance();
            retJSON.put(CLB_Contants.JSON_TAG_CURRENT_MSG, localMessage.getCurrentMessage());
            JSONArray jsonArray = new JSONArray();
            String[] msgList = localMessage.getMessageList();
            for(int i=0; i<msgList.length; i++) {
                jsonArray.put(msgList[i]);
            }
            retJSON.put(CLB_Contants.JSON_TAG_MSG_LIST, jsonArray);
        } catch (JSONException e) {
            Debug.e(TAG, "Add printer status failed");
        }
        return retJSON.toString();
    }

    private String buildStatusRessult() {
        JSONObject retJSON = new JSONObject();
        try {
            retJSON.put(CLB_Contants.StatusKeys[0], CLBS_PrinterStatus.RunningStatus);
            for(int i=0; i<8; i++) {
                if(!CLBS_PrinterStatus.PenStatus[i].isEmpty()) {
                    retJSON.put(CLB_Contants.StatusKeys[i+1], CLBS_PrinterStatus.PenStatus[i]);
                }
            }
            if(!CLBS_PrinterStatus.BagStatus.isEmpty()) {
                retJSON.put(CLB_Contants.StatusKeys[9], CLBS_PrinterStatus.BagStatus);
            }
            retJSON.put(CLB_Contants.StatusKeys[10], CLBS_PrinterStatus.PrintedCount);
            retJSON.put(CLB_Contants.StatusKeys[11], CLBS_PrinterStatus.ImgVersion);
            retJSON.put(CLB_Contants.StatusKeys[12], CLBS_PrinterStatus.ApkVersion);
            retJSON.put(CLB_Contants.StatusKeys[13], CLBS_PrinterStatus.FPGAVersion);
            retJSON.put(CLB_Contants.StatusKeys[14], CLBS_PrinterStatus.KO_FPGA_Version);
            retJSON.put(CLB_Contants.StatusKeys[15], CLBS_PrinterStatus.KO_GPIO_Version);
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
                    retJSON.put(CLB_Contants.DataKeys[i], dt);
                }
            }
            retJSON.put(CLB_Contants.DataKeys[32], SystemConfigFile.getInstance().getBarcodeBuffer());

            for(int i=0; i<10; i++) {
                retJSON.put(CLB_Contants.DataKeys[i+33], Integer.toString(SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_COUNT_1+i)));
            }
        } catch (JSONException e) {
            Debug.e(TAG, "Add printer data failed");
        }
        return retJSON.toString();
    }
}
