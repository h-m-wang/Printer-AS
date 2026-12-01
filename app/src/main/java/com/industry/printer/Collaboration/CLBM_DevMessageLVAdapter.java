package com.industry.printer.Collaboration;

import android.app.ActionBar;
import android.content.Context;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.Color;
import android.os.Handler;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.BaseAdapter;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import com.industry.printer.Constants.Constants;
import com.industry.printer.R;
import com.industry.printer.Utils.ConfigPath;
import com.industry.printer.Utils.Debug;
import com.industry.printer.Utils.StringUtil;

import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.io.File;
import java.util.ArrayList;
import java.util.concurrent.CountDownLatch;

public class CLBM_DevMessageLVAdapter extends BaseAdapter {
    private static final String TAG = CLBM_DevMessageLVAdapter.class.getSimpleName();

    private Context mContext;
    private Handler mCallback;
    private CLBM_Device mDevice;

    private ArrayList<MessageValue> mRemoteMsgList;
    private ArrayList<MessageValue> mLocalMsgList;
    private ArrayList<MessageValue> mCurrentMsgList;

    public final static int MESSAGE_SIDE_REMOTE = 0;
    public final static int MESSAGE_SIDE_LOCAL = 1;
    private int mCurrentSide;           // 0: Remote; 1: Local

    private String mCurMsgRemote;
    private int mCurRemoteMsgPos;
    private int mCurLocalMsgPos;

    public class MessageValue {
        public String title;
        public String path;
        public boolean selected;

        public MessageValue(String t, String p, boolean s) {
            title = t;
            path = p;
            selected = s;
        }
    }

    public CLBM_DevMessageLVAdapter(Context ctx, CLBM_Device dev, Handler callback) {
        mContext = ctx;
        mCurrentSide = MESSAGE_SIDE_REMOTE;
        mDevice = dev;
        mCallback = callback;
        mCurRemoteMsgPos = 0;
        mCurLocalMsgPos = 0;
        initData();
    }

    private boolean pickupRemoteMessageList(String recv) {
        try {
            ArrayList<MessageValue> remoteMsgList = new ArrayList<>();
            JSONObject recvJSON = new JSONObject(recv);
            mCurMsgRemote = recvJSON.getString(CLB_Constants.JSON_TAG_CURRENT_MSG);
            JSONArray msgListJson = recvJSON.getJSONArray(CLB_Constants.JSON_TAG_MSG_LIST);
            for(int i=0; i<msgListJson.length(); i++) {
                final MessageValue mv = new MessageValue(msgListJson.getString(i), null, (i==mCurRemoteMsgPos?true:false));
                remoteMsgList.add(mv);
            }
            mRemoteMsgList = remoteMsgList;
            if(mCurrentSide == MESSAGE_SIDE_REMOTE) mCurrentMsgList = mRemoteMsgList;
            mCallback.sendEmptyMessage(CLBM_DeviceView.MSG_MESSAGE_UPDATED);

            new Thread(new Runnable() {
                @Override
                public void run() {
                    for(final MessageValue mv : mRemoteMsgList) {
                        final String savePath = CLB_Constants.CollaborationWorkPath + File.separator + mDevice.getIPAddress() + "_" + mv.title + "_" + System.currentTimeMillis() + ".bmp";
                        mDevice.getMessagePreview(mv.title, savePath, new CLBM_FileTransferListener() {
                            @Override
                            public void onRecv(String recv) {
                                if(!StringUtil.isEmpty(recv)) {
                                    mv.path = savePath;
                                    mCallback.sendEmptyMessage(CLBM_DeviceView.MSG_MESSAGE_UPDATED);
                                }
                            }

                            @Override
                            public void onProgress(float percentage) {

                            }
                        });
                    }
                }
            }).start();
            return true;
        } catch(JSONException e) {
            Debug.e(TAG, e.getMessage());
        }
        return false;
    }

    private boolean pickupLocalMessageList() {
        CLB_LocalMessage lm = CLB_LocalMessage.getInstance();
        String[] localMsgs = lm.getMessageList();
        ArrayList<MessageValue> localMsgList = new ArrayList<>();
        for(int i=0; i<localMsgs.length; i++) {
            MessageValue mv = new MessageValue(
                localMsgs[i],
             ConfigPath.getTlkPath() + File.separator + localMsgs[i] + File.separator + "1.bmp",
                (i==mCurLocalMsgPos?true:false));
            localMsgList.add(mv);
        }
        mLocalMsgList = localMsgList;
        if(mCurrentSide == MESSAGE_SIDE_LOCAL) mCurrentMsgList = mRemoteMsgList;
        return true;
    }

