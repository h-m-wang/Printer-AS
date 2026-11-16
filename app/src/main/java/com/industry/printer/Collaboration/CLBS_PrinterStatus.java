package com.industry.printer.Collaboration;

public class CLBS_PrinterStatus {
    public static String RunningStatus = "Standby";     // Standby, Printing, Purging, Cleaning
    public static String[] PenStatus = new String[] {
        "", "", "", "", "", "", "", ""
    };
    public static String BagStatus = "";
    public static String PrintedCount = "";
    public static String ImgVersion = "";
    public static String ApkVersion = "";
    public static String FPGAVersion = "";
    public static String KO_FPGA_Version = "";
    public static String KO_GPIO_Version = "";
}
