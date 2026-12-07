package com.industry.printer.hardware;

import android.content.Context;
import android.os.Handler;
import android.os.Message;

import com.industry.printer.ControlTabActivity;
import com.industry.printer.FileFormat.SystemConfigFile;
import com.industry.printer.PHeader.PrinterNozzle;
import com.industry.printer.Utils.Debug;
import com.industry.printer.Utils.ExportLog2Usb;
import com.industry.printer.Utils.StringUtil;

import java.net.InetAddress;
import java.util.Vector;

public class Hp22mmSCManager implements IInkDevice {
    private static final String TAG = Hp22mmSCManager.class.getSimpleName();

    private final static int PEN_VS_BAG_RATIO           = 3;
// H.M.Wang 2024-12-11 墨水最大值的定位原则：由于根据实验，4列同时打印，打印200次的时候，使用了全部775ml中的10ml，因此，最大值设置为15500会与实际情况同步。同时考虑到可能会有1列单独，2列，3列打印的情况，因此将最大值按1列打印为标准设置，乘以4
// getLocalInk的时候，按着读取的值除以列数，downLocal的时候，按列数减记次数，并且写入OEM_RW
    private static int MAX_BAG_INK_VOLUME_MAXIMUM       = 49600;        // 15500 * 4; 的80%
//    private static int MAX_BAG_INK_VOLUME         = 3150;
//    private static int MAX_PEN_INK_VOLUME         = MAX_BAG_INK_VOLUME * PEN_VS_BAG_RATIO;
// End of H.M.Wang 2024-12-11 墨水最大值
// H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
    private int mMaxBagInkVolume;
// End of H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置

// H.M.Wang 2026-5-25 增加一个虚拟打印模式，当该模式开启以后，忽略硬件IDS，PD的初始化而可以直接开启打印，每次打印的print.bin均输出到存储，以便于从bin文件中确认打印内容，而不知实际输出到打印机硬件
    public static boolean VIRTUAL_PRINT_MODE = false;    // true: 启动虚拟打印；false: 关闭虚拟打印
    public static int PrintCount = 1000;
// End of H.M.Wang 2026-5-25 增加一个虚拟打印模式，当该模式开启以后，忽略硬件IDS，PD的初始化而可以直接开启打印，每次打印的print.bin均输出到存储，以便于从bin文件中确认打印内容，而不知实际输出到打印机硬件

    private Context mContext;
    private Handler mCallback;

    // 暂时只支持1个打印头，将来如果支持多个打印头的话，需要对这里一系列的参数分头管理
// H.M.Wang 2025-2-19 修改能够显示两个头的寿命锁值功能
//    private int mInkLevel;
    private class Hp22mmHead {
        private int mHeadType;      // 1: IDS; 2: PEN
        private int mID;            // 头的ID
// H.M.Wang 2025-10-15 修改变量属性为volatile
        volatile private int mInkLevel;
// End of H.M.Wang 2025-10-15 修改变量属性为volatile
        private boolean mValid;

        public Hp22mmHead(int type, int id) {
            mHeadType = type;
            mID = id;
            mInkLevel = -1;
            mValid = true;
        }
    }
    private Hp22mmHead[] mHeads;

// End of H.M.Wang 2025-2-19 修改能够显示两个头的寿命锁值功能
// H.M.Wang 2024-6-15 初始化成功的标识，用来阻止初始化完成前getLocalInkPercentage函数返回0，导致ControlTabActivity出现报警的问题
    private boolean mInitialized;
// End of H.M.Wang 2024-6-15 初始化成功的标识，用来阻止初始化完成前getLocalInkPercentage函数返回0，导致ControlTabActivity出现报警的问题
// H.M.Wang 2026-12-2 增加一个重新初始化标识，旨在点亮屏幕时，初始化失败3次后标识重新初始化失败
    public int mReInitialization;       // 0: 空闲; 1: 正在重新初始化; 2: 重新初始化成功; 3: 重新初始化失败
    private int mReInitCount;           // 重新初始化的尝试次数
    private boolean mErrReport;
// End of H.M.Wang 2026-12-2 增加一个重新初始化标识，旨在点亮屏幕时，初始化失败3次后标识重新初始化失败
// H.M.Wang 2024-7-10 追加错误信息返回主控制页面的功能
    public static final int MSG_HP22MM_ERROR = 23;
// End of H.M.Wang 2024-7-10 追加错误信息返回主控制页面的功能

// H.M.Wang 2024-11-12 追加一个测试页面启动的标识，如果测试页面启动了，就暂停本类中的守护线程运行
    public static final Object LockObj = new Object();
// End of H.M.Wang 2024-11-12 追加一个测试页面启动的标识，如果测试页面启动了，就暂停本类中的守护线程运行

