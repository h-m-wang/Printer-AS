package com.industry.printer.Collaboration;

import com.industry.printer.FileFormat.SystemConfigFile;
import com.industry.printer.Utils.Debug;
import com.industry.printer.Utils.StreamTransport;

import org.json.JSONException;
import org.json.JSONObject;

import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.net.Socket;
import java.util.concurrent.Executors;

public class CLBS_Transport {
    private static final String TAG = CLBS_Transport.class.getSimpleName();

    private Socket mSocket;
    private StreamTransport mStreamTransport;

    public CLBS_Transport(Socket socket) {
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

    public void close() {
        if(null != mStreamTransport) mStreamTransport.close();
        try {
            mSocket.close();
        } catch (IOException e) {
            e.printStackTrace();
        } catch (Exception e) {
            e.printStackTrace();
        }
    }

    public String readCmd() {
        return mStreamTransport.readLine();
    }

    public void writeResponse(String response) {
        mStreamTransport.writeLine(response);
    }

    public int sendFile(String savePath) {
        FileInputStream fis = null;

        try {
            fis = new FileInputStream(savePath);
            int length = fis.available();

            JSONObject retJSON = new JSONObject();
            retJSON.put(CLB_Constants.JSON_TAG_FILESIZE, length);
            mStreamTransport.writeLine(retJSON.toString());
            Thread.sleep(100);
            if(length == 0) return 0;

            byte[] buffer = new byte[CLB_Constants.SOCKET_BUFFER_SIZE];

            int bytesSent = 0;
            while (bytesSent < length) {
                int sendBytes = Math.min(length-bytesSent, CLB_Constants.SOCKET_BUFFER_SIZE);
                fis.read(buffer, 0, sendBytes);
                mStreamTransport.write(buffer, 0, sendBytes);
                bytesSent += sendBytes;
            }
            Debug.d(TAG, "--->sent: " + bytesSent + "; total: " + length);
            return 0;
        } catch(Exception e){
            try {
                JSONObject retJSON = new JSONObject();
                retJSON.put(CLB_Constants.JSON_TAG_FILESIZE, 0);
                mStreamTransport.writeLine(retJSON.toString());
            }catch(JSONException jsone) {
                jsone.printStackTrace();
            }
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

    public int recvFile(String savePath, int length) {
        FileOutputStream fos = null;

        try {
            fos = new FileOutputStream(savePath, false);

            byte[] buffer = new byte[CLB_Constants.SOCKET_BUFFER_SIZE];
            int totalReceived = 0;

            while (totalReceived < length) {
                int readBytes = Math.min(length-totalReceived, CLB_Constants.SOCKET_BUFFER_SIZE);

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
}
