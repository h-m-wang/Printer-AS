package com.industry.printer.Collaboration;

import com.industry.printer.Utils.ConfigPath;
import com.industry.printer.Utils.Configs;
import com.industry.printer.Utils.Debug;

import java.io.File;
import java.io.FilenameFilter;
import java.util.Arrays;

public class CLB_LocalMessage {
    private static final String TAG = CLB_LocalMessage.class.getSimpleName();

    private static CLB_LocalMessage mInstance = null;
    private String[] mMessages;
    private String mCurLocalMsgPath;

    public static CLB_LocalMessage getInstance() {
        if(null == mInstance) {
            mInstance = new CLB_LocalMessage();
        }
        return mInstance;
    }

    public CLB_LocalMessage() {

    }

    public void setCurrentMessagePath(String path) {
        mCurLocalMsgPath = path;
    }

    public String getCurrentMessage() {
        return mCurLocalMsgPath;
    }

    public void createMessageList() {
        new Thread(new Runnable() {
            @Override
            public void run() {
                String tlkPath = ConfigPath.getTlkPath();
                if (tlkPath == null) {
                    return;
                }

                File rootpath = new File(tlkPath);

                mMessages = rootpath.list(new FilenameFilter() {
                    @Override
                    public boolean accept(File arg0, String arg1) {
                        if (arg1.startsWith(Configs.GROUP_PREFIX)) {
                            return false;
                        }
                        if (!new File(arg0.getPath() + File.separator + arg1 + File.separator + "1.tlk").exists()) {
                            return false;
                        }
                        return true;
                    }
                });
                Arrays.sort(mMessages);
            }
        }).start();
    }

    public String[] getMessageList() {
        return mMessages;
    }
}