    public Hp22mmSCManager(Context context) {
        mContext = context;
        mInitialized = false;
    }

    private String mErrStr = "";
    private String mLastError;
    private int mErrCount;

    @Override
    public void init(Handler callback) {
        Debug.d(TAG, "---> enter init()");

// H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
// H.M.Wang 2026-6-25 修改22mm的最大墨水量计算公式，取原计算结果的81%。 2026-7-13 修改为71%
//        mMaxBagInkVolume = MAX_BAG_INK_VOLUME_MAXIMUM;
        mMaxBagInkVolume = (int)(MAX_BAG_INK_VOLUME_MAXIMUM * 0.71f);
// End of H.M.Wang 2026-6-25 修改22mm的最大墨水量计算公式，取原计算结果的81%
// End of H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
        final int nozzle_sel = SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_22MM_NOZZLE_SEL);
        int penArg = ((nozzle_sel >> 8) & 0x00000003);
        if(SystemConfigFile.getInstance().getPNozzle() == PrinterNozzle.MESSAGE_TYPE_108MM) {
            penArg = 0x01;          // 当打印头为108MM的时候，只允许选1头的喷嘴（按只有一个头处理）
// H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
//            mMaxBagInkVolume = (int) (MAX_BAG_INK_VOLUME_MAXIMUM / 1.07f * 0.7f);      // 2026-7-3 在46355的基础上下调30%，46355×0.7＝32448.5
            mMaxBagInkVolume = (int) (MAX_BAG_INK_VOLUME_MAXIMUM / 1.07f * 0.82f);      // 2026-8-26 在46355的基础上下调30%，46355×0.82＝38011
// End of H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
        }
        switch(penArg) {
            case 0x01:
                mHeads = new Hp22mmHead[] {
                        new Hp22mmHead(2, 1), new Hp22mmHead(1, 0)
                };
                break;
            case 0x02:
                mHeads = new Hp22mmHead[] {
                        new Hp22mmHead(2, 2), new Hp22mmHead(1, 0)
                };
                break;
            case 0x03:
                mHeads = new Hp22mmHead[] {
                        new Hp22mmHead(2, 1), new Hp22mmHead(2, 2), new Hp22mmHead(1, 0)
                };
                break;
            default:
                mHeads = new Hp22mmHead[] {
                        new Hp22mmHead(1, 0)
                };
                break;
        }

