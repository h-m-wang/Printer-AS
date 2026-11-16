package com.industry.printer.Collaboration;

import com.industry.printer.Utils.StreamTransport;

import org.json.JSONObject;

import java.io.FileInputStream;
import java.io.FileNotFoundException;
import java.io.FileOutputStream;
import java.io.IOException;
import java.net.Socket;

public class CLBM_Transport {
    private static final String TAG = CLBM_Transport.class.getSimpleName();

    private Socket mSocket;
    private StreamTransport mStreamTransport;

    public CLBM_Transport(Socket socket) {
        setSocket(socket);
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

    public synchronized void sendCmd(final String cmd, final CLBM_CmdTransferListener l) {
        mStreamTransport.writeLine(cmd);
        String recv = mStreamTransport.readLine();
        if (null != l) l.onRecv(recv);      // null == recv: 连接已经断开; recv.isEmpty(): 超时
    }

    public synchronized void sendFile(final String cmd, final String src, final String dst, final CLBM_FileTransferListener l) {
        try {
            FileInputStream fis = new FileInputStream(src);
            mStreamTransport.writeLine(String.format(cmd, dst, fis.available()));
            byte[] data = new byte[CLB_Contants.SOCKET_BUFFER_SIZE];
            int total = fis.available(), sent = 0;
            while (fis.available() > 0) {
                int cnt = fis.read(data, 0, Math.min(fis.available(), CLB_Contants.SOCKET_BUFFER_SIZE));
                if (cnt == -1) break;
                if (cnt > 0) mStreamTransport.write(data, 0, cnt);
                sent += cnt;
                if (null != l) l.onProgress(1.0f * sent / total);
            }
            String recv = mStreamTransport.readLine();
            if (null != l) l.onRecv(recv);      // null == recv: 连接已经断开; recv.isEmpty(): 超时
        } catch (FileNotFoundException e) {
            e.printStackTrace();
            if (null != l) l.onRecv(e.getMessage());
        } catch (Exception e) {
            e.printStackTrace();
            if (null != l) l.onRecv(e.getMessage());
        }
    }

    public synchronized void recvFile(final String cmd, final String dst, final CLBM_FileTransferListener l) {
        try {
            FileOutputStream fos = new FileOutputStream(dst);
            mStreamTransport.writeLine(String.format(cmd));
            String recv = mStreamTransport.readLine();
            JSONObject recvJson = new JSONObject(recv);
            int length =  recvJson.getInt(CLB_Contants.JSON_TAG_FILESIZE);
            byte[] data = new byte[CLB_Contants.SOCKET_BUFFER_SIZE];
            int recvCnt = 0;
            while (recvCnt < length) {
                int recv_once = Math.min(length-recvCnt, CLB_Contants.SOCKET_BUFFER_SIZE);
                int cnt =  mStreamTransport.read(data, 0, recv_once);
                if(cnt < 0) break;
                fos.write(data, 0, cnt);
                recvCnt += cnt;
                if (null != l) l.onProgress(1.0f * recvCnt / length);
            }
            fos.flush();
            fos.close();
            if (null != l) l.onRecv(String.valueOf(recvCnt) + " bytes saved in " + dst);      // 收到数据的总数量
        } catch (FileNotFoundException e) {
            e.printStackTrace();
            if (null != l) l.onRecv(e.getMessage());
        } catch (Exception e) {
            e.printStackTrace();
            if (null != l) l.onRecv(e.getMessage());
        }
    }
}
