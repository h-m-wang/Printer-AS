package com.industry.printer.Collaboration;

import com.industry.printer.R;
import com.industry.printer.Utils.Configs;

public class CLB_Constants {
    public final static int PORT = 4551;           // port number;

    public final static String ERR_DISCONNECTED = "Connection broken";
    public final static String ERR_TIMEOUT = "Timeout";

    public final static String CMD_SAY_HELLO = "Hello Kitty";
    public final static String CMD_GET_PRINTER_STATUS = "GetPrinterStatus";
    public final static String CMD_GET_PRINTER_DATA = "GetPrinterData";
    public final static String CMD_GET_MSG_LIST = "GetMessageList";
    public final static String CMD_GET_MSG_PREVIEW = "GetMessagePreview";
    public final static String CMD_SEND_MESSAGE = "SendFile";
    public final static String CMD_SEL_MSG = "SelectMessage";
    public final static String CMD_GET_SETTINGS = "GetSettings";
    public final static String CMD_SEND_SETTINGS = "SendSettings";
    public final static String CMD_DOWNLOAD_APKLOG = "DownloadApkLog";
    public final static String CMD_DOWNLOAD_IMGLOG = "DownloadImgLog";
    public final static String CMD_DOWNLOAD_HP22MMERRLOG = "DownloadHp22mmErrLog";
    public final static String CMD_UPGRADE_APK = "UpgradeAPK";
    public final static String CMD_UPGRADE_FPGA_KO = "UpgradeFpgaKO";
    public final static String CMD_UPGRADE_GPIO_KO = "UpgradeGpioKO";
    public final static String CMD_START_PRINT = "StartPrint";
    public final static String CMD_STOP_PRINT = "StopPrint";

    public final static String JSON_CMD = "Cmd";
    public final static String JSON_PARAM1 = "Param1";
    public final static String JSON_PARAM2 = "Param2";
    public final static String JSON_FROM = "From";
    public final static String JSON_TO_ID = "ToID";
    public final static String JSON_TO_ADDRESS = "ToAddr";
    public final static String RESULT_OK = "Done";
    public final static String RESULT_FAILED = "Failed";

    public final static int SOCKET_BUFFER_SIZE = 8192*4;

    public final static String[] StatusKeys = new String[] {
            "Status",
            "P1",
            "P2",
            "P3",
            "P4",
            "P5",
            "P6",
            "P7",
            "P8",
            "B",
            "Prn Cnt",
            "Img Ver",
            "Apk Ver",
            "FPGA Ver",
            "KO(FPGA) Ver",
            "KO(GPIO) Ver",
    };

    public final static String[] DataKeys = new String[] {
            "DT0",
            "DT1",
            "DT2",
            "DT3",
            "DT4",
            "DT5",
            "DT6",
            "DT7",
            "DT8",
            "DT9",
            "DT10",
            "DT11",
            "DT12",
            "DT13",
            "DT14",
            "DT15",
            "DT16",
            "DT17",
            "DT18",
            "DT19",
            "DT20",
            "DT21",
            "DT22",
            "DT23",
            "DT24",
            "DT25",
            "DT26",
            "DT27",
            "DT28",
            "DT29",
            "DT30",
            "DT31",
            "Barcode",
            "Counter0",
            "Counter1",
            "Counter2",
            "Counter3",
            "Counter4",
            "Counter5",
            "Counter6",
            "Counter7",
            "Counter8",
            "Counter9",
    };

    public final static int[] SettingKeys = new int[]{
            R.string.str_textview_param1,
            R.string.str_textview_param2,
            R.string.str_textview_param3,
            R.string.str_textview_param4,
            R.string.str_textview_param5,
            R.string.str_textview_param6,
            R.string.str_textview_param7,
            R.string.str_textview_param8,
            R.string.str_textview_param9,
            R.string.str_textview_param10,
            R.string.str_textview_param11,
            R.string.str_textview_param12,
            R.string.str_textview_param13,
            R.string.str_textview_param14,
            R.string.str_textview_param15,
            R.string.str_textview_param16,
            R.string.str_textview_param17,
            R.string.str_textview_param18,
            R.string.str_textview_param19,
            R.string.str_textview_param20,
            R.string.str_textview_param21,
            R.string.str_textview_param22,
            R.string.str_textview_param23,
            R.string.str_textview_param24,
            R.string.str_textview_param25,
            R.string.str_textview_param26,
            R.string.str_textview_param27,
            R.string.str_textview_param28,
            R.string.str_textview_param29,
            R.string.str_textview_param30,
            R.string.str_textview_param31,
            R.string.str_textview_param32,
            R.string.str_textview_param33,
            R.string.str_textview_param34,
            R.string.str_textview_param35,
            R.string.str_textview_param36,
            R.string.str_textview_param37,
            R.string.str_textview_param38,
            R.string.str_textview_param39,
            R.string.str_textview_param40,
            R.string.str_repeat_times,
            R.string.str_textview_param42,
            R.string.str_textview_param43,
            R.string.str_textview_param44,
            R.string.str_textview_param45,
            R.string.str_textview_param46,
            R.string.str_textview_param47,
            R.string.str_textview_param48,
            R.string.str_textview_param49,
            R.string.str_textview_param50,
            R.string.str_textview_param51,
            R.string.str_textview_param52,
            R.string.str_textview_param53,
            R.string.str_textview_param54,
            R.string.str_textview_param55,
            R.string.str_textview_param56,
            R.string.str_textview_param57,
            R.string.str_textview_param58,
            R.string.str_textview_param59,
            R.string.str_textview_param60,
            R.string.str_textview_param61,
            R.string.str_textview_param62,
            R.string.str_textview_param63,
            R.string.str_textview_param64,
            R.string.str_textview_param65,
            R.string.str_textview_param66,
            R.string.str_textview_param67,
            R.string.str_textview_param68,
            R.string.str_textview_param69,
            R.string.str_textview_param70,
            R.string.str_textview_param71,
            R.string.str_textview_param72,
            R.string.str_textview_param73,
            R.string.str_textview_param74,
            R.string.str_textview_param75,
            R.string.str_textview_param76,
            R.string.str_textview_param77,
            R.string.str_textview_param78,
            R.string.str_textview_param79,
            R.string.str_textview_param80,
            R.string.str_textview_param81,
            R.string.str_textview_param82,
            R.string.str_textview_param83,
            R.string.str_textview_param84,
            R.string.str_textview_param85,
            R.string.str_textview_param86,
            R.string.str_textview_param87,
            R.string.str_textview_param88,
            R.string.str_textview_param89,
            R.string.str_textview_param90,
            R.string.str_textview_param91,
            R.string.str_textview_param92,
            R.string.str_textview_param93,
            R.string.str_textview_param94,
            R.string.str_textview_param95,
            R.string.str_textview_param96,
    };

    public final static String JSON_TAG_CURRENT_MSG = "CurMsg";
    public final static String JSON_TAG_MSG_LIST = "MsgList";
    public final static String JSON_TAG_FILESIZE = "FileSize";
    public final static String CollaborationWorkPath = Configs.CONFIG_PATH_FLASH + "/clb";
}
