package com.industry.printer.Collaboration;

import com.industry.printer.Utils.Debug;
import com.industry.printer.Utils.StreamTransport;

import org.json.JSONObject;

import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.net.Socket;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;

public class CLBM_Transport {
    private static final String TAG = CLBM_Transport.class.getSimpleName();

    private Socket mSocket;
    private StreamTransport mStreamTransport;
//    private ExecutorService mRecvExecutor;
    private volatile boolean mTransferring;

    public CLBM_Transport(Socket socket) {
        setSocket(socket);
//        mRecvExecutor = Executors.newFixedThreadPool(1);     // 一个就够
        mTransferring = false;
    }

    public void setSocket(Socket socket) {
        mSocket = socket;
        try {
            mStreamTransport = new StreamTransport(mSocket.getInputStream(), mSocket.getOutputStream());
        } catch (IOException e) {
            e.printStackTrace();
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    public Socket getSocket() {
        return mSocket;
    }

    public void setSocketTimeout(int timeout) {
        try {
            mSocket.setSoTimeout(timeout);
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    public int getSocketTimeout() {
        try {
            return mSocket.getSoTimeout();
        } catch (Exception e) {
            e.printStackTrace();
        }
        return 0;
    }

    // cmd: 命令报文
    public void sendCmd(final String cmd, final CLBM_CmdTransferListener l) {
        try {
            while(mTransferring) try { Thread.sleep(10); } catch (Exception e) {}
            synchronized (this) {
                mTransferring = true;
            }
            mStreamTransport.writeLine(cmd);
//                mRecvExecutor.execute(new Runnable() {
//                    @Override
//                    public void run() {
            String recv = mStreamTransport.readLine();
            if (null != l) l.onRecv(recv);      // null == recv: 连接已经断开; recv.isEmpty(): 超时
            mTransferring = false;
//                    }
//                });
        } catch(Exception e) {
            e.printStackTrace();
        }
    }

    // cmd: 命令报文
    // src: 发送的文件名
    // dst: 目标位置保存的文件名，null表示不指定保存文件名，保存的位置及文件名由接收方决定
    // needResp: 需要对方回复文本答复内容
    // timeout: 超时时间。0表示永不超时，>1表示超时等待的ms数
    public void sendFile(final String cmd, final String src, final String dst, final CLBM_FileTransferListener l) {
        try {
            while(mTransferring) try { Thread.sleep(10); } catch (Exception e) {}
            synchronized (this) {
                mTransferring = true;
            }
            FileInputStream fis = new FileInputStream(src);
            mStreamTransport.writeLine(String.format(cmd, dst, fis.available()));
            Thread.sleep(100);
            byte[] data = new byte[CLB_Constants.SOCKET_BUFFER_SIZE];
            int total = fis.available(), sent = 0;
            while (fis.available() > 0) {
                int cnt = fis.read(data, 0, Math.min(fis.available(), CLB_Constants.SOCKET_BUFFER_SIZE));
                if (cnt == -1) break;
                if (cnt > 0) mStreamTransport.write(data, 0, cnt);
                sent += cnt;
                if (null != l) l.onProgress(1.0f * sent / total);
            }
//                mRecvExecutor.execute(new Runnable() {
//                    @Override
//                    public void run() {
            String recv = mStreamTransport.readLine();
            if (null != l) l.onRecv(recv);      // null == recv: 连接已经断开; recv.isEmpty(): 超时
            mTransferring = false;
//                    }
//                });
            fis.close();
        } catch (FileNotFoundException e) {
            e.printStackTrace();
            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
        } catch (Exception e) {
            e.printStackTrace();
            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\n" + e.getMessage());
        }
    }

    // cmd: 命令报文
    // dst: 接收数据的保存的位置及文件名
    // timeout: 超时时间。0表示永不超时，>1表示超时等待的ms数
    public void recvFile(final String cmd, final String dst, final CLBM_FileTransferListener l) {
        try {
            while(mTransferring) try { Thread.sleep(10); } catch (Exception e) {}
            synchronized (this) {
                mTransferring = true;
            }
            final FileOutputStream fos = new FileOutputStream(dst);
            mStreamTransport.writeLine(cmd);
//            mRecvExecutor.execute(new Runnable() {
//                @Override
//                public void run() {
                        String recv;
            int lastTimeout = getSocketTimeout();
            setSocketTimeout(0);
                        recv = mStreamTransport.readLine();
            setSocketTimeout(lastTimeout);
                        if (null != l) l.onRecv(recv);      // null == recv: 连接已经断开; recv.isEmpty(): 超时

                        JSONObject recvJson = new JSONObject(recv);
                        int length =  recvJson.getInt(CLB_Constants.JSON_TAG_FILESIZE);
                        if(length > 0) {
                            byte[] data = new byte[CLB_Constants.SOCKET_BUFFER_SIZE];
                            int recvCnt = 0;
                            Debug.d(TAG, "Receiving data, total " + length);
                            while (recvCnt < length) {
                                int recv_once = Math.min(length-recvCnt, CLB_Constants.SOCKET_BUFFER_SIZE);
                                int cnt =  mStreamTransport.read(data, 0, recv_once);
                                if(cnt < 0) {
                                    if (null != l) l.onRecv(null);
                                    break;
                                }
                                if(cnt == 0) {
                                    if (null != l) l.onRecv("");
                                    break;
                                }
                                fos.write(data, 0, cnt);
                                recvCnt += cnt;
                                Debug.d(TAG, "Totally received " + recvCnt + " bytes");
                                if (null != l) l.onProgress(1.0f * recvCnt / length);
                            }
                            if (null != l) l.onRecv(recvCnt + " bytes saved in " + dst);      // 收到数据的总数量
                            fos.flush();
                            fos.close();
                        } else {
                            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED + "\nNo data found");
                        }
//                }
//            });
        } catch (FileNotFoundException e) {
            e.printStackTrace();
            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED);
        } catch (Exception e) {
            e.printStackTrace();
            if (null != l) l.onRecv(CLB_Constants.RESULT_FAILED);
        } finally {
            mTransferring = false;
        }
}
}