        mErrStr = "";
        mLastError = "";
        mErrCount = 0;
        mCallback = callback;
        mCallback.sendEmptyMessage(SmartCardManager.MSG_SMARTCARD_INIT_SUCCESS);
        new Thread(new Runnable() {
            @Override
            public void run() {
// H.M.Wang 2026-7-13 取消该操作，因为RFIDDevice与uart都会访问ttyy7，所以对于RFID的访问会跑到IDS/PD的MCU，可能是导致超时的原因
//// H.M.Wang 2025-6-19 当选择SC的时候，使rfid停止发射信号
//                RFIDDevice rf = RFIDDevice.getInstance();
//                rf.disableRfid();
//// End of H.M.Wang 2025-6-19 当选择SC的时候，使rfid停止发射信号
// End of H.M.Wang 2026-7-13 取消该操作，因为RFIDDevice与uart都会访问ttyy7，所以对于RFID的访问会跑到IDS/PD的MCU，可能是导致超时的原因
// H.M.Wang 2026-5-25 虚拟打印模式，直接跳出，不进行实际的初始化和守护
                if(VIRTUAL_PRINT_MODE) {
                    Debug.d(TAG, "VIRTUAL_PRINT_MODE");
                    mInitialized = true;
                    return;
                }
// End of H.M.Wang 2026-5-25 增加一个虚拟打印模式
                mReInitCount = 0;
                mReInitialization = 1;
                mErrReport = true;
                while(true) {
                    synchronized (LockObj) {
                        if (!mInitialized) {
                            while(mReInitialization == 3) try{Thread.sleep(100);}catch(Exception e){}
                            Hp22mm.SetPressurePSI(SystemConfigFile.getInstance(mContext).getParam(SystemConfigFile.INDEX_IDS_PRESURE_PSI));
// H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
                            Hp22mm.setMaxVolmue(mMaxBagInkVolume);
// End of H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
                            // 如果还没有初始化，则尝试初始化。如果失败，则在主页面显示错误，mValid=false会导致所知显示红色，并且beep报警音，睡2秒+1秒再试
                            int error = Hp22mm.initHp22mm(nozzle_sel);
                            if(error == 0) {
if(Hp22mm.THIRD_PARTY_PROGRAMER) return;
                                mCallback.obtainMessage(MSG_HP22MM_ERROR, 0, 0, "").sendToTarget();
                                mInitialized = true;
                                mReInitialization = 2;
                                mErrReport = true;
                            } else {
                                String errString;
// H.M.Wang 2025-1-20 修改初始化失败返回信息，当C31和C77的打印头数量一致，但是C77指定的打印头和实际安装的打印头不匹配的情况下，会发生DoPairing错误，返回-254错误及相应错误信息；如果C31指定单头，但C77指定双头时，返回-255错误，其它hp22mm库返回错误照旧
                                if(error == -254) {     // DoPairing failed. 可能是C77指定的头和实际连接打印头不一致
                                    errString = "Pairing failed. Please check C77 head setting";
                                    if(mErrReport) mCallback.obtainMessage(MSG_HP22MM_ERROR, 1, 0, errString).sendToTarget();
// H.M.Wang 2026-4-2 增加当配对失败时，读取一下sc卡，以确定是否sc卡插牢了
                                } else if(error == -252) {
                                    errString = "Error occured when reading SC of Head 1";
                                    if(mErrReport) mCallback.obtainMessage(MSG_HP22MM_ERROR, 1, 0, errString).sendToTarget();
                                } else if(error == -251) {
                                    errString = "Error occured when reading SC of Head 2";
                                    if(mErrReport) mCallback.obtainMessage(MSG_HP22MM_ERROR, 1, 0, errString).sendToTarget();
// End of H.M.Wang 2026-4-2 增加当配对失败时，读取一下sc卡，以确定是否sc卡插牢了
                                } else if(error == -255) {      // hp22mm类型却在C77制定了两个打印头
                                    errString = "Too many heads indicated in C77";
                                    if(mErrReport) mCallback.obtainMessage(MSG_HP22MM_ERROR, 1, 0, errString).sendToTarget();
                                } else if(error == -253) {      // hp22mm类型却在C77制定了两个打印头
                                    errString = "Too few heads indicated in C77";
                                    if(mErrReport) mCallback.obtainMessage(MSG_HP22MM_ERROR, 1, 0, errString).sendToTarget();
                                } else {    // 其它错误
                                    errString = Hp22mm.getErrString();
                                    if(mErrReport) mCallback.obtainMessage(MSG_HP22MM_ERROR, 1, 0, errString).sendToTarget();
// H.M.Wang 2026-8-10 增加一个保存超时状态的变量，当发生超时时=1，初始状况=0
                                    if(errString.equals("UART_TIMEOUT")) {
                                        Hp22mm.gUartErrorTimeout = true;
                                        FpgaGpioOperation.updateSettings(mContext, null, FpgaGpioOperation.SETTING_TYPE_NORMAL);
                                        try {Thread.sleep(2500);} catch (Exception e) {}
                                        Hp22mm.gUartErrorTimeout = false;
                                        FpgaGpioOperation.updateSettings(mContext, null, FpgaGpioOperation.SETTING_TYPE_NORMAL);
                                        try {Thread.sleep(5000);} catch (Exception e) {}
                                    }
// End of H.M.Wang 2026-8-10 增加一个保存超时状态的变量，当发生超时时=1，初始状况=0
                                }
                                ExportLog2Usb.writeHp22mmErrLog(errString + "\r\n");

                                try {Thread.sleep(2000);} catch (Exception e) {}
// End of H.M.Wang 2025-1-20 修改初始化失败返回信息，当C31和C77的打印头数量一致，但是C77指定的打印头和实际安装的打印头不匹配的情况下，会发生DoPairing错误，返回-254错误及相应错误信息；如果C31指定单头，但C77指定双头时，返回-255错误，其它hp22mm库返回错误照旧
                                mReInitCount++;
                                if(mReInitCount > 2) {
                                    mReInitialization = 3;
                                    mReInitCount = 0;
                                }
                            }
                        }
                        // 如果初始化成功，则每个1秒获取底层的错误信息，如果有错误，则报错。如果没有，则恢复正常
                        String errStr = Hp22mm.getErrString();
                        Debug.d(TAG, "========ErrStr: [" + errStr + "]");
// H.M.Wang 2026-2-3 修改错误显示策略，假如数次获取错误码的序列为 0，0，0，0，14，0，0，14，15，15，0，0，0，则显示出来的错误信息为 14(2),15(3),并且在收到非0时报警，收到0时不报警
                        String tmpErr = "";
                        if(!errStr.isEmpty()) {
                            int errorPos = errStr.indexOf("ERROR");
                            if(errorPos >= 0) {
                                ExportLog2Usb.writeHp22mmErrLog(errStr.substring(errorPos) + "\r\n");
                                errStr = errStr.substring(0, errorPos);
                                if("0".equals(errStr))
                                    if(mErrReport) mCallback.obtainMessage(ControlTabActivity.MESSAGE_RFID_ALARM,6, 0, null).sendToTarget();
                            }

                            if(!"0".equals(errStr)) {
                                if(!mLastError.equals(errStr)) {
                                    if(!mLastError.isEmpty()) {
                                        if(errStr.startsWith("PS") || errStr.startsWith("HS")) {
                                            tmpErr = errStr;
                                        } else {
                                            if(mErrCount > 1) {
                                                mErrStr += "(" + mErrCount + ")";
                                            }
                                            mErrStr = mErrStr + "," + errStr;
                                        }
                                    } else {
                                        mErrStr = errStr;
                                    }
                                    mLastError = errStr;
                                    mErrCount = 0;
                                }
                                mErrCount++;
                                if(mErrReport) mCallback.obtainMessage(MSG_HP22MM_ERROR, 1, 0, tmpErr + mErrStr + (mErrCount > 1 ? "(" + mErrCount + ")" : "")).sendToTarget();    // 无报警声 arg1=0
                            }
                        }
// End of H.M.Wang 2026-2-3 修改错误显示策略，假如数次获取错误码的序列为 0，0，0，0，14，0，0，14，15，15，0，0，0，则显示出来的错误信息为 14(2),15(3),并且在收到非0时报警，收到0时不报警

                        for(int i=0; i<mHeads.length; i++) {
                            mHeads[i].mValid = (Hp22mm.getRunningState((i+1)%mHeads.length) == 1 ? true : (mErrReport ? false : true));
                        }
                    }
                    try {Thread.sleep(1000);} catch (Exception e) {}
                }
            }
        }).start();
    }

    @Override
    public boolean checkUID(int heads) {
        mCallback.sendEmptyMessage(SmartCardManager.MSG_SMARTCARD_CHECK_SUCCESS);
        return true;
    }

    public int getSlotCount(int head) {
        int slotCount = 1;
        int ns = SystemConfigFile.getInstance(mContext).getParam(SystemConfigFile.INDEX_22MM_NOZZLE_SEL);
        if(head == 1) ns = (ns >> 4);
        ns &= 0x0F;
        if(ns == 0x00 || ns == 0x01 || ns == 0x02 || ns == 0x04 || ns == 0x08) {
            slotCount = 1;
        } else
        if(ns == 0x03 || ns == 0x05 || ns == 0x06 || ns == 0x09 || ns == 0x0A || ns == 0x0C) {
            slotCount = 2;
        } else
        if(ns == 0x07 || ns == 0x0B || ns == 0x0D || ns == 0x0E) {
            slotCount = 3;
        } else
        if(ns == 0x0F) {
            slotCount = 4;
        }
        Debug.d(TAG, "Slot Count: " + slotCount + "[" + Integer.toHexString(ns) + "]");
        return slotCount;
    }

