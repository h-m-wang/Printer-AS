//
// Created by kevin on 2019/2/17.
//

#include <jni.h>

#ifndef _PRINTER_AS_COM_HP22MM_H
#define _PRINTER_AS_COM_HP22MM_H
#ifdef __cplusplus
extern "C" {
#endif

JNIEXPORT jstring JNICALL Java_com_ids_get_sys_info(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_hp22mm_init_ids(JNIEnv *env, jclass arg, jint idsSel);
JNIEXPORT jstring JNICALL Java_com_pd_get_sys_info(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_hp22mm_init_pd(JNIEnv *env, jclass arg, jint penArg);
JNIEXPORT jint JNICALL Java_com_ids_set_platform_info(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_pd_set_platform_info(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_ids_set_date(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_pd_set_date(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_ids_set_stall_insert_count(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_ids_get_supply_status(JNIEnv *env, jclass arg);
JNIEXPORT jstring JNICALL Java_com_ids_get_supply_status_info(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_pd_get_print_head_status(JNIEnv *env, jclass arg, jint penIndex);
JNIEXPORT jstring JNICALL Java_com_pd_get_print_head_status_info(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_pd_get_sc_status(JNIEnv *env, jclass arg, penIndex);
JNIEXPORT jstring JNICALL Java_com_pd_get_sc_status_info(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_pd_get_sc_info(JNIEnv *env, jclass arg, jint penIndex);
JNIEXPORT jstring JNICALL Java_com_pd_get_sc_info_info(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_DeletePairing(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_DoPairing(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_DoOverrides(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_Pressurize(JNIEnv *env, jclass arg, jboolean async);
JNIEXPORT jint JNICALL Java_com_SetPressurePSI(JNIEnv *env, jclass arg, jfloat psi);
JNIEXPORT jint JNICALL Java_com_checkPenStatusAndRepowerOnIfNeed(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_EnableWarming(JNIEnv *env, jclass arg, jint enable);
// H.M.Wang 2026-10-16 增加开始打印和停止打印接口，当前只设置打印中的标识，EnableWarming仍然由源路径设置
JNIEXPORT jint JNICALL Java_com_StartPrint(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_StopPrint(JNIEnv *env, jclass arg);
// End of H.M.Wang 2026-10-16 增加开始打印和停止打印接口，当前只设置打印中的标识，EnableWarming仍然由源路径设置
JNIEXPORT jint JNICALL Java_com_StartMonitor(JNIEnv *env, jclass arg);
JNIEXPORT jstring JNICALL Java_com_getPressurizedValue(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_Depressurize(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_UpdatePDFW(JNIEnv *env, jclass arg, jstring path);
JNIEXPORT jint JNICALL Java_com_UpdateFPGAFlash(JNIEnv *env, jclass arg, int type, jstring path);
JNIEXPORT jint JNICALL Java_com_UpdateIDSFW(JNIEnv *env, jclass arg, jstring path);
// H.M.Wang 2023-7-27 将startPrint函数的返回值修改为String型，返回错误的具体内容
JNIEXPORT jint JNICALL Java_com_PDPowerOn(JNIEnv *env, jclass arg, jint penIndex, jint temp);
// End of H.M.Wang 2023-7-27 将startPrint函数的返回值修改为String型，返回错误的具体内容
JNIEXPORT jint JNICALL Java_com_PDPowerOff(JNIEnv *env, jclass arg, jint penIndex);
JNIEXPORT jint JNICALL Java_com_purge(JNIEnv *env, jclass arg, jint penIndex);
JNIEXPORT jstring JNICALL Java_com_GetErrorString(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_GetRunningState(JNIEnv *env, jclass arg, jint index);
JNIEXPORT jint JNICALL Java_com_GetConsumedVol(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_GetUsableVol(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_getLocalInk(JNIEnv *env, jclass arg, jint head);
// H.M.Wang 2024-12-10 22mm本来应该使用内部的统计系统统计墨水的消耗情况，但是暂时看似乎没有动作，因此启用独自的统计系统，计数值保存在OEM_RW区域
JNIEXPORT jint JNICALL Java_com_downLocal(JNIEnv *env, jclass arg, jint head, jint count);
JNIEXPORT jstring JNICALL Java_com_DumpRegisters(JNIEnv *env, jclass arg);
// End of H.M.Wang 2024-12-10 22mm本来应该使用内部的统计系统统计墨水的消耗情况，但是暂时看似乎没有动作，因此启用独自的统计系统，计数值保存在OEM_RW区域
JNIEXPORT jstring JNICALL Java_com_SpiTest(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_MCU2FIFO(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_FIFO2DDR(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_DDR2FIFO(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_FIFO2MCU(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_enableLogOutput(JNIEnv *env, jclass arg, jint output);
JNIEXPORT jint JNICALL Java_com_test100msInterval(JNIEnv *env, jclass arg, jint start);
JNIEXPORT jintArray JNICALL Java_com_getErrorCounts(JNIEnv *env, jclass arg);
JNIEXPORT jfloatArray JNICALL Java_com_GetUsedInkVolume(JNIEnv *env, jclass arg);
// H.M.Wang 2026-6-30 增加L2-L5的编程功能
JNIEXPORT jstring JNICALL Java_com_ReadPDProgramingFields(JNIEnv *env, jclass arg);
JNIEXPORT jstring JNICALL Java_com_ReadIDSProgramingFields(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_WritePDProgramingFields(JNIEnv *env, jclass arg, jint l2, jint l3, jint l4, jint l5, jint rev);
JNIEXPORT jint JNICALL Java_com_WriteIDSProgramingFields(JNIEnv *env, jclass arg, jint l2, jint l3, jint l4, jint l5, jint rev, jint density, jint usable_ink_weight);
JNIEXPORT jint JNICALL Java_com_LockPDProgramingFields(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_LockIDSProgramingFields(JNIEnv *env, jclass arg);
// End of H.M.Wang 2026-6-30 增加L2-L5的编程功能
JNIEXPORT jint JNICALL Java_com_ReInit(JNIEnv *env, jclass arg);
JNIEXPORT jint JNICALL Java_com_Standby(JNIEnv *env, jclass arg);

#ifdef __cplusplus
}
#endif
#endif //_PRINTER_AS_COM_HP22MM_H
