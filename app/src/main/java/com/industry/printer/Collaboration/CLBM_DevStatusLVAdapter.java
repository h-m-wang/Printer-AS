package com.industry.printer.Collaboration;

import android.content.Context;
import android.view.LayoutInflater;
import android.view.View;
import android.view.ViewGroup;
import android.widget.BaseAdapter;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;

import com.industry.printer.R;
import com.industry.printer.Utils.Debug;
import com.industry.printer.ui.CustomerAdapter.MessageListAdater;

import org.json.JSONException;
import org.json.JSONObject;

import java.util.ArrayList;

public class CLBM_DevStatusLVAdapter extends BaseAdapter {
    private static final String TAG = CLBM_DevStatusLVAdapter.class.getSimpleName();

    private Context mContext;
    private ArrayList<StatusValue> mStatusData;
    private ArrayList<StatusValue> mCurrentData;

    public class StatusValue {
        public String title;
        public String value;

        public StatusValue(String t, String v) {
            title = t;
            value = v;
        }
    }

    public CLBM_DevStatusLVAdapter(Context ctx) {
        mContext = ctx;
        mCurrentData = null;
    }

    public boolean updateStatusData(String recv) {
        Debug.d(TAG, recv);
        try {
            ArrayList<StatusValue> statusData = new ArrayList<>();
            JSONObject recvJSON = new JSONObject(recv);
            for(int i=0; i<CLB_Constants.StatusKeys.length; i++) {
                if(recvJSON.has(CLB_Constants.StatusKeys[i])) {
                    statusData.add(new StatusValue(CLB_Constants.StatusKeys[i], recvJSON.getString(CLB_Constants.StatusKeys[i])));
                }
            }
            mStatusData = statusData;
            return true;
        } catch(JSONException e) {
            Debug.e(TAG, e.getMessage() + "\n" + recv);
        }
        return false;
    }

    public void notifyDataChanged() {
        if(null != mStatusData) {
            mCurrentData = mStatusData;
            notifyDataSetChanged();
        }
    }

    @Override
    public int getCount() {
        return (null != mCurrentData ? mCurrentData.size() : 0);
    }

    @Override
    public Object getItem(int i) {
        return (null != mCurrentData ? mCurrentData.get(i) : 0);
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

        if(null != mCurrentData) {
            holder.mTitle.setText(mCurrentData.get(position).title);
            holder.mValue.setText(mCurrentData.get(position).value);
        }

        return convertView;
    }
}