    private void initData() {
        new Thread(new Runnable() {
            @Override
            public void run() {
                try{Thread.sleep(5000);}catch(Exception e){}

                pickupLocalMessageList();
//                for(int i=0; i<mLocalMsgList.size(); i++) {
//                    Debug.d(TAG, "Local " + i + ": " + mLocalMsgList.get(i).title);
//                }
//                Debug.d(TAG, "Local Current: " + CLB_LocalMessage.getInstance().getCurrentMessage());

                mDevice.getMessageList(new CLBM_CmdTransferListener() {
                    @Override
                    public void onRecv(String recv) {
                        if(!StringUtil.isEmpty(recv)) {         // 只处理正确报文，断联和超时均由定期执行的getPrinterStatus来报告
                            Debug.d(TAG, recv);
                            pickupRemoteMessageList(recv);
//                            for(int i=0; i<mRemoteMsgList.size(); i++) {
//                                Debug.d(TAG, "Remote " + i + ": " + mRemoteMsgList.get(i).title);
//                            }
//                            Debug.d(TAG, "Remote Current: " + mCurMsgRemote);
                        }
                    }
                });
            }
        }).start();
    }

    public void setActiveSide(int activeSide) {
        if(mCurrentSide != activeSide) {
            mCurrentSide = activeSide;
            if(mCurrentSide == MESSAGE_SIDE_REMOTE) {
                mCurrentMsgList = mRemoteMsgList;
            } else {
                mCurrentMsgList = mLocalMsgList;
            }
            notifyDataChanged();
        }
    }

    public void notifyDataChanged() {
        notifyDataSetChanged();
    }

    public void onItemSelected(int pos) {
        if(mCurrentSide == MESSAGE_SIDE_REMOTE) {
            mCurRemoteMsgPos = pos;
        } else {
            mCurLocalMsgPos = pos;
        }
    }

    boolean succeeded = true;
    private void sendMessageToRemote(int pos) {
        File rootFile = new File(ConfigPath.getTlkDir(mLocalMsgList.get(pos).title));
        String[] files = rootFile.list();
        CountDownLatch cdl = new CountDownLatch(1);
        for(String f : files) {
            String file = rootFile.getAbsolutePath() + File.separator + f;
            final CountDownLatch fcdl = cdl;
            mCallback.obtainMessage(CLBM_DeviceView.MSG_START_PROGRESS, 0,0, file).sendToTarget();
            mDevice.sendMsgToRemote(file, file, new CLBM_FileTransferListener() {
                @Override
                public void onRecv(String recv) {
                    if(StringUtil.isEmpty(recv) || recv.startsWith(CLB_Constants.RESULT_FAILED)) succeeded = false;
                    fcdl.countDown();
                }

                @Override
                public void onProgress(float percentage) {
                    mCallback.obtainMessage(CLBM_DeviceView.MSG_UPDATE_PROGRESS, (int)(percentage * 10000),0).sendToTarget();
                }
            });
            try{
                fcdl.await();
                cdl = new CountDownLatch(1);
            } catch (InterruptedException e) {
                e.printStackTrace();
            }
        }
        mCallback.sendEmptyMessage(CLBM_DeviceView.MSG_FINISH_PROGRESS);
        if(succeeded) {
            mCallback.obtainMessage(CLBM_DeviceView.MSG_SHOW_NOTICE, CLB_Constants.RESULT_OK);
            mRemoteMsgList.add(0, mLocalMsgList.get(pos));
            mCurMsgRemote = mLocalMsgList.get(pos).title;
        } else {
            mCallback.obtainMessage(CLBM_DeviceView.MSG_SHOW_NOTICE, CLB_Constants.RESULT_FAILED);
        }
    }


    public void onActionBtnPushed() {
        if(mCurrentSide == MESSAGE_SIDE_REMOTE) {
            mDevice.selectRemoteMessage(mRemoteMsgList.get(mCurRemoteMsgPos).title, new CLBM_CmdTransferListener() {
                @Override
                public void onRecv(String recv) {
                    if(!StringUtil.isEmpty(recv) && recv.startsWith(CLB_Constants.RESULT_OK)) {
                        mCurMsgRemote = mRemoteMsgList.get(mCurRemoteMsgPos).title;
                        mCallback.sendEmptyMessage(CLBM_DeviceView.MSG_MESSAGE_UPDATED);
                        mCallback.obtainMessage(CLBM_DeviceView.MSG_REMOTE_MSG_SELECTED, recv).sendToTarget();
                    } else {
                        mCallback.obtainMessage(CLBM_DeviceView.MSG_SHOW_NOTICE, CLB_Constants.RESULT_FAILED);
                    }
                }
            });
        } else {
            new Thread(new Runnable() {
                @Override
                public void run() {
                   if(mDevice.isSelfDevice()) {
                       mCallback.obtainMessage(CLBM_DeviceView.MSG_SHOW_NOTICE, CLB_Constants.RESULT_FAILED + "\nCannot send message to itself").sendToTarget();
                       return;
                   }
                   sendMessageToRemote(mCurLocalMsgPos);
                }
            }).start();
        }
    }