// H.M.Wang 2026-11-3 直接读消耗掉的锁值，用于108mm的打印头显示，108mm的打印头不再显示百分比，而是显示实际消耗的锁值
    public int getConsumedInk(int head) {
        if(mHeads[head].mInkLevel >= 0) {
            return ((head == mHeads.length-1) ? 1 : 7) * mMaxBagInkVolume - mHeads[head].mInkLevel;     // 实际就是初始化时读来的SC的RW中保存的数值，加上打印过程中消耗掉锁值数量
        }
        return 0;
    }
// End of H.M.Wang 2026-11-3 直接读消耗掉的锁值，用于108mm的打印头显示，108mm的打印头不再显示百分比，而是显示实际消耗的锁值

    @Override
    public float getLocalInk(int head) {
// H.M.Wang 2026-5-25 虚拟打印模式。返回最大墨量
        if(VIRTUAL_PRINT_MODE) {
// H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
//            mHeads[head].mInkLevel = ((head == mHeads.length-1) ? 1 : 7) * MAX_BAG_INK_VOLUME_MAXIMUM;
            mHeads[head].mInkLevel = ((head == mHeads.length-1) ? 1 : 7) * mMaxBagInkVolume;
// End of H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
            mHeads[head].mValid = true;
            return mHeads[head].mInkLevel;
        };
// End of H.M.Wang 2026-5-25 增加一个虚拟打印模式
// H.M.Wang 2024-12-10 从SC的OEM中读取当前值
        if(mInitialized && mHeads[head].mInkLevel == -1) {
            int level = Hp22mm.getLocalInk(mHeads[head].mID);        // 目的是将IDS的序号变为0，其它的头的序号从1开始计数
            if(level == -1) {
                mHeads[head].mInkLevel = -1;
                mHeads[head].mValid = false;
            } else {
// H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
//                mHeads[head].mInkLevel = ((head == mHeads.length-1) ? 1 : 7) * MAX_BAG_INK_VOLUME_MAXIMUM - level;   // PEN的最大值是IDS的5倍
                mHeads[head].mInkLevel = ((head == mHeads.length-1) ? 1 : 7) * mMaxBagInkVolume - level;   // PEN的最大值是IDS的5倍
// End of H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
                mHeads[head].mValid = true;
            }
        }
// End of H.M.Wang 2024-12-10 从SC的OEM中读取当前值
        return mHeads[head].mInkLevel;
    }

    @Override
    public float getLocalInkPercentage(int head) {
// H.M.Wang 2026-5-25 虚拟打印模式。返回最大墨量
        if(VIRTUAL_PRINT_MODE) {
            return 100.0f;
        };
// End of H.M.Wang 2026-5-25 增加一个虚拟打印模式
// H.M.Wang 2024-12-10 从SC的OEM中读取当前值
//        int usableVol = Hp22mm.getUsableVol();
//        if(usableVol > 0)
//            return 100.0f - 100.0f * Hp22mm.getConsumedVol() / Hp22mm.getUsableVol();
        if(mHeads[head].mInkLevel >= 0) {
// H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
//            float ret = (100.0f * mHeads[head].mInkLevel / ((head == mHeads.length-1 ? 1:7) * MAX_BAG_INK_VOLUME_MAXIMUM));
            float ret = (100.0f * mHeads[head].mInkLevel / ((head == mHeads.length-1 ? 1:7) * mMaxBagInkVolume));
// End of H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
            return (ret > 100.0f ? 100.0f : ret);
// End of H.M.Wang 2024-12-10 从SC的OEM中读取当前值
        } else if(!mInitialized)
            return 50.0f;           // 在还没有初始化的情况下，返回100以防止报警
        else
            return 0.0f;
    }

    @Override
    public boolean isValid(int dev) {
        return mHeads[dev].mValid;
    }

    @Override
    public int getFeature(int device, int index) {
        if(index == 4) {
            // Voltage
            return SystemConfigFile.getInstance(mContext).getParam(25);
        } else if(index == 5) {
            // Pulse
            return SystemConfigFile.getInstance(mContext).getParam(27);
        }
        return 0;
    }

    @Override
    public void downLocal(int dev) {
// H.M.Wang 2026-5-25 虚拟打印模式。直接返回不减记
        if(VIRTUAL_PRINT_MODE) {
            return;
        };
// End of H.M.Wang 2026-5-25 增加一个虚拟打印模式
        if(mHeads[dev].mInkLevel > 0) {
// H.M.Wang 2024-12-11 根据列数调整减记值
            mHeads[dev].mInkLevel--;
            if(mInitialized) {
                Hp22mm.downLocal(mHeads[dev].mID, ((dev == mHeads.length-1) ? 1 : 7) * mMaxBagInkVolume - mHeads[dev].mInkLevel);    // 减记PENx
            }
// End of H.M.Wang 2024-12-11 根据列数调整减记值
        }
    }

    @Override
    public void switchRfid(int i) {

    }

    @Override
    public void defaultInkForIgnoreRfid() {

    }

    @Override
    public float getMaxRatio(int dev) {
        return 1.0f;
    }

    public int startPrint() {
// H.M.Wang 2026-5-25 虚拟打印模式。直接返回
        if(VIRTUAL_PRINT_MODE) {
            return 0;
        };
// End of H.M.Wang 2026-5-25 增加一个虚拟打印模式
        if(mInitialized) {
// H.M.Wang 2026-10-16 增加开始打印和停止打印接口，开始打印时，设置打印中标识，并且启动上电。停止打印时关闭打印中标识，断电
            final int nozzle_sel = SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_22MM_NOZZLE_SEL);
            int penArg = ((nozzle_sel >> 8) & 0x00000003);
            if(SystemConfigFile.getInstance().getPNozzle() == PrinterNozzle.MESSAGE_TYPE_108MM) {
                penArg = 0x01;          // 当打印头为108MM的时候，只允许选1头的喷嘴（按只有一个头处理）
            }
            switch(penArg) {
                case 0x01:
                    if (0 != Hp22mm.pdPowerOn(0, SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_WARMING))) {
                        return -1;
                    }
                    break;
                case 0x02:
                    if (0 != Hp22mm.pdPowerOn(1, SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_WARMING))) {
                        return -1;
                    }
                    break;
                case 0x03:
                    if (0 != Hp22mm.pdPowerOn(0, SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_WARMING)) ||
                        0 != Hp22mm.pdPowerOn(1, SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_WARMING))) {
                        return -1;
                    }
                    break;
            }
