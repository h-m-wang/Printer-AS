package com.industry.printer.Collaboration;

import android.content.Context;
import android.os.Handler;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.BaseAdapter;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import com.industry.printer.FileFormat.SystemConfigFile;
import com.industry.printer.R;
import com.industry.printer.Utils.Debug;
import com.industry.printer.Utils.StringUtil;
import com.industry.printer.ui.CustomerAdapter.MessageListAdater;

import org.bouncycastle.util.Arrays;
import org.json.JSONArray;
import org.json.JSONException;
import org.json.JSONObject;

import java.util.ArrayList;
import java.util.StringJoiner;

public class CLBM_DevSettingsLVAdapter extends BaseAdapter {
    private static final String TAG = CLBM_DevSettingsLVAdapter.class.getSimpleName();

    private Context mContext;
    private Handler mCallback;
    private CLBM_Device mDevice;

    private int[] mRemoteSettings;
    private int[] mLocalSettings;
    private int[] mCurrentSettings;

    private SystemConfigFile mSysConfig;

    public final static int MESSAGE_SIDE_REMOTE = 0;
    public final static int MESSAGE_SIDE_LOCAL = 1;
    private int mCurrentSide;           // 0: Remote; 1: Local

    public CLBM_DevSettingsLVAdapter(Context ctx, CLBM_Device dev, Handler callback) {
        mContext = ctx;
        mDevice = dev;
        mCallback = callback;
        mCurrentSide = MESSAGE_SIDE_REMOTE;
        mSysConfig = SystemConfigFile.getInstance(mContext);
        mLocalSettings = Arrays.clone(mSysConfig.getParams());
    }

    public boolean updateRemoteSettingsData(String recv) {
        Debug.d(TAG, recv);
        try {
            String[] recvArray = recv.split(",");
            int[] remoteSettings = new int[recvArray.length];
            for(int i=0; i<recvArray.length; i++) {
                remoteSettings[i] = Integer.parseInt(recvArray[i]);
            }
            mRemoteSettings = remoteSettings;
            if(mCurrentSide == MESSAGE_SIDE_REMOTE) mCurrentSettings = mRemoteSettings;
            mCallback.sendEmptyMessage(CLBM_DeviceView.MSG_MESSAGE_UPDATED);
            return true;
        } catch(NumberFormatException e) {
            Debug.e(TAG, e.getMessage() + "\n" + recv);
        }
        return false;
    }

    public void notifyDataChanged() {
        notifyDataSetChanged();
    }

    public void setActiveSide(int activeSide) {
        if(mCurrentSide != activeSide) {
            mCurrentSide = activeSide;
            if(mCurrentSide == MESSAGE_SIDE_REMOTE) {
                mCurrentSettings = mRemoteSettings;
            } else {
                mCurrentSettings = mLocalSettings;
            }
            notifyDataChanged();
        }
    }

    public void sendSettingsToRemote() {
        StringBuilder sb = new StringBuilder();
        for (int i = 0; i < mLocalSettings.length; i++) {
            if (i > 0) sb.append(",");
            sb.append(mLocalSettings[i]);
        }
        mDevice.sendSettingsToRemote(sb.toString(), new CLBM_CmdTransferListener() {
            @Override
            public void onRecv(String recv) {
                if(!StringUtil.isEmpty(recv)) {
                    mCallback.sendEmptyMessage(CLBM_DeviceView.MSG_SETTINGS_SENT);
                }
            }
        });
    }

    @Override
    public int getCount() {
        return (null != mCurrentSettings ? mCurrentSettings.length : 0);
    }

    @Override
    public Object getItem(int i) {
        return (null != mCurrentSettings ? mCurrentSettings[i] : 0);
    }

    @Override
    public long getItemId(int i) {
        return 0;
    }

    private class ItemViewHolder{
        TextView mTitle;
        TextView mValue;
    }

    @Override
    public View getView(int position, View convertView, ViewGroup parent) {
        ItemViewHolder holder;
        if(null == convertView) {
            convertView = ((LayoutInflater) mContext.getSystemService(Context.LAYOUT_INFLATER_SERVICE)).inflate(R.layout.clb_status_lv_item, null);
            holder = new ItemViewHolder();
            holder.mTitle = convertView.findViewById(R.id.item_title);
            holder.mValue = convertView.findViewById(R.id.item_value);
            convertView.setTag(holder);
        } else {
            holder = (ItemViewHolder)convertView.getTag();
        }

        if(null != mCurrentSettings) {
            Debug.d(TAG, "position: " + position);
            holder.mTitle.setText(CLB_Constants.SettingKeys[position]);
            holder.mValue.setText(String.valueOf(mCurrentSettings[position]));
        }

        return convertView;
    }
}