    private class ItemViewHolder{
        TextView mTitle;		//message title
        LinearLayout mllPreview;
        ImageView mSelected;
    }

    @Override
    public int getCount() {
        return (null != mCurrentMsgList ? mCurrentMsgList.size() : 0);
    }

    @Override
    public Object getItem(int i) {
        return (null != mCurrentMsgList ? mCurrentMsgList.get(i) : 0);
    }

    @Override
    public long getItemId(int i) {
        return 0;
    }

    ItemViewHolder holder;
    @Override
    public View getView(int position, View convertView, ViewGroup parent) {
        Debug.d(TAG, "Side: " + mCurrentSide + "; position: " + position + "; Title: " + mCurrentMsgList.get(position).title + "; Path: " + mCurrentMsgList.get(position).path);
        if(null == convertView) {
            convertView = ((LayoutInflater) mContext.getSystemService(Context.LAYOUT_INFLATER_SERVICE)).inflate(R.layout.clb_message_lv_item, null);
            holder = new ItemViewHolder();
            holder.mllPreview = (LinearLayout) convertView.findViewById(R.id.ll_preview);
            holder.mTitle = (TextView) convertView.findViewById(R.id.tv_msg_title);
            holder.mSelected = (ImageView) convertView.findViewById(R.id.image_selected);
            convertView.setTag(holder);
        } else {
            holder = (ItemViewHolder)convertView.getTag();
        }

        if(!StringUtil.isEmpty(mCurrentMsgList.get(position).path)) {
            Bitmap preBitmap = BitmapFactory.decodeFile(mCurrentMsgList.get(position).path);
            holder.mllPreview.removeAllViews();
            if(null != preBitmap) {
                Debug.d(TAG, "Path: (" + position + ")" + mCurrentMsgList.get(position).path + "; preBitmap = [" + preBitmap.getWidth() + "," + preBitmap.getHeight() + "]");
                int x = 0;
                float scale = 1;
                float height = (holder.mllPreview.getHeight() == 0 ? 75 : holder.mllPreview.getHeight());
                scale = (height/preBitmap.getHeight());
                while(x < preBitmap.getWidth()) {
                    int cutWidth = Math.min(preBitmap.getWidth() - x, 1200);
                    Debug.d(TAG, "msg: " + mCurrentMsgList.get(position).title + "; x = " + x  + "; scale = " + scale + "; cutWidth = " + cutWidth);
                    Bitmap child = Bitmap.createBitmap(preBitmap, x, 0, cutWidth, preBitmap.getHeight());
                    Bitmap scaledChild = Bitmap.createScaledBitmap(child, (int) (cutWidth*scale), (int) (preBitmap.getHeight()*scale), true);
                    x += cutWidth;
                    ImageView imgView = new ImageView(mContext);
                    imgView.setScaleType(ImageView.ScaleType.FIT_XY);
                    imgView.setLayoutParams(new ActionBar.LayoutParams(scaledChild.getWidth(),scaledChild.getHeight()));
                    imgView.setBackgroundColor(Color.WHITE);
                    imgView.setImageBitmap(scaledChild);
                    holder.mllPreview.addView(imgView);
                }
            }
            if(mCurrentSide == MESSAGE_SIDE_REMOTE) {
                if(mCurRemoteMsgPos == position) {
                    holder.mSelected.setVisibility(View.VISIBLE);
                } else {
                    holder.mSelected.setVisibility(View.GONE);
                }
                holder.mTitle.setText(mCurrentMsgList.get(position).title);
                if(mCurMsgRemote.equals(mCurrentMsgList.get(position).title)) {
                    holder.mTitle.setBackgroundColor(Color.RED);
                } else {
                    holder.mTitle.setBackgroundColor(Color.BLACK);
                }
            } else {
                if(mCurLocalMsgPos == position) {
                    holder.mSelected.setVisibility(View.VISIBLE);
                } else {
                    holder.mSelected.setVisibility(View.GONE);
                }
                holder.mTitle.setText(mCurrentMsgList.get(position).title);
                if(CLB_LocalMessage.getInstance().getCurrentMessage().equals(mCurrentMsgList.get(position).title)) {
                    holder.mTitle.setBackgroundColor(Color.RED);
                } else {
                    holder.mTitle.setBackgroundColor(Color.BLACK);
                }
            }
        }
        return convertView;
    }
}