// H.M.Wang 2025-2-17 上电后停止加热，只有开始打印后再加热
// H.M.Wang 2026-10-20 当P63=1时，禁止加热
            if(SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_WARMING) == 1) {
                Hp22mm.EnableWarming(0);
            } else {
                Hp22mm.EnableWarming(1);
            }
// End of H.M.Wang 2026-10-20 当P63=1时，禁止加热
// End of H.M.Wang 2025-2-17 上电后停止加热，只有开始打印后再加热
            Hp22mm.startPrint();
// End of H.M.Wang 2026-10-16 增加开始打印和停止打印接口，开始打印时，设置打印中标识，并且启动上电。停止打印时关闭打印中标识，断电
            return 0;
        } else return -1;
    }

    public int stopPrint() {
// H.M.Wang 2026-5-25 虚拟打印模式。直接返回
        if(VIRTUAL_PRINT_MODE) {
            return 0;
        };
// End of H.M.Wang 2026-5-25 增加一个虚拟打印模式
// H.M.Wang 2025-2-17 上电后停止加热，只有开始打印后再加热
        Hp22mm.EnableWarming(0);
// End of H.M.Wang 2025-2-17 上电后停止加热，只有开始打印后再加热
// H.M.Wang 2026-10-16 增加开始打印和停止打印接口，开始打印时，设置打印中标识，并且启动上电。停止打印时关闭打印中标识，断电
        Hp22mm.stopPrint();
        final int nozzle_sel = SystemConfigFile.getInstance().getParam(SystemConfigFile.INDEX_22MM_NOZZLE_SEL);
        int penArg = ((nozzle_sel >> 8) & 0x00000003);
        if(SystemConfigFile.getInstance().getPNozzle() == PrinterNozzle.MESSAGE_TYPE_108MM) {
            penArg = 0x01;          // 当打印头为108MM的时候，只允许选1头的喷嘴（按只有一个头处理）
        }
        switch(penArg) {
            case 0x01:
                Hp22mm.pdPowerOff(0);
                break;
            case 0x02:
                Hp22mm.pdPowerOff(1);
                break;
            case 0x03:
                Hp22mm.pdPowerOff(0);
                Hp22mm.pdPowerOff(1);
                break;
        }
// End of H.M.Wang 2026-10-16 增加开始打印和停止打印接口，开始打印时，设置打印中标识，并且启动上电。停止打印时关闭打印中标识，断电
        return 0;
    }

