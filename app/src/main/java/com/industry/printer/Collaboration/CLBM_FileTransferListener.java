package com.industry.printer.Collaboration;

public interface CLBM_FileTransferListener {
//        public void onSent();
    public void onRecv(String recv);
    public void onProgress(float percentage);
//        public void onError(String err);
}