// H.M.Wang 2026-11-30 设置一个重新初始化的命令，用来在休眠后，重新亮屏时对ids和pd硬件进行重新初始化
    public void standby() {
        mErrReport = false;
        Hp22mm.standby();
    }

    public void reInit() {
        mReInitCount = 0;
        Hp22mm.reInit();
        Hp22mm.mIDSInitialized = false;
        mInitialized = false;
    }
// End of H.M.Wang 2026-11-30 设置一个重新初始化的命令，用来在休眠后，重新亮屏时对ids和pd硬件进行重新初始化

// H.M.Wang 2025-2-19 修改能够显示两个头的寿命锁值功能
    public int getInkCount() {
        if(null != mHeads) return mHeads.length;else return 0;
    }
// End of H.M.Wang 2025-2-19 修改能够显示两个头的寿命锁值功能

    public int getHeadId(int index) {
        if(index >= 0 && index < mHeads.length)
            return mHeads[index].mID;
        else
            return 0;       // 与IDS同号，实际没有意义。在画面中，IDS显示为B
    }

// H.M.Wang 2026-7-31 追加判断是否初始化完成的判断函数，在初始化完成前禁止一些如点击开始打印的操作
    @Override
    public boolean isInitialized(int dev) {
        return mInitialized;
    }
// End of H.M.Wang 2026-7-31 追加判断是否初始化完成的判断函数，在初始化完成前禁止一些如点击开始打印的操作
}
