/*
 * Confidential computer software. Valid license from HP required for possession, use or copying.  Consistent with FAR 12.211 and 12.212, Commercial Computer Software, Computer Software Documentation, and Technical Data for Commercial Items are licensed to the U.S. Government under vendor's standard commercial license.
 *
 * THE LICENSED SOFTWARE IS PROVIDED "AS IS" WITHOUT WARRANTY OF ANY DESCRIPTION.  HP SPECIFICALLY DISCLAIMS ANY IMPLIED WARRANTY OF MERCHANTABILITY OR FITNESS FOR A PARTICULAR PURPOSE.  YOU ASSUME THE ENTIRE RISK RELATING TO THE USE OR PERFORMANCE OF THE LICENSED SOFTWARE.
 *
 * HP Company Confidential
 * © Copyright 2019 HP Development Company, L.P.
 * Made in U.S.A.
 */


#include <stdio.h>

//#include <linux/i2c.h>
//#include <linux/i2c-dev.h>
//#include <unistd.h>
#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <sys/stat.h>
#include <pthread.h>

#include "hp22mm.h"
#include "common.h"
#include "ids.h"
#include "oem_lib.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define VERSION_CODE                            "1.0.259"

// 1.0.259 2026-12-5
// 取消ReInitializing表示改为MonitorStandby，在黑屏的时候就设置上该表示，让守护线程空转。待试图点亮的时候，调用reInit函数，执行重新初始化的流程
// 1.0.258 2026-12-5
// ids.c中增加一个is_initialized，防止重新初始化的时候被再次初始化
// 1.0.257 2026-12-4
// 取消1.0.256的修改。修改加压的逻辑，只要调用就加压，不再判断是否处于已泄压状态
// 1.0.256 2026-12-4
// 取消1.0.255增加的log输出，在uart超时的时候读一次PE4，输出结果到log
// 1.0.255 2026-12-4
// 增加pd_pairing函数的log输出
// 1.0.254 2026-12-3
// 再次打开Uart切换PE4的log输出
// 1.0.253 2026-12-2
// 增加一个ReInitializing标识，用来标识是否处于重新初始化阶段，处于该阶段时，守护线程空转，不对ids和pd进行访问
// 1.0.252 2026-11-30
// 再次关闭Uart切换PE4的log输出
// 1.0.251 2026-11-30
// 增加一个关机命令，用来将所有初始化状态清空，然后重新初始化
// 1.0.250 2026-11-30
// 再次打开Uart切换PE4的log输出，看看是否又是切换PE4无效
// 1.0.249 2026-11-29
// 1. 暂时取消在 ids_get_supply_status_info 函数时对于ResetMCU的调用
// 2. 修改ids_get_supply_status_info的返回信息，由原来节选部分内容修改为返回全部数据（包括SupplyID，SupplyInfo及SupplyStatus）的数据，即可以显示在测试页面，也可以输出到hp22mmerrlog文件中
// 3. 修改pd_sc_get_info_info及pd_sc_get_status_info函数的返回信息，原则同上条
// 1.0.248 2026-11-27
// 将1.0.247的操作移植 ids_get_supply_status_info 函数，这样只有测试页面才能够调起
// 1.0.247 2026-11-27
// 取消1.0.246的修改，临时增加在ids_get_supply_status调用时，做一次ResetMCU，并且重新设置串口连接
// 1.0.246 2026-11-26
// 放开UART切换PE4的log输出
// 1.0.245 2026-11-26
// 在monitorThread中，输出ids_get_supply_status函数读取的ids的状态值，以备后续查验
// 1.0.244 2026-11-25
// 取消 1.0.243 的修改
// 1.0.243 2026-11-25
// 取消1.0.239-1.0.242的尝试性修改，改为在GPIOInit函数中，先执行一次ResetMCU
// 1.0.242 2026-11-25
// 去掉 ResetMCU，只留GPIOInit
// 1.0.241 2026-11-25
// 伴随着执行ResetMCU，在执行一个GPIOInit，看看是否还出现超时
// 1.0.240 2026-11-25
// 取消1.0.239，改为在守护线程的气压维护流程中，执行ResetMCU（每隔2s）
// 1.0.239 2026-11-25
// 在IDS_Init初始化完成后，执行3次ResetMCU，每次之间间隔5秒，然后继续后续处理
// 1.0.238 2026-11-20
// 取消1.0.236和1.0.237的修改，恢复到1.0.235的内容
// 1.0.237 2026-11-20
// 放开ResetMCU的出入口log输出
// 1.0.236 2026-11-20
// 临时在开始打印时，调用一下ResetMCU，看看能否重新上电
// 1.0.235 2026-11-17
// 暂时输出 ADCGetPressurePSI 的读值和标准值的对比
// 1.0.234 2026-11-17
// 暂时放开ADCGetPressurePSI函数的出入口log输出，确认检测到的情况
// 1.0.233 2026-11-3
// 修改保存和读取锁值备份保存的功能
// 1.0.232 2026-11-3
// 1. 增加IDS和PD的锁值备份保存功能。IDS在写RW1的同时，写入RW2，RW2的低位三个字节为锁值数值，到位字节为低位三字节的异或。PD写入RW1的同时写入LOCKABLE_1（RW2已经被Purge标识占用），写入内容的组织方法与ids同
// 2. 取消monitorThread中非打印状态不守护的操作，改为全时守护，但非打印状态下，不对POWER_OFF及PRESENT状态做重新上电处理
// 1.0.231 2026-10-29
// 在downLocal函数中，借用特殊参数，count=-1时，恢复打印头的锁值到80%；count=-2时，恢复打印头的锁值到90%
// 1.0.230 2026-9-21
// 增加startPrint和stopPrint接口，用来设置打印中标识，目的是在守护线程中，只有在打印状态下维护打印头的状态，非打印状态时不维护
// 1.0.229 2026-9-21
// 临时在ids_service模块的ids_service_get_sys_info函数中，输出一个log
// LOGD("decode_ptr = %d, data_size = %d (need size 15 bytes)", frame.decode_ptr, frame.data_size);
// 因为这个函数经常会出现DataOverflow的错误
// 1.0.228 2026-9-21
// 在PDPowerOn处理时，根据当前的墨量残值，设置不同的循环override，具体依据如下：
// 锁值                Recirc
// 100                 4(0%)
// 95                   5(10%)
// 85                   6(25%)
// 75                   7(50%)
// 65                   8(75%)
// 50                   9(100%)
// 40                   10(125%)
// 25                   11(150%)
// 15                   12(175%)
// 5                     13(200%)
// 1.0.227 2026-9-21
// 修改编程读寄存器返回字串的方法，每行之间用分号，不用回车，避免一个画面显示不下
// 1.0.226 2026-9-16
// 守护线程中，对于ids的操作，不成功的几个地方会执行continue，跳过后面的处理，这个可能会导致pd与ids的握手不被执行，需要取消
// 1.0.225 2026-9-15
// 在Java_com_WriteIDSProgramingFields中，复制hp的其它参数写入相应位置
// 1.0.224 2026-9-10
// 在Java_com_WriteIDSProgramingFields中，增加写入density和usable_ink_weight参数
// 1.0.223 2026-9-9
// 取消1.9.221和1.0.222的修改，恢复到1.0.220的内容
// 1.0.222 2026-9-9
// 在pdPowerOn函数中，修改
// pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 13); // 200%
// 1.0.221 2026-9-9
// 在pdPowerOn函数中，修改
// pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 4); // 0%
// 1.0.220 2026-9-2
// 在守护线程中，取消读温度的操作
// 1.0.219 2026-8-11
// 将RunningState打印头在monitorThread的开始处设置为STATE_VALID，否则，由于增加了超时时PD重新上电的逻辑，之前的STATE_INVALID需要等到IDS加压完成才能够被更新
// 1.0.218 2026-8-10
// 当Uart发生超时的时候，借用getErrorString，向apk返回“UART_ERROR_TIMEOUT”字串，通知apk发生超时
// 1.0.217 2026-7-15
// monitorThread当中检测气压值的地方，修改为0.5个气压，否则会经常报警
// 1.0.216 2026-7-15
// service.c中的PAIRING_RESPONSE_TIMEOUT，5000 -> 10000
// 1.0.215 2026-7-11
// 取消1.0.214的超时时重复尝试1000次的功能，恢复原来的样式 相当于，恢复到1.0.211
// 1.0.214 2026-7-11
// 1.0.213最多尝试1000次
// 1.0.213 2026-7-11
// 取消1.0.212，在service.c的service_execute函数中，增加超时后，再次下发命令的尝试，最多尝试3次
// 1.0.212 2026-7-11
// 临时版本，当发生TIMEOUT时，循环等待，一直到TIMEOUT消失，不设重新尝试次数
// 1.0.211 2026-7-10
// 在uart.c的uart_recv函数中，增加出现超时错误时，重复尝试3次的功能
// 在uart.c的uart_select_mux函数中，如果切换PE4不成功，尝试3次，每次尝试切换后等待10ms
// 1.0.210 2026-6-30
// 增加L2-L5的编程功能
// 1.0.209 2026-6-26
// 正常使用版本，getUsedInkVolume中不在执行写IDS和PD的L2-L5的操作
// 1.0.208 2026-6-26
// 借用 getUsedInkVolume 来写IDS和PD的L2-L5信息，不同信息IDS-L2=9
// 1.0.207 2026-6-26
// 借用 getUsedInkVolume 来写IDS和PD的L2-L5信息，相同信息（10, 1, 12, 13, 14）
// 1.0.206 2026-6-5
// 修改函数 Java_com_UpdatePDFW, Java_com_UpdateFPGAFlash, Java_com_UpdateIDSFW 的接口，将待升级文件的指定由这里固定目录+文件名修改为由apk指定
// 1.0.205 2026-5-26
// 将墨量最大值由固定数值修改为由apk设置
// 1.0.204 2026-5-22
// 增加一个记录累计墨水消耗量的数值
// 1.0.203 2026-5-12
// 恢复2025-11-4 - 11-13期间注释掉的代码段，记录ids的墨水使用情况
// 1.0.202 2026-3-24
// 丰富整理错误返回信息
// 1.0.201 2026-3-23
// 恢复mutex功能
// 1.0.200 2026-3-23
// RunningState增加初始化为VALID，否则会出现开机加压后首次读取为INVALID而触发报警
// 1.0.199 2026-3-21
// 重新整理1.0.195之后的版本，取消mutex，保留1.0.197和1.0.198的修改
// 1.0.198 2026-3-20
// 在monitorThread函数中，处于Air_Pump_State == AIR_STATE_PUMPING 及Air_Pump_State == AIR_STATE_LAUNCH_PUMP 状态时，不执行后续的ids及pd的处理，一面出现uart访问中的ids与pd的竞争
// 1.0.197 2026-3-20
// (1) 在monitorThread函数中，区分处理print_head_status.print_head_state == PH_STATE_POWERED_OFF 和 PH_STATE_PRESENT，当 PH_STATE_PRESENT时，先power_off一下再power_on
// (2) 在monitorThread函数中，当print_head_status.print_head_state == PH_STATE_POWERED_OFF 时，返回PS1(i)错误；PH_STATE_PRESENT时返回PS2(i)错误
// (3) 在monitorThread函数中，当握手协议出现错误时，分别返回HS1(i)错误和HS2(i)错误
// 1.0.196 2026-3-5
// 恢复mutex功能，并且添加到必要的地方
// 1.0.195 2026-3-3
// 放开enable和disablewarming的管理；并且放开get_temperature_override功能
// 1.0.194 2026-3-3
// 在monitorThread中主动disable_warming
// 1.0.193 2026-3-3
// 再回到平铺的流程，在循环中好像确实不行
// 1.0.192 2026-3-3
// 恢复两个头在循环中操作，但是保持 pd_get_temperature 在每个循环处理的最后处理，以免影响后续处理
// 暂时取消加热和关闭加热
// 1.0.191 2026-3-3
// 将 pd_get_temperature 挪到交互操作的后面，避免这个函数带来的影响
// 1.0.190 2026-3-3
// 暂时取消第二轮的 pd_get_temperature，看看后续的pd与ids的交互是否还受影响
// 1.0.189 2026-3-2
// 将monitorThread函数中受pd_get_temperature函数影响的循环执行方式修改为平铺两次代码的方式，以避免上述影响循环变量的问题
// 1.0.188 2026-3-2
// monitorThread函数中，取消 pd_get_temperature_override和pd_get_recirc_override的调用，开放读取温度的pd_get_temperature函数，但是只读头1的温度，因为读头2的温度会影响循环变量，原因不明
// 1.0.187 2026-2-26
// 增加压力PSI的设置功能
// 1.0.186 2026-2-6
// 测试升级用版本，没有功能修改
// 1.0.185 2026-2-5
// 增加在monitorThread中缩小读取状态的时间间隔（到0.1秒），并且启动或者停止该测试实验的功能
// 1.0.184 2026-2-5
// ERR_STRING1在不发生错误的时候也记录(0)，否则前次错误会被累计
// 1.0.183 2026-2-3
// 修改ERR_STRING1的返回内容，只保留 print_head_status.print_head_error 的错误号
// 1.0.182 2026-2-3
// 恢复为正式版，带重新上电
// 1.0.181 2026-2-2
// pd_get_print_head_status发生错误时，同时返回错误号
// 1.0.180 2026-1-31
// 临时增加一个ERR_STRING1，用来保存monitorThread函数中获取的 pd_get_print_head_status的错误信息，否则ERR_STRING会在下一条函数成功后被清空，导致报错信息不会被送回
// 1.0.179 2026-1-31
// 在monitorThread函数中，读取 pd_get_print_head_status后，即使函数返回的是PD_OK，也要检查一下print_head_status.print_head_state和print_head_status.print_head_error，并且在必要时返回错误信息
// 1.0.178 2026-1-31
// 再次暂时禁止重新上电
// 1.0.177 2026-1-29
// 恢复monitorThread函数中，当失败时尝试重新上电
// 1.0.176 2026-1-21
// 根据22mm_SS_SW_01_02版本中的修改内容，升级print_head_driver.c和extension.h中的相应内容
// 1.0.175 2026-1-13
// 增加对于108类型的升级Flash的函数pd_fpga_fw_reflash_108，和与之对应的调用逻辑
// 1.0.174 2025-12-04
// 取消 1.0.173 的临时修改
// 1.0.173 2025-12-03
// 临时打开 1.0.169 关闭的pd_get_temperature调用
// 1.0.172 2025-12-03
// 暂时取消守护线程中，发生错误，状态为OFF或者单纯的PRESENT时主动尝试上电
// 1.0.171 2025-10-22
// MAX_BAG_INK_VOLUME_MAXIMUM修改为 49600 (15500 * 4)的80%
// 1.0.170 2025-9-8
// 在pdPowerOn函数中，追加
// pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 9);
// 设置为+100%
// 在monitorThread类中，通过pd_get_recirc_override函数读取确认
// 1.0.169 2025-9-4
// 暂时取消pd_get_temperature调用，会影响到循环变量i，从1变为0，只要调用底层的service_get_actual_temp就会出现这个问题，原因不明。可能是hp的库中对内存的操作影响的
// 1.0.168 2025-9-3
// 1.0.167 2025-9-3
// 在monitorThread中，由于最初只考虑的是一个头，当有两个头的时候，第二个头永远不会被执行握手，导致60s后第二头断电，由
// int nonsecure_sec = 0;
// int secure_sec = 0;
// 修改为
// int nonsecure_sec[] = {0, 0};
// int secure_sec[] = {0, 0};
// 1.0.166 2025-7-11
// 在IDS_Init函数中，开启ADC的压力监测模式工作
// 1.0.165 2025-7-11
// 1.0.164 2025-7-11
// 1. 修改 SUPPLY_PRESSURE 值由 6 改为 4
// 2. 取消压力是否合格的判定标准使用
//     if (IDS_GPIO_ReadBit(sIdsIdx, GPIO_I_AIR_PRESS_LOW)) {
// 改为使用
//     if(ADCGetPressurePSI(sIdsIdx) < PRESSURE_OK_LINE) {
// 1.0.163 2025-6-11
// 修改为log可设置为输出和不输出
// 1.0.162 2025-5-27
// ids.c中的i2c设备，A20是i2c-1，A133应该是i2c-2
// 1.0.161 2025-5-27
// 修改uart.c的bug，在uart_recv函数中，设置timeout值的时候，tv_usec不能大于1秒(1000000)，原来的判断在等于1秒的时候会出现这种情况
// 1.0.160 2025-5-27
// 查找uart.c中select发挥22号错误的原因
// 1.0.159 2025-5-27
// 1.0.158 2025-5-27
// uart.c增加一些log输出
// 1.0.157 2025-5-27
// 修改uart.c打开串口的逻辑，因为A20是ttyS3，但是A133是ttyS7，所以不能只考虑A20了，需要考虑A133
// 1.0.156 2025-5-26
// pd_set_temperature_override改在上电之前设置
// 1.0.155 2025-5-23
// 取消 monitorThread 中 pd_set_recirc_override 的调用
// 1.0.154 2025-5-23
// 增加max_freq, recovery_time, between_pages_time值的输出
// 1.0.153 2025-5-22
// 在 monitorThread 中增加 pd_set_recirc_override调用，设为recovery，200%
// 1.0.152 2025-5-22
// 取消 monitorThread 中的 pd_set_temperature_override 调用
// 1.0.151 2025-5-22
// 在monitorThread函数中追加pd_set_over_energy_override的地方，换成pd_set_temperature_override，设置35度，看看能否执行成功
// 1.0.150 2025-5-20
// 在monitorThread函数中追加pd_set_over_energy_override
// 1.0.149 2025-5-20
// 暂时关闭所有set_temperature_override
// 1.0.148 2025-5-20
// 在monitorThread中，追加一个 pd_set_temperature_override 调用，以确认该调用是否每次都会被拒绝执行
// 1.0.147 2025-5-20
// 在monitorThread中，追加一个 pd_get_temperature_override 调用，以确认设置的目标温度
// 1.0.146 2025-2-24
// 大幅修改分头的有效性管理，具体内容包括：
// 1. 增加一个分别保存头有效性的数据变量
//      int RunningState[3];             // [0]: IDS状态； [1]: PEN0状态； [2]: PEN1状态
//    当相应的打印头出现错误时，标记相应的状态为false
// 2. 增加一个上传接口，getRunningState共apk调用取得相应状态
// 3. 修改PenArg参数的传入机制，由initPd函数传入，作为一个全局变量保存，取消分别由DoPairing，DoOverrid和StartMonitor函数传入
// 4. 增加一个StopMonitor接口，用来停止守护线程，这个实际上可以用来实现apk在不重新开机的情况下重新初始化，但单枪并未支持，更换打印头的配置必须重新启动
// 1.0.145 2025-2-20
// 给几处调用pd_sc_read_oem_field的函数入口增加了log输出，确认导致pd_sc_read_oem_field执行时发生14号错误的原因是什么
// 1.0.144 2025-2-19
// 为getLocalInk和downLocal函数追加head参数，当head==0时，代表ids，当head>=1时，代表pen0,...
// 1.0.143 2025-2-18
// 注释掉ids.c中的注释，已经service.c中有关UART的注释，以减少log输出量。修改守护线程的休眠时间
// #define POLL_SEC 1 -> 2
// #define INK_POLL_SEC 2 -> 4

// 1.0.142 2025-2-10
// 增加一个是否加热的控制属性(EnableWarming)和控制函数
// 1.0.141 2025-2-7
// 暂时修改PowerOn函数，增加一个设定温度的参数
// 1.0.140 2025-1-17
// Java_com_purge修改为，根据PD的SC中系统保存的purge状态和OEM保存的purge状态，当两者有一个为1时，判定为做过purge，不再purge，并且写入OEM区1。当两个Slot都purge过时，不再执行purge返回错误。
// 执行purge后，无论pd_start_purging函数返回成功还是失败，均按着成功处理，写入OEM，并且返回成功
// 1.0.139 2025-1-17
// 修改Java_com_purge的清洗方法，改为两个slot同时清洗
// 1.0.138 2025-1-16
// 修改purge_complete_mark_oem的定义，原来错误的定义为bool了，因该是uint32_t型(因为是保存在PD_SC_OEM_RW_FIELD_1中）
// 1.0.137 2025-1-16
// 整理Java_com_purge代码，原来的判断成否是看pd_check_ph，这个里面因为要再次执行pd_get_print_head_status，所以当pd_start_purging返回失败的时候，可能反应的结果是pd_get_print_head_status的结果，这个结果可能显示没有问题
// 1.0.136 2025-1-16
// 取消1.0.134增加的mutex
// 1.0.135 2025-1-16
// 给monitorThread传递的参数，改为通过内部static变量传递，因为使用pthread_create函数传递的参数有时候是错的，原因不明（现在这个方式是否可行也得确认）
// 1.0.134 2025-1-16
// 在守护线程和purge操作之间使用mutex进行排斥，以后可能其它的临界处理也需要这么做
// 1.0.133 2025-1-15
// 修改PDSmartCardStatus数据结构，增加一个purge_complete_mark_oem数据项，用来反应写在PD的SC卡的OEM区中的purge的执行状态。同时，在hp22mm.c的purge函数中，增加写purge状态到OEM区的功能，在pd_sc_get_status中增加从OEM区读这个状态，并且返回给测试页面的功能
// 1.0.132 2025-1-15
// 取消规避ERROR_DEVICE_SEEN_BEFORE错误，恢复原样。同时对DoPairing和DoOverrides函数进行修改，使之支持多个头
// 1.0.131 2025-1-14
// 在DoPairing函数中，暂时规避ERROR_DEVICE_SEEN_BEFORE错误
// 1.0.130 2025-1-13
// 取消固定一个打印头(sPenIdx)，改为可灵活使用两个打印头
// 1.0.129 2025-1-11
// 在守护线程中追加pd_enable_warming，尝试持续加热
// 1.0.128 2025-1-2
// 1.0.127的修改，改为8(6%)
// 1.0.127 2025-1-2
// pd_set_voltage_override设10（10%）临时改在PowerOn函数中
// 1.0.126 2024-12-31
// monitorThread中pd_get_print_head_status返回状态2时，函数本身并不返回错误。因此不能导致尝试重启。修改为忽略函数返回值，只要状态是2（或者1）都尝试上电
// 1.0.125 2024-12-31
// 临时取消pd_disable_warming功能
// 1.0.124 2024-12-31
// 临时在守护线程中添加读取打印头温度的功能（pd_get_temperature）。并且暂时取消1.0.122和1.0.123版本增加的电压调整的尝试
// 1.0.123 2024-12-27
// pd_set_voltage_override设10（10%）
// 1.0.122 2024-12-27
// 初始化之后，设置pd_set_voltage_override，暂时为8（+6%），在MonitorThread中读取确认
// 1.0.121 2024-12-20
// 在上电之前先检查温度是否到位，否则等待，最多5秒
// 1.0.120 2024-12-18
// monitorThread中暂时取消pd_set_temperature_override，可能引起14号错误。pd_power_on成功后也取消该函数
// 1.0.119 2024-12-18
// Java_com_pd_get_print_head_status函数中，如果state和error返回错误，但是函数本身没有发挥错误，也给ERR_STRING设置错误信息
// 1.0.118 2024-12-11
// 墨水最大值的定位原则：由于根据实验，4列同时打印，打印200次的时候，使用了全部775ml中的10ml，因此，最大值设置为15500会与实际情况同步。同时考虑到可能会有1列单独，2列，3列打印的情况，因此将最大值按1列打印为标准设置，乘以4（即15500*4）
// 当列数大于1时，一次减记要交列数份的值，因此修改downLocal的参数
// 1.0.117 2024-12-10
// 内部锁值最大值设为15500，这样会与全部墨量为775克的进度（实测内部打印计数为200时，消耗10g墨水）同步
// 1.0.116 2024-12-10
// 22mm本来应该使用内部的统计系统统计墨水的消耗情况，但是暂时看似乎没有动作，因此启用独自的统计系统，计数值保存在OEM_RW区域
// 1.0.115 2024-12-06
// 在1.0.114的基础上，增加pd_disable_warming，并且将这两个调用同时放在守护线程中调用
// 1.0.114 2024-12-06
// 取消1.0.108之后进行的左右尝试，改为在上电（pd_power_on）成功后强制关闭加热功能（pd_set_temperature_override, 暂时不用pd_disable_warming）
// 1.0.113 2024-11-16
// 1.0.112增加的enable_warming前再加上set_temperature_override函数
// 1.0.112 2024-11-15
// 取消1.0.111的修改，不再设目标温度，取消pd_calibrate_pulsewidth，在守护线程中增加enable_warming和测温函数
// 1.0.111 2024-11-15
// 取消1.0.109的修改，添加在power_on时设置目标温度为55度
// 1.0.110 2024-11-15
// 取消守护线程中get_print_head_status返回15号错误后的尝试power_on
// 1.0.109 2024-11-15
// 取消测温函数，power_on时调用pd_calibrate_pulsewidth
// 1.0.108 2024-11-15
// 在守护线程中，增加测温函数
// 1.0.107 2024-11-14
// 先判断SlotA和B哪个没清洗，没清洗的清洗
// 1.0.106 2024-11-14
// 清洗B两次，清洗A两次
// 1.0.105 2024-11-14
// 仅清洗B
// 1.0.104 2024-11-14
// 清洗A两次，清洗B两次
// 1.0.103 2024-11-14
// 先清洗B，再清洗A
// 1.0.102 2024-11-14
// 仅清洗A
// 1.0.101 2024-11-14
// 再次暂时不清洗SlotA
// 1.0.100 2024-11-14
// 修改PD的purge功能，取消清洗时停止守护线程的做法
// 1.0.099 2024-11-13
// 增加PD的purge功能
// 1.0.098 2024-11-12
// 再临时取消_pd_fpga_setreset( instance, 1);
// 1.0.097 2024-11-12
// 临时取消_pd_fpgaflash_writeprotect
// 1.0.096 2024-11-12
// 修改FPGA.s19升级前的初始化流程
// 1.0.095 2024-11-12
// 修改守护线程bug
// 1.0.094 2024-11-11
// 升级IDS，PD和FPGA固件时，使守护线程避让
// 1.0.093 2024-11-11
// 1.0.092 2024-11-10
// 大幅修改22MM的PD_Power_On, PD_Power_Off, void CmdDepressurize和CmdPressurize()的操作方法，并且大幅修改了设备状态的管理
// 1.0.091 2024-11-9
// 取消1.0.090的修改。将SECURE_INK_POLL_SEC恢复为20，取消对INK_POLL_SEC及SECURE_INK_POLL_SEC的检查，即，每秒都全部执行一遍
// 1.0.090 2024-11-9
// 取消1.0.088的修改。将SECURE_INK_POLL_SEC暂时修改为2，增加PD与IDS交换数据的频率
// 1.0.089 2024-11-7
// _print_thread当中读ids_get_supply_status后，输出supply_status.consumed_volume, supply_info.usable_vol的log，以便确认
// 1.0.088 2024-11-7
// 修改当 守护线程执行pd_get_print_head_status出现超时的时候，尝试另外一个pd的操作和另外一个ids的操作。并且uart中的切换PE4的函数增加一个读取PE4，已确认切换结果的操作
// 1.0.087 2024-11-6
// 取消pd_get_print_head_status函数中的严格判断，原设计仅为开机初始化使用，正常运行时调用会导致报错（其实是正确）
// 1.0.086 2024-10-28
// _print_thread中放开ids_get_supply_status函数的调用，否则可能会不能实时更新状态数据，尤其是supply_status的consumed_volume不被更新
// 1.0.085 2024-10-9
// 修改bug，GetAndProcessInkUse函数中，当执行失败时，使用的exit函数没有更改为return，导致发生失败时进程整体退出，貌似apk崩溃
// 1.0.084 2024-9-28
// 修改了_print_thread打印头监视线程，尽量贴近例子程序的实现方法
// 1.0.083 2024-9-26
// 1. apk方面，将原来开始打印时执行pd_power_on，开启打印监视线程，改为初始化时执行。并且，停止打印时也不再pd_power_off，也不关闭打印监视线程
// 2. 生成监视打印线程时检查线程是否存在，如果存在就不再生成，主要是为了防止多次初始化时会生成多个线程
// 3. 将原来的_startPrint和_stopPrint函数改名为pdPowerOn和pdPowerOff
// 1.0.082 2024-7-25
// 升级到新代码Demo_05_03.
// 1. New code to set SPI quad-enable bit (NOTE: FOR MACRONIX SPI FLASH ONLY!!)
//    Set the Quad SPI enable bit in the status read from status register
// 2. 增加pd_enable_warming和pd_disable_warming接口及其它相关辅助代码（但是这个API似乎还没有被真正使用）
//    service.c, service.h, print_head_driver_ifc.h, extension.h etc
// 1.0.081 2024-7-8
// 追加一个接口函数getErrString（内部：Java_com_GetErrorString），用来向apk返回开始、停止打印时发生的错误
// 1.0.080 2024-6-7
// 单纯版本更新
// 1.0.079 2024-6-5
// res.res_size返回0时修改为返回错误，原来HP代码未作处理
// 1.0.078 2024-6-4
// 修改了一些log输出语句
// 1.0.077 2024-6-1
// print_head_driver.c 中的 #define FPGA_FLASH_SIZE (2 * 1024 *1024)修改为#define FPGA_FLASH_SIZE (3 * 1024 *1024)
// 1.0.076 2024-4-8
//    1. 在_print_thread函数中，增加定期读取supplay的status
//       ids_get_supply_status(IDS_INSTANCE, sIdsIdx, &supply_status);
//    2. 增肌两个接口函数Java_com_GetConsumedVol(JNIEnv *env, jclass arg) 和 Java_com_GetUsableVol(JNIEnv *env, jclass arg) {
//       用来读取IDS的墨水总量和墨水消费量

// 1.0.075 2024-4-3
//    加压超时改为两分钟（PRESSURIZE_SEC=120）
// 1.0.074 2024-4-3
//    修改PDPowerOn和PDPowerOff函数名，改为StartPrint和StopPrint，对应于apk的函数名为_startPrint和_stopPrint
// 1.0.073 2024-3-28
//    追加打印守护进程，内容为定时（20秒）GetAndProcessInkUse
// 1.0.072 2024-3-22
//    SPI的访问转移到img的内核层，原来通过应用层spidev的访问取消，临时的修改，还没有全部完成
// 1.0.071 2024-3-17
//    修改SPIMessage函数的数据区，从原来的每个字节一个数据结构修改为所有数据使用一个数据结构，这样可以节省为每个字节准备数据结构的时间，也可以节约对内存的使用
// 1.0.070 2024-3-15
//    增加
//        {"readRegisters",	    "()[I",	    (void *)Java_com_ReadRegisters},
//        {"writeSettings",	    "([I)I",	    (void *)Java_com_WriteSettins},
//        {"writeImage",	    "(III[B)I",	    (void *)Java_com_WriteImage},
//        {"start",	    "([I)I",	    (void *)Java_com_LaunchPrint},
//    以实现从apk的自动控制打印
// 1.0.069 2024-3-8
//    修改几个参数的值
// 1.0.068 2024-1-31
//    1.删除以前写入FPGA的Flash的部分代码，因为这部分代码已经移到img里面实现了，这里不需要了，apk已经很久之前去掉了该连接
//    2.放开startPrint中读取正式的image.bin的代码
// 1.0.067 2024-1-30 追加一个SpiTest

int sIdsIdx = 1;
// H.M.Wang 2025-1-13 取消固定一个打印头，改为可灵活使用两个打印头
//int sPenIdx = 0;
// End of H.M.Wang 2025-1-13 取消固定一个打印头，改为可灵活使用两个打印头

static pthread_mutex_t mutex;
// H.M.Wang 2025-6-11 修改为log可设置为输出和不输出
char gOutputLog = 1;
// End of H.M.Wang 2025-6-11 修改为log可设置为输出和不输出

// H.M.Wang 2026-10-16 增加一个打印中的标识，在打印开始后才上电，并且在守护线程中维护打印头状态，非打印状态下，打印头不上电
static volatile int sPrinting = 0;
// End of H.M.Wang 2026-10-16 增加一个打印中的标识，在打印开始后才上电，并且在守护线程中维护打印头状态，非打印状态下，打印头不上电

void CmdDepressurize();
int CmdPressurize(jboolean async);

/***********************************************************
 *  Customization
 *f
 *  Settings for basic customization.
 ***********************************************************/
//#define I2C_DEVICE "/dev/i2c-1"

void IDSCallback(int ids, int level, const char *message) {
    switch (level) {
        case 1:
            LOGE(">>> IDS %d WARNING: %s\n", ids, message);
            break;
        case 2:
            LOGE(">>> IDS %d ERROR: %s\n", ids, message);
            break;
        default:
            LOGE(">>> IDS %d: %s\n", ids, message);
    }
}

extern char ERR_STRING[];
char ERR_STRING1[1024];
int gPrintHeadErrorCount[PRINTHEAD_TARGETTEMP_NOTREACHED_ERROR+1];      // 为print_head_error增加一个计数器，记录错误次数
int gPollRate;      // 调整monitorThread中循环读取状态的间隔时间

static pthread_t sMonitorThread = (pthread_t)NULL;
typedef enum {
    PD_POWER_STATE_OFF           =  0,
    PD_POWER_STATE_ON            =  1
} PD_Power_State_t;

typedef enum {
    AIR_STATE_PUMP_OFF           =  0,
    AIR_STATE_LAUNCH_PUMP        =  1,
    AIR_STATE_PUMPING            =  2,
    AIR_STATE_PUMPED             =  3
} Air_Pump_State_t;

static PD_Power_State_t PD_Power_State = PD_POWER_STATE_OFF;
static Air_Pump_State_t Air_Pump_State = AIR_STATE_PUMP_OFF;
static bool CancelMonitor = true;
// H.M.Wang 2026-12-2 增加一个表示，当设备重新初始化的时候，避免守护线程继续访问MCU
static volatile bool MonitorStandby = false;
// End of H.M.Wang 2026-12-2 增加一个表示，当设备重新初始化的时候，避免守护线程继续访问MCU
// POLL_SEC - how often the background thread runs
#define POLL_SEC 2
// INK_POLL_SEC - when pen is On, ink is polled at this frequency for PILS use
#define INK_POLL_SEC 4
// SECURE_INK_POLL_SEC - secure ink is polled at this frequency (must be < 60 seconds)
#define SECURE_INK_POLL_SEC 20

// H.M.Wang 2026-2-26 取消压力的固定值，改为apk可以设置，设置值的范围为0-6.0
//#define SUPPLY_PRESSURE 4.0
//#define PRESSURE_OK_LINE 3.0
static volatile float SUPPLY_PRESSURE = 4.0;
static volatile float PRESSURE_OK_LINE = 3.0;
// End of H.M.Wang 2026-2-26 取消压力的固定值，改为apk可以设置，设置值的范围为0-6.0
#define PRESSURIZE_SEC 120  // 两分钟

#define LED_R 0
#define LED_Y 1
#define LED_G 2
#define LED_OFF 0
#define LED_ON 1
#define LED_BLINK 2

static SupplyStatus_t supply_status;
static SupplyInfo_t supply_info;
static PrintHeadStatus print_head_status;
static PDSmartCardInfo_t pd_sc_info;
static PDSmartCardStatus pd_sc_status;
static volatile int PenArg;             // 装载打印头的状态。=1:仅装载Pen0， =2:仅装载Pen1， =3:两个均装载
#define PEN0_INSTALLED 1
#define PEN1_INSTALLED 2
#define BOTH_PEN_INSTALLED 3
// H.M.Wang 2025-2-23 增加分别管理个Pen和IDS错误状态的功能
#define IDS_STATE      0
#define PEN0_STATE     1
#define PEN1_STATE     2
#define STATE_VALID    1
#define STATE_INVALID  0
int RunningState[3] = {STATE_VALID,STATE_VALID,STATE_VALID};             // [0]: IDS状态； [1]: PEN0状态； [2]: PEN1状态
// End of H.M.Wang 2025-2-23
static volatile int EnableWarming = 1;

// H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置
// #define MAX_BAG_INK_VOLUME_MAXIMUM              49600       // (15500 * 4)的80%
static int sMaxBagInkVol = 49600;       // (15500 * 4)的80%
// End of H.M.Wang 2026-5-26 将墨量最大值由固定数值修改为由apk设置

// H.M.Wang 2026-5-22 增加一个记录累计墨水消耗量的数值
static float gInkWeight[2] = {0, 0};
JNIEXPORT jfloatArray JNICALL Java_com_GetUsedInkVolume(JNIEnv *env, jclass arg) {
    uint32_t value;
    uint8_t pd_sc_result;
    PDResult_t pd_r;

    jfloatArray result = (*env)->NewFloatArray(env, 2);
    (*env)->SetFloatArrayRegion(env, result, 0, 2, gInkWeight);

    return result;
}
// End of H.M.Wang 2026-5-22 增加一个记录累计墨水消耗量的数值

// H.M.Wang 2026-6-30 增加L2-L5的编程功能
static int read_pd_oem_field(int f_id) {
    uint32_t value;
    uint8_t pd_sc_result;
    PDResult_t pd_r;

    pd_r = pd_sc_read_oem_field(PD_INSTANCE, 0, f_id, &value, &pd_sc_result);
    LOGD("PROGRAMING PD Field %d = [%d] (pd_r=%d, pd_sc_result=%d)", f_id, value, pd_r, pd_sc_result);
    if(pd_r != PD_OK) {
        return -1;
    } else {
        return value;
    }
}

static int write_pd_oem_field(int f_id, int value) {
    uint8_t pd_sc_result;
    PDResult_t pd_r;

    pd_r = pd_sc_write_oem_field(PD_INSTANCE, 0, f_id, value, &pd_sc_result);
    LOGD("PROGRAMING PD Write Field %d = [%d] (pd_r=%d, pd_sc_result=%d)", f_id, value, pd_r, pd_sc_result);
    return pd_r;
}

static int read_ids_oem_field(int f_id) {
    uint32_t value;
    IDSResult_t ids_r;

    ids_r = ids_read_oem_field(IDS_INSTANCE, 0, f_id, &value);
    LOGD("PROGRAMING IDS Field %d = [%d] (ids_r=%d)", f_id, value, ids_r);
    if(ids_r != IDS_OK) {
        return -1;
    } else {
        return value;
    }
}

static int write_ids_oem_field(int f_id, int value) {
    IDSResult_t ids_r;

    ids_r = ids_write_oem_field(IDS_INSTANCE, 0, f_id, value);
    LOGD("PROGRAMING IDS Write Field %d = [%d] (ids_r=%d)", f_id, value, ids_r);
    return ids_r;
}

static char *pd_oem_field_2str(int f_id, int value) {
    char strTemp[256];

    sprintf(strTemp, "PD Field %d = [%d]\n", f_id, value);

    return strTemp;
}

static char *ids_oem_field_2str(int f_id, int value) {
    char strTemp[256];

    sprintf(strTemp, "IDS Field %d = [%d]; ", f_id, value);

    return strTemp;
}

JNIEXPORT jstring JNICALL Java_com_ReadPDProgramingFields(JNIEnv *env, jclass arg) {
    char strRes[1024];

    memset(strRes, 0x00, 1024);

    strcat(strRes, pd_oem_field_2str(10, read_pd_oem_field(10)));
    strcat(strRes, pd_oem_field_2str(11, read_pd_oem_field(11)));
    strcat(strRes, pd_oem_field_2str(12, read_pd_oem_field(12)));
    strcat(strRes, pd_oem_field_2str(13, read_pd_oem_field(13)));
    strcat(strRes, pd_oem_field_2str(14, read_pd_oem_field(14)));
    strcat(strRes, pd_oem_field_2str(15, read_pd_oem_field(15)));
    strcat(strRes, pd_oem_field_2str(16, read_pd_oem_field(16)));
    strcat(strRes, pd_oem_field_2str(17, read_pd_oem_field(17)));
    strcat(strRes, pd_oem_field_2str(18, read_pd_oem_field(18)));
    strcat(strRes, pd_oem_field_2str(19, read_pd_oem_field(19)));
    strcat(strRes, pd_oem_field_2str(20, read_pd_oem_field(20)));

    return (*env)->NewStringUTF(env, strRes);
}

JNIEXPORT jstring JNICALL Java_com_ReadIDSProgramingFields(JNIEnv *env, jclass arg) {
    char strRes[1024];

    memset(strRes, 0x00, 1024);

    strcat(strRes, ids_oem_field_2str(32, read_ids_oem_field(32)));
    strcat(strRes, ids_oem_field_2str(33, read_ids_oem_field(33)));
    strcat(strRes, ids_oem_field_2str(34, read_ids_oem_field(34)));
    strcat(strRes, ids_oem_field_2str(35, read_ids_oem_field(35)));
    strcat(strRes, ids_oem_field_2str(36, read_ids_oem_field(36)));

    strcat(strRes, ids_oem_field_2str(17, read_ids_oem_field(17)));
    strcat(strRes, ids_oem_field_2str(18, read_ids_oem_field(18)));
    strcat(strRes, ids_oem_field_2str(19, read_ids_oem_field(19)));
    strcat(strRes, ids_oem_field_2str(20, read_ids_oem_field(20)));
    strcat(strRes, ids_oem_field_2str(21, read_ids_oem_field(21)));
    strcat(strRes, ids_oem_field_2str(22, read_ids_oem_field(22)));
    strcat(strRes, ids_oem_field_2str(23, read_ids_oem_field(23)));
    strcat(strRes, ids_oem_field_2str(24, read_ids_oem_field(24)));
    strcat(strRes, ids_oem_field_2str(25, read_ids_oem_field(25)));
    strcat(strRes, ids_oem_field_2str(26, read_ids_oem_field(26)));
    strcat(strRes, ids_oem_field_2str(27, read_ids_oem_field(27)));
    strcat(strRes, ids_oem_field_2str(28, read_ids_oem_field(28)));
    strcat(strRes, ids_oem_field_2str(29, read_ids_oem_field(29)));
    strcat(strRes, ids_oem_field_2str(30, read_ids_oem_field(30)));
    strcat(strRes, ids_oem_field_2str(31, read_ids_oem_field(31)));

    strcat(strRes, ids_oem_field_2str(37, read_ids_oem_field(37)));
    strcat(strRes, ids_oem_field_2str(38, read_ids_oem_field(38)));
    strcat(strRes, ids_oem_field_2str(39, read_ids_oem_field(39)));

    strcat(strRes, ids_oem_field_2str(41, read_ids_oem_field(41)));
    strcat(strRes, ids_oem_field_2str(42, read_ids_oem_field(42)));
    strcat(strRes, ids_oem_field_2str(43, read_ids_oem_field(43)));
    strcat(strRes, ids_oem_field_2str(44, read_ids_oem_field(44)));

    strcat(strRes, ids_oem_field_2str(48, read_ids_oem_field(48)));
    strcat(strRes, ids_oem_field_2str(49, read_ids_oem_field(49)));
    strcat(strRes, ids_oem_field_2str(50, read_ids_oem_field(50)));
    strcat(strRes, ids_oem_field_2str(51, read_ids_oem_field(51)));

    strcat(strRes, ids_oem_field_2str(53, read_ids_oem_field(53)));
    strcat(strRes, ids_oem_field_2str(54, read_ids_oem_field(54)));
    strcat(strRes, ids_oem_field_2str(55, read_ids_oem_field(55)));
    strcat(strRes, ids_oem_field_2str(56, read_ids_oem_field(56)));

    strcat(strRes, ids_oem_field_2str(60, read_ids_oem_field(60)));

    strcat(strRes, ids_oem_field_2str(73, read_ids_oem_field(73)));
    strcat(strRes, ids_oem_field_2str(74, read_ids_oem_field(74)));
    strcat(strRes, ids_oem_field_2str(75, read_ids_oem_field(75)));
    strcat(strRes, ids_oem_field_2str(76, read_ids_oem_field(76)));
    strcat(strRes, ids_oem_field_2str(77, read_ids_oem_field(77)));
    strcat(strRes, ids_oem_field_2str(78, read_ids_oem_field(78)));
    strcat(strRes, ids_oem_field_2str(79, read_ids_oem_field(79)));
    strcat(strRes, ids_oem_field_2str(80, read_ids_oem_field(80)));

    return (*env)->NewStringUTF(env, strRes);
}

JNIEXPORT jint JNICALL Java_com_WritePDProgramingFields(JNIEnv *env, jclass arg, jint l2, jint l3, jint l4, jint l5, jint rev) {
    if( PD_OK != write_pd_oem_field(10, l2) ||
        PD_OK != write_pd_oem_field(11, l3) ||
        PD_OK != write_pd_oem_field(12, l4) ||
        PD_OK != write_pd_oem_field(13, l5) ||
        PD_OK != write_pd_oem_field(14, rev) ||
        PD_OK != write_pd_oem_field(15, l2) ||
        PD_OK != write_pd_oem_field(16, l3) ||
        PD_OK != write_pd_oem_field(17, l4) ||
        PD_OK != write_pd_oem_field(18, l5) ||
        PD_OK != write_pd_oem_field(19, rev)) {
        return -2;              // 写失败
    }

    if( read_pd_oem_field(10) != l2 ||
        read_pd_oem_field(11) != l3 ||
        read_pd_oem_field(12) != l4 ||
        read_pd_oem_field(13) != l5 ||
        read_pd_oem_field(14) != rev ||
        read_pd_oem_field(15) != l2 ||
        read_pd_oem_field(16) != l3 ||
        read_pd_oem_field(17) != l4 ||
        read_pd_oem_field(18) != l5 ||
        read_pd_oem_field(19) != rev) {
        return -1;              // 数值没有写进去
    }
    return 0;
}

JNIEXPORT jint JNICALL Java_com_WriteIDSProgramingFields(JNIEnv *env, jclass arg, jint l2, jint l3, jint l4, jint l5, jint rev, jint density, jint usable_ink_weight) {
    if( IDS_OK != write_ids_oem_field(32, l2) ||
        IDS_OK != write_ids_oem_field(33, l3) ||
        IDS_OK != write_ids_oem_field(34, l4) ||
        IDS_OK != write_ids_oem_field(35, l5) ||
        IDS_OK != write_ids_oem_field(36, rev) ||
        IDS_OK != write_ids_oem_field(26, density) ||
        IDS_OK != write_ids_oem_field(31, usable_ink_weight)) {
        return -2;              // 写失败
    }

    if( read_ids_oem_field(32) != l2 ||
        read_ids_oem_field(33) != l3 ||
        read_ids_oem_field(34) != l4 ||
        read_ids_oem_field(35) != l5 ||
        read_ids_oem_field(36) != rev ||
        read_ids_oem_field(26) != density ||
        read_ids_oem_field(31) != usable_ink_weight) {
        return -1;              // 数值没有写进去
    }

//    write_ids_oem_field(17, 8);
//    write_ids_oem_field(18, 2);
//    write_ids_oem_field(19, 13);
//    write_ids_oem_field(20, 16);
//    write_ids_oem_field(21, 4);
//    write_ids_oem_field(22, 1);
//    write_ids_oem_field(23, 39);
//    write_ids_oem_field(24, 22);
//    write_ids_oem_field(25, 0);
//    write_ids_oem_field(27, 104);
//    write_ids_oem_field(28, 0);
//    write_ids_oem_field(29, 104);
//    write_ids_oem_field(30, 0);
    write_ids_oem_field(17, 8);
    write_ids_oem_field(18, 1);
    write_ids_oem_field(19, 10);
    write_ids_oem_field(20, 43);
    write_ids_oem_field(21, 2);
    write_ids_oem_field(22, 16);
    write_ids_oem_field(23, 59);
    write_ids_oem_field(24, 52);
    write_ids_oem_field(25, 2);
    write_ids_oem_field(27, 104);
    write_ids_oem_field(28, 0);
    write_ids_oem_field(29, 104);
    write_ids_oem_field(30, 0);

    write_ids_oem_field(37, 0);
    write_ids_oem_field(38, 0);
    write_ids_oem_field(39, 0);

    write_ids_oem_field(41, 0);
    write_ids_oem_field(42, 0);
    write_ids_oem_field(43, 0);
    write_ids_oem_field(44, 0);

    write_ids_oem_field(48, 0);
    write_ids_oem_field(49, 0);
    write_ids_oem_field(50, 0);
    write_ids_oem_field(51, 0);

    write_ids_oem_field(53, 0);
    write_ids_oem_field(54, 0);
    write_ids_oem_field(55, 0);
    write_ids_oem_field(56, 0);

    write_ids_oem_field(60, 0);

    return 0;
}

JNIEXPORT jint JNICALL Java_com_LockPDProgramingFields(JNIEnv *env, jclass arg) {
    uint8_t pd_sc_result;

    if(PD_OK != pd_sc_lock_oem_partition(PD_INSTANCE, 0, 2, &pd_sc_result)) {
        return -1;
    }

    return 0;
}

JNIEXPORT jint JNICALL Java_com_LockIDSProgramingFields(JNIEnv *env, jclass arg) {
    if( IDS_OK != ids_lock_partition(IDS_INSTANCE, 0, 3) ||
        IDS_OK != ids_lock_partition(IDS_INSTANCE, 0, 4) ||
        IDS_OK != ids_lock_partition(IDS_INSTANCE, 0, 5) ||
        IDS_OK != ids_lock_partition(IDS_INSTANCE, 0, 6) ||
        IDS_OK != ids_lock_partition(IDS_INSTANCE, 0, 7) ||
        IDS_OK != ids_lock_partition(IDS_INSTANCE, 0, 8) ||
        IDS_OK != ids_lock_partition(IDS_INSTANCE, 0, 9) ||
        IDS_OK != ids_lock_partition(IDS_INSTANCE, 0, 10)) {
        return -1;
    }
    return 0;
}
// End of H.M.Wang 2026-6-30 增加L2-L5的编程功能

void *monitorThread(void *arg) {
    int nonsecure_sec[] = {0, 0};
    int secure_sec[] = {0, 0};
    float ink_weight;
//    int degree_c;
    int limit_sec;

    LOGD("[Async] Monitor thread started.");
    uint8_t sc_result;

    while (!CancelMonitor) {
        // sleep until next poll, then increment time counters
// H.M.Wang 2026-2-5 增加在monitorThread中缩小读取状态的时间间隔（到0.1秒），并且启动或者停止该测试实验的功能
//        sleep(POLL_SEC);
        usleep(gPollRate);
// End of H.M.Wang 2026-2-5 增加在monitorThread中缩小读取状态的时间间隔（到0.1秒），并且启动或者停止该测试实验的功能
        if(MonitorStandby) continue;

        pthread_mutex_lock(&mutex);
//        LOGD("[Async] Air_Pump_State = %d, PD_Power_State = %d\n", Air_Pump_State, PD_Power_State);
        // 已经加压成功以后，监视压力变化，如果过低则重新开始加压
        RunningState[IDS_STATE] = STATE_VALID;
        RunningState[PEN0_STATE] = STATE_VALID;
        RunningState[PEN1_STATE] = STATE_VALID;
        if(Air_Pump_State == AIR_STATE_PUMPED) {
            float press = ADCGetPressurePSI(sIdsIdx);
            LOGE("[Async] ADCGetPressurePSI = %f, PRESSURE_OK_LINE * 0.5 = %f\n", press, PRESSURE_OK_LINE * 0.5);
            if(press < PRESSURE_OK_LINE * 0.5) {
//            if (IDS_GPIO_ReadBit(sIdsIdx, GPIO_I_AIR_PRESS_LOW)) {
                sprintf(ERR_STRING, "ERROR: Air press low\n");
                LOGE("[Async]WARNING: Air press low. %f\n", press);
                RunningState[IDS_STATE] = STATE_INVALID;
                Air_Pump_State = AIR_STATE_LAUNCH_PUMP;
            }
        }
        // 正在加压的过程当中监视压力变化，如果超过PRESSURIZE_SEC秒后仍然压力过低，则判断为失败，重新尝试加压。如果压力满足要求，则标注为加压成功
        if(Air_Pump_State == AIR_STATE_PUMPING) {
            if(ADCGetPressurePSI(sIdsIdx) < PRESSURE_OK_LINE) {
//            if(IDS_GPIO_ReadBit(sIdsIdx, GPIO_I_AIR_PRESS_LOW)) {
                if (--limit_sec <= 0) {
                    sprintf(ERR_STRING, "ERROR: Supply not pressurized in %d seconds\n", PRESSURIZE_SEC);
                    LOGE("[Async]ERROR: Supply not pressurized in %d seconds\n", PRESSURIZE_SEC);
                    RunningState[IDS_STATE] = STATE_INVALID;
                    IDS_GPIO_ClearBits(sIdsIdx, COMBO_INK_AIR_PUMP_ALL);     // pump disabled; ink/air valves closed
                    IDS_MonitorOff(sIdsIdx);
                    IDS_LED_Off(sIdsIdx, LED_Y);
                    Air_Pump_State = AIR_STATE_LAUNCH_PUMP;
                }
            } else {
                LOGD("[Async]Opening ink valves...\n");
                IDS_GPIO_SetBits(sIdsIdx, COMBO_INK_BOTH);        // ink valve On/Hold
                sleep(1);
                IDS_GPIO_ClearBits(sIdsIdx, GPIO_O_INK_VALVE_ON); // turn Off ink valve (leave Hold)
//    IDS_MonitorPILS(sIdsIdx);
                Air_Pump_State = AIR_STATE_PUMPED;
            }
// H.M.Wang 2026-9-16 取消该操作，否则可能不会发生握手
//            pthread_mutex_unlock(&mutex);
//             continue;
// End of H.M.Wang 2026-9-16 取消该操作，否则可能不会发生握手
        }
       // 如果接收到启动加压的命令，则开始加压，将当前状态修改为正在加压，从而监视压力变化
        if(Air_Pump_State == AIR_STATE_LAUNCH_PUMP) {
            IDS_MonitorPressure(sIdsIdx);
            IDS_DAC_SetSetpointPSI(sIdsIdx, SUPPLY_PRESSURE);        // set pressure target
            IDS_GPIO_ClearBits(sIdsIdx, COMBO_INK_BOTH);      // ink Off
            IDS_GPIO_SetBits(sIdsIdx, COMBO_AIR_PUMP_ALL);    // pump enabled; air valve On/Hold
            IDS_LED_On(sIdsIdx, LED_Y);
            LOGD("[Async]Pressurizing Supply %d to %.1f psi...\n", sIdsIdx, SUPPLY_PRESSURE);

            IDS_GPIO_ClearBits(sIdsIdx, GPIO_O_AIR_VALVE_ON); // turn Off air valve (leave Hold)
            limit_sec = PRESSURIZE_SEC;
            LOGD("[Async]Waiting on pumps...\n");

            Air_Pump_State = AIR_STATE_PUMPING;
// H.M.Wang 2026-9-16 取消该操作，否则可能不会发生握手
//            pthread_mutex_unlock(&mutex);
//            continue;
// End of H.M.Wang 2026-9-16 取消该操作，否则可能不会发生握手
        }

        // 如果读取IDS状态失败，则睡眠一秒后重新尝试，不做其它操作
        if (ids_check("ids_get_supply_status", ids_get_supply_status(IDS_INSTANCE, sIdsIdx, &supply_status))) {
// H.M.Wang 2026-9-16 取消该操作，否则可能不会发生握手
//            pthread_mutex_unlock(&mutex);
//            continue;
// End of H.M.Wang 2026-9-16 取消该操作，否则可能不会发生握手
        }
        LOGD("[Async]supply_status(ids_index=%d) state=%d,status_bits=0X%08x, consumed_volume=%d\n", sIdsIdx, supply_status.state, supply_status.status_bits, supply_status.consumed_volume);

// H.M.Wang 2026-11-3 取消不守护的处理，改为非打印状态也守护
// H.M.Wang 2026-10-16 当不处于打印状态时，打印头不上电，因此不再维护打印头的状态，包括与IDS的握手
//        if(!sPrinting) {
//            pthread_mutex_unlock(&mutex);
//            continue;
//        }
// End of H.M.Wang 2026-10-16 当不处于打印状态时，打印头不上电，因此不再维护打印头的状态，包括与IDS的握手
// End of H.M.Wang 2026-11-3 取消不守护的处理，改为非打印状态也守护

        // 当已经给PD上点成功的情况下，
        if(PD_Power_State == PD_POWER_STATE_ON) {
            int penNum;
            if(PenArg == BOTH_PEN_INSTALLED) {
                penNum = 2;
            } else if(PenArg == PEN0_INSTALLED || PenArg == PEN1_INSTALLED) {
                penNum = 1;
            } else {
                LOGE("Monitor thread starting failed. Wrong parametres(arg=%d)", PenArg);
                continue;
            }

            int penIndexs[penNum];
            if(PenArg == PEN0_INSTALLED)
                penIndexs[0] = 0;
            else if(PenArg == PEN1_INSTALLED)
                penIndexs[0] = 1;
            else if(PenArg >= BOTH_PEN_INSTALLED) {
                penIndexs[0] = 0;
                penIndexs[1] = 1;
            }
int i=0;
/////            for(int i=0; i<penNum; i++) {
//                nonsecure_sec[i] += POLL_SEC;
//                secure_sec[i] += POLL_SEC;
                nonsecure_sec[i] += gPollRate;
                secure_sec[i] += gPollRate;

                RunningState[PEN0_STATE+i] = STATE_VALID;
                // 如果读取PD状态失败，当失败后的状态为掉电的话，尝试重新上电
                PDResult_t pd_r = pd_get_print_head_status(PD_INSTANCE, penIndexs[i], &print_head_status);
                if(pd_r != PD_OK || print_head_status.print_head_state != PH_STATE_POWERED_ON || print_head_status.print_head_error != PH_NO_ERROR) {
                    sprintf(ERR_STRING, "ERROR: pd_get_print_head_status(PenIdx=%d) failed: %s.  PH state: %s  PH error: %d %s\n", penIndexs[i],
                            pd_get_error_description(pd_r),
                            ph_state_description(print_head_status.print_head_state),
                            print_head_status.print_head_error,
                            ph_error_description(print_head_status.print_head_error));
                    LOGE("%s", ERR_STRING);
// H.M.Wang 2026-11-3 任何时候把卡或未插卡报警，打印中掉电报警
                    if(print_head_status.print_head_state == PH_STATE_NOT_PRESENT) {
                        RunningState[PEN0_STATE+i] = STATE_INVALID;
                    }
                    if(sPrinting) {
                        if(print_head_status.print_head_state == PH_STATE_POWERED_OFF) {
// H.M.Wang 2026-2-3 正式版时带重新上电，测试版时不带重新上电。平时保持在正式版上
                            RunningState[PEN0_STATE+i] = STATE_INVALID;
                            sprintf(ERR_STRING1, "PS1(%d)", i);
                            pd_check_ph("pd_power_on", pd_power_on(PD_INSTANCE, penIndexs[i]), penIndexs[i]);       // H.M.Wang 2025-12-3 暂时禁止重新上电 2026-1-29 恢复重新上电 2026-1-31 再次暂时禁止
                        }
                        if(print_head_status.print_head_state == PH_STATE_PRESENT) {
// H.M.Wang 2026-2-3 正式版时带重新上电，测试版时不带重新上电。平时保持在正式版上
                            RunningState[PEN0_STATE+i] = STATE_INVALID;
                            sprintf(ERR_STRING1, "PS2(%d)", i);
                            pd_check_ph("pd_power_off", pd_power_off(PD_INSTANCE, penIndexs[i]), penIndexs[i]);       // H.M.Wang 2025-12-3 暂时禁止重新上电 2026-1-29 恢复重新上电 2026-1-31 再次暂时禁止
                            pd_check_ph("pd_power_on", pd_power_on(PD_INSTANCE, penIndexs[i]), penIndexs[i]);       // H.M.Wang 2025-12-3 暂时禁止重新上电 2026-1-29 恢复重新上电 2026-1-31 再次暂时禁止
                        }
//                if (print_head_status.print_head_state != PH_STATE_POWERED_ON || print_head_status.print_head_error != PH_NO_ERROR) {
                        sprintf(ERR_STRING1, "%d", print_head_status.print_head_error);
                        if(print_head_status.print_head_error <= PRINTHEAD_TARGETTEMP_NOTREACHED_ERROR && print_head_status.print_head_error >= 0) {
                            gPrintHeadErrorCount[print_head_status.print_head_error]++;
                        }
//                }
                    }
// End of H.M.Wang 2026-11-3 任何时候把卡或未插卡报警，打印中掉电报警
                }

                uint8_t v;
// 暂时取消这个临时错误            pd_check_ph("pd_get_voltage_override", pd_get_voltage_override(PD_INSTANCE, penIndexs[i], &v), penIndexs[i]);
//                pd_check_ph("pd_get_temperature_override", pd_get_temperature_override(PD_INSTANCE, penIndexs[i], &v), penIndexs[i]);
// 2025-9-4 暂时取消这个调用，会影响到循环变量i，从1变为0，原因不明                pd_check_ph("pd_get_temperature", pd_get_temperature(PD_INSTANCE, penIndexs[i], &v), penIndexs[i]);
//                pd_get_recirc_override(PD_INSTANCE, penIndexs[i], 0, &v);

                pd_get_temperature_override(PD_INSTANCE, penIndexs[i], &v);
                if(EnableWarming)
                    pd_check_ph("pd_enable_warming", pd_enable_warming(PD_INSTANCE, penIndexs[i]), penIndexs[i]);
                else
                    pd_check_ph("pd_disable_warming", pd_disable_warming(PD_INSTANCE, penIndexs[i]), penIndexs[i]);

                // 当失败后的状态为还处于上电状态的话，忽略发生的错误，尝试做IDS与PD的数据交换
                if (print_head_status.print_head_state == PH_STATE_POWERED_ON) {
                    // NON-SECURE ink use (for PILS algorithm)
                    if (nonsecure_sec[i] >= INK_POLL_SEC * 1000000) {
                        nonsecure_sec[i] = 0;
                        // NON-SECURE ink use (for PILS algorithm)
                        ink_weight = GetInkWeight(penIndexs[i]);
                        if (ink_weight < 0) {
                            sprintf(ERR_STRING1, "HS1(%d)", i);
                            LOGD("GetInkWeight[%d] failed.", i);
                        } else {
    //                    if (ink_weight > 0) ProcessInkForPILS(ink_weight);
                            gInkWeight[penIndexs[i]] += ink_weight;
                            LOGD("GetInkWeight[%d] = %f, Total: %f", i, ink_weight, gInkWeight[penIndexs[i]]);
                        }
                    }

                    // SECURE ink use
                    if (secure_sec[i] >= SECURE_INK_POLL_SEC * 1000000) {       // 一分钟之内必须握手，否则pd断电，当前是20s握手一次
                        secure_sec[i] = 0;
                        if (GetAndProcessInkUse(penIndexs[i], sIdsIdx) < 0) {
                            sprintf(ERR_STRING1, "HS2(%d)", i);
                            LOGD("GetAndProcessInkUse[%d] failed.", i);
                        } else {
                            LOGD("GetAndProcessInkUse[%d] succeeded.", i);
                        }
                    }
                }
// 2026-9-2                pd_get_temperature(PD_INSTANCE, penIndexs[i], &v);

            i++;
            if(i<penNum) {
                nonsecure_sec[i] += gPollRate;
                secure_sec[i] += gPollRate;

                RunningState[PEN0_STATE+i] = STATE_VALID;
                // 如果读取PD状态失败，当失败后的状态为掉电的话，尝试重新上电
                PDResult_t pd_r = pd_get_print_head_status(PD_INSTANCE, penIndexs[i], &print_head_status);
                if(pd_r != PD_OK || print_head_status.print_head_state != PH_STATE_POWERED_ON || print_head_status.print_head_error != PH_NO_ERROR) {
                    sprintf(ERR_STRING, "ERROR: pd_get_print_head_status(PenIdx=%d) failed: %s.  PH state: %s  PH error: %d %s\n", penIndexs[i],
                            pd_get_error_description(pd_r),
                            ph_state_description(print_head_status.print_head_state),
                            print_head_status.print_head_error,
                            ph_error_description(print_head_status.print_head_error));
                    LOGE("%s", ERR_STRING);
// H.M.Wang 2026-11-3 任何时候把卡或未插卡报警，打印中掉电报警
                    if(print_head_status.print_head_state == PH_STATE_NOT_PRESENT) {
                        RunningState[PEN0_STATE+i] = STATE_INVALID;
                    }
                    if(sPrinting) {
                        if(print_head_status.print_head_state == PH_STATE_POWERED_OFF) {
// H.M.Wang 2026-2-3 正式版时带重新上电，测试版时不带重新上电。平时保持在正式版上
                            sprintf(ERR_STRING1, "PS1(%d)", i);
                            pd_check_ph("pd_power_on", pd_power_on(PD_INSTANCE, penIndexs[i]), penIndexs[i]);       // H.M.Wang 2025-12-3 暂时禁止重新上电 2026-1-29 恢复重新上电 2026-1-31 再次暂时禁止
                        }
                        if(print_head_status.print_head_state == PH_STATE_PRESENT) {
// H.M.Wang 2026-2-3 正式版时带重新上电，测试版时不带重新上电。平时保持在正式版上
                            sprintf(ERR_STRING1, "PS2(%d)", i);
                            pd_check_ph("pd_power_off", pd_power_off(PD_INSTANCE, penIndexs[i]), penIndexs[i]);       // H.M.Wang 2025-12-3 暂时禁止重新上电 2026-1-29 恢复重新上电 2026-1-31 再次暂时禁止
                            pd_check_ph("pd_power_on", pd_power_on(PD_INSTANCE, penIndexs[i]), penIndexs[i]);       // H.M.Wang 2025-12-3 暂时禁止重新上电 2026-1-29 恢复重新上电 2026-1-31 再次暂时禁止
                        }
//                if (print_head_status.print_head_state != PH_STATE_POWERED_ON || print_head_status.print_head_error != PH_NO_ERROR) {
                        sprintf(ERR_STRING1, "%d", print_head_status.print_head_error);
                        if(print_head_status.print_head_error <= PRINTHEAD_TARGETTEMP_NOTREACHED_ERROR && print_head_status.print_head_error >= 0) {
                            gPrintHeadErrorCount[print_head_status.print_head_error]++;
                        }
//                }
                    }
// End of H.M.Wang 2026-11-3 任何时候把卡或未插卡报警，打印中掉电报警
                }

                uint8_t v;
                // 暂时取消这个临时错误            pd_check_ph("pd_get_voltage_override", pd_get_voltage_override(PD_INSTANCE, penIndexs[i], &v), penIndexs[i]);
                //                pd_check_ph("pd_get_temperature_override", pd_get_temperature_override(PD_INSTANCE, penIndexs[i], &v), penIndexs[i]);
                // 2025-9-4 暂时取消这个调用，会影响到循环变量i，从1变为0，原因不明                pd_check_ph("pd_get_temperature", pd_get_temperature(PD_INSTANCE, penIndexs[i], &v), penIndexs[i]);
                //                pd_get_recirc_override(PD_INSTANCE, penIndexs[i], 0, &v);

                pd_get_temperature_override(PD_INSTANCE, penIndexs[i], &v);
                if(EnableWarming)
                    pd_check_ph("pd_enable_warming", pd_enable_warming(PD_INSTANCE, penIndexs[i]), penIndexs[i]);
                else
                    pd_check_ph("pd_disable_warming", pd_disable_warming(PD_INSTANCE, penIndexs[i]), penIndexs[i]);

                // 当失败后的状态为还处于上电状态的话，忽略发生的错误，尝试做IDS与PD的数据交换
                if (print_head_status.print_head_state == PH_STATE_POWERED_ON) {
                    // NON-SECURE ink use (for PILS algorithm)
                    if (nonsecure_sec[i] >= INK_POLL_SEC * 1000000) {
                        nonsecure_sec[i] = 0;
                        // NON-SECURE ink use (for PILS algorithm)
                        ink_weight = GetInkWeight(penIndexs[i]);
                        if (ink_weight < 0) {
                            sprintf(ERR_STRING1, "HS1(%d)", i);
                            LOGD("GetInkWeight[%d] failed.", i);
                        } else {
                            //                    if (ink_weight > 0) ProcessInkForPILS(ink_weight);
                            LOGD("GetInkWeight[%d] = %f", i, ink_weight);
                        }
                    }

                    // SECURE ink use
                    if (secure_sec[i] >= SECURE_INK_POLL_SEC * 1000000) {       // 一分钟之内必须握手，否则pd断电，当前是20s握手一次
                        secure_sec[i] = 0;
                        if (GetAndProcessInkUse(penIndexs[i], sIdsIdx) < 0) {
                            sprintf(ERR_STRING1, "HS2(%d)", i);
                            LOGD("GetAndProcessInkUse[%d] failed.", i);
                        } else {
                            LOGD("GetAndProcessInkUse[%d] succeeded.", i);
                        }
                    }
                }
// 2026-9-2                pd_get_temperature(PD_INSTANCE, penIndexs[i], &v);
            }
/////             }
        }
        pthread_mutex_unlock(&mutex);
    }
    return (void*)NULL;
}

JNIEXPORT jint JNICALL Java_com_checkPenStatusAndRepowerOnIfNeed(JNIEnv *env, jclass arg) {
    LOGI("Enter %s", __FUNCTION__);

    if(PD_Power_State == PD_POWER_STATE_ON) {
        int penNum;
        if (PenArg == BOTH_PEN_INSTALLED) {
            penNum = 2;
        } else if (PenArg == PEN0_INSTALLED || PenArg == PEN1_INSTALLED) {
            penNum = 1;
        } else {
            LOGE("Monitor thread starting failed. Wrong parametres(arg=%d)", PenArg);
            return 0;
        }

        int penIndexs[penNum];
        if (PenArg == PEN0_INSTALLED)
            penIndexs[0] = 0;
        else if (PenArg == PEN1_INSTALLED)
            penIndexs[0] = 1;
        else if (PenArg >= BOTH_PEN_INSTALLED) {
            penIndexs[0] = 0;
            penIndexs[1] = 1;
        }

        pthread_mutex_lock(&mutex);
        for (int i = 0; i < penNum; i++) {
            pd_get_print_head_status(PD_INSTANCE, penIndexs[i], &print_head_status);
            if (print_head_status.print_head_state == PH_STATE_POWERED_OFF ||
                print_head_status.print_head_state == PH_STATE_PRESENT) {
                pd_check_ph("pd_power_on", pd_power_on(PD_INSTANCE, penIndexs[i]), penIndexs[i]);
            }
            if (print_head_status.print_head_state != PH_STATE_POWERED_ON ||
                print_head_status.print_head_error != PH_NO_ERROR) {
                sprintf(ERR_STRING1, "%d", print_head_status.print_head_error);
            }
        }
        pthread_mutex_unlock(&mutex);
    }
    return 0;
}

JNIEXPORT jint JNICALL Java_com_EnableWarming(JNIEnv *env, jclass arg, jint enable) {
    EnableWarming = enable;
    return 0;
}

// H.M.Wang 2026-10-16 增加开始打印和停止打印接口，当前只设置打印中的标识，EnableWarming仍然由源路径设置
JNIEXPORT jint JNICALL Java_com_StartPrint(JNIEnv *env, jclass arg) {
    sPrinting = 1;
    return 0;
}

JNIEXPORT jint JNICALL Java_com_StopPrint(JNIEnv *env, jclass arg) {
    sPrinting = 0;
    return 0;
}
// End of H.M.Wang 2026-10-16 增加开始打印和停止打印接口，当前只设置打印中的标识，EnableWarming仍然由源路径设置

JNIEXPORT jint JNICALL Java_com_ReInit(JNIEnv *env, jclass arg) {
    ResetMCU(sIdsIdx);
    ShutdownSystem();
    return 0;
}

JNIEXPORT jint JNICALL Java_com_Standby(JNIEnv *env, jclass arg) {
    MonitorStandby = JNI_TRUE;
    return 0;
}

JNIEXPORT jint JNICALL Java_com_StartMonitor(JNIEnv *env, jclass arg) {
    CancelMonitor = false;

    if(NULL == sMonitorThread) {
        if (pthread_create(&sMonitorThread, NULL, monitorThread, NULL)) {
            sMonitorThread = (pthread_t) NULL;
            LOGE("ERROR: pthread_create() of monitorThread failed\n");
            return -1;
        }
    }
    return 0;
}

JNIEXPORT jint JNICALL Java_com_PDPowerOn(JNIEnv *env, jclass arg, jint penIndex, jint temp) {
// H.M.Wang 2024-12-20 在上电之前先检查温度是否到位，否则等待，最多5秒
//    PrintHeadStatus status;
//    PDResult_t pd_r;
//    for(int i=0; i<5; i++) {
//        pd_r = pd_get_print_head_status(PD_INSTANCE, penIndex, &status);
//        if(pd_r == PD_OK && (status.print_head_state == PH_STATE_POWERED_ON || status.print_head_state == PH_STATE_PRESENT) && status.print_head_error == PH_NO_ERROR) break;
//        sleep(1);
//    }
// End of H.M.Wang 2024-12-20 在上电之前先检查温度是否到位，否则等待

    pd_check_ph("pd_set_voltage_override", pd_set_voltage_override(PD_INSTANCE, penIndex, 8), penIndex);
    if(temp < 30)
        pd_set_temperature_override(PD_INSTANCE, penIndex, 0);
    else if(temp < 35)
        pd_set_temperature_override(PD_INSTANCE, penIndex, 1);
    else if(temp < 40)
        pd_set_temperature_override(PD_INSTANCE, penIndex, 2);
    else if(temp < 45)
        pd_set_temperature_override(PD_INSTANCE, penIndex, 3);
    else if(temp < 50)
        pd_set_temperature_override(PD_INSTANCE, penIndex, 4);
    else if(temp < 55)
        pd_set_temperature_override(PD_INSTANCE, penIndex, 5);
    else if(temp < 60)
        pd_set_temperature_override(PD_INSTANCE, penIndex, 6);
    else if(temp < 65)
        pd_set_temperature_override(PD_INSTANCE, penIndex, 7);
    else if(temp < 70)
        pd_set_temperature_override(PD_INSTANCE, penIndex, 8);

//    pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 4);    // 0%
//    pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 13);    // 200%

    uint32_t value;
    IDSResult_t ids_r = ids_read_oem_field(IDS_INSTANCE, sIdsIdx, OEM_RW_1, &value);
    if (ids_check("ids_read_oem_field", ids_r) == IDS_OK) {
        float ratio = 1.0f * (sMaxBagInkVol - value) / sMaxBagInkVol;
        if (ratio == 1.0f) {
            pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 4);    // 0%
        } else if (ratio > 0.95f) {
            pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 5);    // 10%
        } else if (ratio > 0.85f) {
            pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 6);    // 25%
        } else if (ratio > 0.75f) {
            pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 7);    // 50%
        } else if (ratio > 0.65f) {
            pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 8);    // 75%
        } else if (ratio > 0.50f) {
            pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 9);    // 100%
        } else if (ratio > 0.40f) {
            pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 10);    // 125%
        } else if (ratio > 0.25f) {
            pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 11);    // 150%
        } else if (ratio > 0.15f) {
            pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 12);    // 175%
        } else if (ratio > 0.05f) {
            pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 13);    // 200%
        }
    }

    pd_set_recirc_override(PD_INSTANCE, penIndex, 0, 9);    // 100%

    if (pd_check_ph("pd_power_on", pd_power_on(PD_INSTANCE, penIndex), penIndex)) {
        PD_Power_State = PD_POWER_STATE_OFF;
        return -1;
    } else {
        PD_Power_State = PD_POWER_STATE_ON;
    }
    return 0;
}

JNIEXPORT jint JNICALL Java_com_PDPowerOff(JNIEnv *env, jclass arg, jint penIndex) {
    PD_Power_State = PD_POWER_STATE_OFF;
    if (pd_check_ph("pd_power_off", pd_power_off(PD_INSTANCE, penIndex), penIndex)) {
        return -1;
    }
    return 0;
}

// H.M.Wang 2024-11-13 追加22mm打印头purge功能
JNIEXPORT jint JNICALL Java_com_purge(JNIEnv *env, jclass arg, jint penIndex) {
    jint ret = -1, slot = 0x03;
    PDSmartCardStatus __pd_sc_status;
    uint8_t sc_result;
    PDResult_t pd_r;

    LOGD("print_head_status.print_head_state = %d", print_head_status.print_head_state);

    pthread_mutex_lock(&mutex);

    if(print_head_status.print_head_state != PH_STATE_POWERED_ON) {
        pd_check_ph("pd_power_on", pd_power_on(PD_INSTANCE, penIndex), penIndex);
    }

    if(print_head_status.print_head_state == PH_STATE_POWERED_ON) {
        pd_sc_get_status(PD_INSTANCE, penIndex, &__pd_sc_status, &sc_result);
        pd_sc_read_oem_field(PD_INSTANCE, penIndex, PD_SC_OEM_RW_FIELD_2, &(__pd_sc_status.purge_complete_mark_oem), &sc_result);
        if(__pd_sc_status.purge_complete_slot_b || (__pd_sc_status.purge_complete_mark_oem & 0x02)) {
            slot &= (~(0x02));
        }
        if(__pd_sc_status.purge_complete_slot_a || (__pd_sc_status.purge_complete_mark_oem & 0x01)) {
            slot &= (~(0x01));
        }
        if(slot > 0) {
            LOGD("Pen%d purge slot %d", penIndex, slot);
            pd_r = pd_start_purging(PD_INSTANCE, penIndex, slot-1);
            if(PD_OK == pd_r) {
                LOGD("Pen%d purge done", penIndex);
            } else {
                LOGE("Pen%d purge failed", penIndex);
                pd_check_ph("pd_start_purging", pd_r, penIndex);
            }

            // Process a secure ink message to clear system
            GetAndProcessInkUse(penIndex, sIdsIdx);

            // Check status after
            if (pd_check_ph("pd_sc_get_status",pd_sc_get_status(PD_INSTANCE, penIndex, &pd_sc_status, &sc_result), penIndex) == PD_OK && sc_result == 0) {
                LOGD("Slot B = %s \n", (pd_sc_status.purge_complete_slot_b ? "Purge Complete" : "NOT PURGED"));
                LOGD("Slot A = %s \n", (pd_sc_status.purge_complete_slot_a ? "Purge Complete" : "NOT PURGED"));
            }

            if (pd_check_ph("pd_sc_write_oem_field", pd_sc_write_oem_field(PD_INSTANCE, penIndex, PD_SC_OEM_RW_FIELD_2, 3, &sc_result), penIndex) == PD_OK && sc_result == 0) {
                LOGD("Purged mark written to PD_SC_OEM_RW_FIELD_2(%d)\n", 3);
            }
        } else {
            LOGD("Purge already done");
        }
    }

    pthread_mutex_unlock(&mutex);

    return slot;
}
// End of H.M.Wang 2024-11-13 追加22mm打印头purge功能

// H.M.Wang 2026-8-10 增加一个保存超时状态的变量，当发生超时时=1，初始状况=0
extern int gTimeoutStatus;
// End of H.M.Wang 2026-8-10 增加一个保存超时状态的变量，当发生超时时=1，初始状况=0

JNIEXPORT jstring JNICALL Java_com_GetErrorString(JNIEnv *env, jclass arg) {
    char err[1024];
// H.M.Wang 2026-8-10 增加一个保存超时状态的变量，当发生超时时=1，初始状况=0
    if(gTimeoutStatus == 1) {
        sprintf(err, "UART_TIMEOUT");
        gTimeoutStatus = 0;
    } else {
        sprintf(err, "%s%s", ERR_STRING1, ERR_STRING);
        memset(ERR_STRING, 0x00, 1024);
        memset(ERR_STRING1, 0x00, 1024);
    }
// End of H.M.Wang 2026-8-10 增加一个保存超时状态的变量，当发生超时时=1，初始状况=0
    jstring jtemp = (*env)->NewStringUTF(env, err);
    return jtemp;
}

JNIEXPORT jint JNICALL Java_com_GetRunningState(JNIEnv *env, jclass arg, jint index) {
    if(index >= IDS_STATE && index <= PEN1_STATE) {
        return RunningState[index];
    }
    return 0;
}

JNIEXPORT jint JNICALL Java_com_GetConsumedVol(JNIEnv *env, jclass arg) {
    return supply_status.consumed_volume;
}

JNIEXPORT jint JNICALL Java_com_GetUsableVol(JNIEnv *env, jclass arg) {
    return supply_info.usable_vol;
}

// H.M.Wang 2024-12-10 22mm本来应该使用内部的统计系统统计墨水的消耗情况，但是暂时看似乎没有动作，因此启用独自的统计系统，计数值保存在OEM_RW区域
JNIEXPORT jint JNICALL Java_com_getLocalInk(JNIEnv *env, jclass arg, jint head) {
    LOGI("Enter %s (head = %d)", __FUNCTION__, head);

    uint32_t value;
    uint32_t value_with_parity;
    pthread_mutex_lock(&mutex);
    if(head == 0) {
        IDSResult_t ids_r = ids_read_oem_field(IDS_INSTANCE, sIdsIdx, OEM_RW_1, &value);
        if (ids_check("ids_read_oem_field", ids_r)) return(-1);
        LOGD("IDS_OEM_RW_1 = 0x%08X", value);
// H.M.Wang 2026-11-2 增加带校验的备份保存，以避免写入时发生意外，导致再开机时读数错误
        ids_r = ids_read_oem_field(IDS_INSTANCE, sIdsIdx, OEM_RW_2, &value_with_parity);
        if (ids_check("ids_read_oem_field", ids_r)) return(-1);
        if(value_with_parity != 0) {
            if(((value_with_parity & 0x000000FF) ^ ((value_with_parity >> 8) & 0x000000FF) ^ ((value_with_parity >> 16) & 0x000000FF)) == ((value_with_parity >> 24) & 0x000000FF)) {
                if((value & 0x00FFFFFF) != (value_with_parity & 0x00FFFFFF)) {
                    value = (value_with_parity & 0x00FFFFFF);
                }
            }
        }
        LOGD("IDS_OEM_RW_2 = 0x%08X", value_with_parity);
// End of H.M.Wang 2026-11-2 增加带校验的备份保存，以避免写入时发生意外，导致再开机时读数错误
    } else {
        uint8_t pd_sc_result;
        PDResult_t pd_r = pd_sc_read_oem_field(PD_INSTANCE, head-1, PD_SC_OEM_RW_FIELD_1, &value, &pd_sc_result);
        if (pd_check_ph("pd_sc_read_oem_field", pd_r, head-1) || pd_sc_result != 0) return(-1);
        LOGD("PD_OEM_RW_1[%d] = 0x%08X", head-1, value);
// H.M.Wang 2026-11-2 增加带校验的备份保存，以避免写入时发生意外，导致再开机时读数错误
        pd_r = pd_sc_read_oem_field(PD_INSTANCE, head-1, PD_SC_OEM_LOCKABLE_FIELD_1, &value_with_parity, &pd_sc_result);
        if (pd_check_ph("pd_sc_read_oem_field", pd_r, head-1) || pd_sc_result != 0) return(-1);
        if(value_with_parity != 0) {
            if(((value_with_parity & 0x000000FF) ^ ((value_with_parity >> 8) & 0x000000FF) ^ ((value_with_parity >> 16) & 0x000000FF)) == ((value_with_parity >> 24) & 0x000000FF)) {
                if((value & 0x00FFFFFF) != (value_with_parity & 0x00FFFFFF)) {
                    value = (value_with_parity & 0x00FFFFFF);
                }
            }
        }
        LOGD("PD_SC_OEM_LOCKABLE_FIELD_1[%d] = 0x%08X", head-1, value_with_parity);
// End of H.M.Wang 2026-11-2 增加带校验的备份保存，以避免写入时发生意外，导致再开机时读数错误
    }
    pthread_mutex_unlock(&mutex);
    return value;
}

JNIEXPORT jint JNICALL Java_com_hp22mm_set_max_volume(JNIEnv *env, jclass arg, jint maxvol) {
    LOGI("Enter %s (Max volume = %d)", __FUNCTION__, maxvol);

    sMaxBagInkVol = maxvol;

    return 0;
}

JNIEXPORT jint JNICALL Java_com_downLocal(JNIEnv *env, jclass arg, jint head, jint count) {
    LOGI("Enter %s (head = %d, value = %d)", __FUNCTION__, head, count);

    if(head == 0) {
// H.M.Wang 2025-11-4 - 11-13期间注释掉，2026-5-12恢复
        IDSResult_t ids_r;

        if(count >= sMaxBagInkVol) {
            ids_r = ids_set_out_of_ink(IDS_INSTANCE, sIdsIdx);
            if (ids_check("ids_set_out_of_ink", ids_r)) return(-1);
        }

        ids_r = ids_write_oem_field(IDS_INSTANCE, sIdsIdx, OEM_RW_1, count);
        if (ids_check("ids_write_oem_field", ids_r)) return(-1);

// H.M.Wang 2026-11-2 增加带校验的备份保存，以避免写入时发生意外，导致再开机时读数错误
        ids_r = ids_write_oem_field(IDS_INSTANCE, sIdsIdx, OEM_RW_2, ((((count & 0x000000FF) ^ ((count >> 8) & 0x000000FF) ^ ((count >> 16) & 0x000000FF)) << 24) | count));
        if (ids_check("ids_write_oem_field", ids_r)) return(-1);
// End of H.M.Wang 2026-11-2 增加带校验的备份保存，以避免写入时发生意外，导致再开机时读数错误

        ids_r = ids_flush_smart_card(IDS_INSTANCE, sIdsIdx);
        if (ids_check("ids_flush_smart_card", ids_r)) return(-1);
// End of H.M.Wang 2025-11-4 - 11-13期间注释掉，2026-5-12恢复
    } else {
        uint8_t pd_sc_result;
        PDResult_t pd_r;

// H.M.Wang 2026-10-29 增加两个命令，用来恢复喷头的剩余数量到80%和90%
        if (count == -1) {    // 恢复到80%
            count = 1.4 * sMaxBagInkVol;
        } else if (count == -2) {     // 恢复到90%
            count = 0.7 * sMaxBagInkVol;
        }
// End of H.M.Wang 2026-10-29 增加两个命令，用来恢复喷头的剩余数量到80%和90%

        pd_r = pd_sc_write_oem_field(PD_INSTANCE, head-1, PD_SC_OEM_RW_FIELD_1, count, &pd_sc_result);
        if (pd_check_ph("pd_sc_write_oem_field", pd_r, head-1) || pd_sc_result != 0) return(-1);

// H.M.Wang 2026-11-2 增加带校验的备份保存，以避免写入时发生意外，导致再开机时读数错误
        pd_r = pd_sc_write_oem_field(PD_INSTANCE, head-1, PD_SC_OEM_LOCKABLE_FIELD_1, ((((count & 0x000000FF) ^ ((count >> 8) & 0x000000FF) ^ ((count >> 16) & 0x000000FF)) << 24) | count), &pd_sc_result);
        if (pd_check_ph("pd_sc_write_oem_field", pd_r, head-1) || pd_sc_result != 0) return(-1);
// End of H.M.Wang 2026-11-2 增加带校验的备份保存，以避免写入时发生意外，导致再开机时读数错误
    }

    return 0;
}
// End of H.M.Wang 2024-12-10 22mm本来应该使用内部的统计系统统计墨水的消耗情况，但是暂时看似乎没有动作，因此启用独自的统计系统，计数值保存在OEM_RW区域

static IdsSysInfo_t ids_sys_info;

JNIEXPORT jint JNICALL Java_com_hp22mm_init_ids(JNIEnv *env, jclass arg, jint idsIndex) {
    LOGI("Initializing IDS%d....\n", idsIndex);

    IDSResult_t ids_r;

    sIdsIdx = idsIndex;

    RunningState[IDS_STATE] = STATE_INVALID;

    if (IDS_Init(sIdsIdx, IDSCallback)) {
        LOGE("IDS_Init failed\n");
        return -1;
    }

    ids_r = ids_lib_init();
    if (ids_check("ids_lib_init", ids_r)) return -1;
    ids_r = ids_init(IDS_INSTANCE);
    if (ids_check("ids_init", ids_r)) return -1;
    ids_r = ids_info(IDS_INSTANCE, &ids_sys_info);
    if (ids_check("ids_info", ids_r)) return -1;

    LOGD("FW Rev = %d.%d\nFPGA Rev = %d.%d\nBoard Rev bd1 = %d, bd0 = %d, bd = %d\nStatus = %d\nBootloader = %d.%d\nBoard ID = %d",
            ids_sys_info.fw_major_rev, ids_sys_info.fw_minor_rev,
            ids_sys_info.fpga_major_rev, ids_sys_info.fpga_minor_rev,
            ids_sys_info.board_rev_bd1, ids_sys_info.board_rev_bd0, ids_sys_info.board_rev_bd,
            ids_sys_info.status,
            ids_sys_info.bootload_major, ids_sys_info.bootload_minor,
            ids_sys_info.board_id);

    RunningState[IDS_STATE] = STATE_VALID;
    MonitorStandby = JNI_FALSE;
    return 0;
}

JNIEXPORT jstring JNICALL Java_com_ids_get_sys_info(JNIEnv *env, jclass arg) {
    char strTemp[256];

    sprintf(strTemp, "Hp22mm Lib REV. = %s\nIDS%d\nFW Rev = %d.%d\nFPGA Rev = %d.%d\nBoard Rev bd1 = %d, bd0 = %d, bd = %d\nStatus = %d\nBootloader = %d.%d\nBoard ID = %d",
            VERSION_CODE,
            sIdsIdx,
            ids_sys_info.fw_major_rev, ids_sys_info.fw_minor_rev,
            ids_sys_info.fpga_major_rev, ids_sys_info.fpga_minor_rev,
            ids_sys_info.board_rev_bd1, ids_sys_info.board_rev_bd0, ids_sys_info.board_rev_bd,
            ids_sys_info.status,
            ids_sys_info.bootload_major, ids_sys_info.bootload_minor,
            ids_sys_info.board_id);

    return (*env)->NewStringUTF(env, strTemp);
}

static PDSystemStatus pd_system_status;

JNIEXPORT jint JNICALL Java_com_hp22mm_init_pd(JNIEnv *env, jclass arg, jint penArg) {
    LOGI("Initializing PD(PenArg=%d)....\n", penArg);

    PDResult_t pd_r;

    PenArg = penArg;
//    sPenIdx = penIndex;

    pd_r = pd_lib_init();
    if (pd_check("pd_lib_init", pd_r)) return -1;
    pd_r = pd_init(PD_INSTANCE);
    if (pd_check("pd_init", pd_r)) return -1;
    pd_r = pd_get_system_status(PD_INSTANCE, &pd_system_status);
    if (pd_check("pd_get_system_status", pd_r)) return -1;
//暂时取消这个临时措施    pd_r = pd_set_voltage_override(PD_INSTANCE, penIndex, 10);
//暂时取消这个临时措施    if (pd_check_ph("pd_set_voltage_override", pd_r), penIndex) return -1;

    LOGD("uC FW REV. = %d.%d\n", pd_system_status.fw_rev_major, pd_system_status.fw_rev_minor);
    LOGD("Bootloader REV = %d.%d\n", pd_system_status.boot_rev_major, pd_system_status.boot_rev_minor);
    LOGD("FPGA REV = %d.%d\n", pd_system_status.fpga_rev_major, pd_system_status.fpga_rev_minor);
    LOGD("BLUR(PD PCA) REV = %d\n", pd_system_status.blur_board_rev);
    LOGD("BOARD0 REV = %d\n", pd_system_status.driver_board0_rev);
    LOGD("BOARD1 REV = %d\n", pd_system_status.driver_board1_rev);
    LOGD("BOARD ID = %d\n", pd_system_status.board_id);
    LOGD("BOARD STATUS = %d\n", pd_system_status.pd_status);

    return 0;
}

JNIEXPORT jstring JNICALL Java_com_pd_get_sys_info(JNIEnv *env, jclass arg) {
    char strTemp[256];

    sprintf(strTemp,
            "Hp22mm Lib REV. = %s\nFW Rev = %d.%d\nBootloader Rev = %d.%d\nFPGA Rev = %d.%d\nBlur board Rev = %d\nDriver Board0 = %d, Board1 = %d\nStatus = %d\nBoard ID = %d",
            VERSION_CODE,
            pd_system_status.fw_rev_major, pd_system_status.fw_rev_minor,
            pd_system_status.boot_rev_major, pd_system_status.boot_rev_minor,
            pd_system_status.fpga_rev_major, pd_system_status.fpga_rev_minor,
            pd_system_status.blur_board_rev,
            pd_system_status.driver_board0_rev, pd_system_status.driver_board1_rev,
            pd_system_status.pd_status,
            pd_system_status.board_id);

    return (*env)->NewStringUTF(env, strTemp);
}

JNIEXPORT jint JNICALL Java_com_ids_set_platform_info(JNIEnv *env, jclass arg) {
    IDSResult_t ids_r;
    PlatformInfo_t platform_info;

    strncpy(platform_info.model, PLATFORM_MODEL, sizeof(platform_info.model));
    platform_info.mfg_year = PLATFORM_YEAR;
    platform_info.mfg_woy = PLATFORM_WOY;
    platform_info.mfg_country = PLATFORM_COUNTRY;
    platform_info.mfg_rev_major = PLATFORM_REV_MAJOR;
    platform_info.mfg_rev_minor = PLATFORM_REV_MINOR;
    platform_info.orientation = PLATFORM_ORIENTATION;      // used by PD only

    ids_r = ids_set_platform_info(IDS_INSTANCE, &platform_info);
    if (ids_check("ids_set_platform_info", ids_r)) return -1;

    return 0;
}

JNIEXPORT jint JNICALL Java_com_pd_set_platform_info(JNIEnv *env, jclass arg) {
    PDResult_t pd_r;
    PlatformInfo_t platform_info;

    strncpy(platform_info.model, PLATFORM_MODEL, sizeof(platform_info.model));
    platform_info.mfg_year = PLATFORM_YEAR;
    platform_info.mfg_woy = PLATFORM_WOY;
    platform_info.mfg_country = PLATFORM_COUNTRY;
    platform_info.mfg_rev_major = PLATFORM_REV_MAJOR;
    platform_info.mfg_rev_minor = PLATFORM_REV_MINOR;
    platform_info.orientation = PLATFORM_ORIENTATION;      // used by PD only

    pd_r = pd_set_platform_info(PD_INSTANCE, &platform_info);
    if (pd_check("pd_set_platform_info", pd_r)) return -1;

    return 0;
}

JNIEXPORT jint JNICALL Java_com_ids_set_date(JNIEnv *env, jclass arg) {
    IDSResult_t ids_r;
    struct tm* tdetail = get_time();

    ids_r = ids_set_date(IDS_INSTANCE, (1900 + tdetail->tm_year), tdetail->tm_mon, tdetail->tm_mday);
    if (ids_check("ids_set_date", ids_r)) return -1;

    return 0;
}

JNIEXPORT jint JNICALL Java_com_pd_set_date(JNIEnv *env, jclass arg) {
    PDResult_t pd_r;
    struct tm* tdetail = get_time();

    pd_r = pd_set_date(PD_INSTANCE, (1900 + tdetail->tm_year), tdetail->tm_mon, tdetail->tm_mday);
    if (pd_check("pd_set_date", pd_r)) return -1;

    return 0;
}

JNIEXPORT jint JNICALL Java_com_ids_set_stall_insert_count(JNIEnv *env, jclass arg) {
    IDSResult_t ids_r;

    ids_r = ids_set_stall_insert_count(IDS_INSTANCE, sIdsIdx, IDS_STALL_INSERT);
    if (ids_check("ids_set_stall_insert_count", ids_r)) return (-1);

    return 0;
}

static SupplyID_t supply_id;
static char SN[30] = "";

char *GetSupplyID() {
    // create SN string (storing in global)
    SN[0] = '\0';
    snprintf(SN, sizeof(SN), "%d_%d_%04d_%02d_%d_%02d_%02d_%02d_%d",
             (int)supply_id.mfg_site,
             (int)supply_id.mfg_line,
             (int)supply_id.mfg_year,
             (int)supply_id.mfg_woy,
             (int)supply_id.mfg_dow,
             (int)supply_id.mfg_hour,
             (int)supply_id.mfg_min,
             (int)supply_id.mfg_sec,
             (int)supply_id.mfg_pos);
    return SN;
}

JNIEXPORT jint JNICALL Java_com_ids_get_supply_status(JNIEnv *env, jclass arg) {
    if (ids_check("ids_get_supply_status", ids_get_supply_status(IDS_INSTANCE, sIdsIdx, &supply_status))) return (-1);
    if (supply_status.state != SUPPLY_SC_VALID) {
        LOGE("Supply state not valid: %d[0x%02x]\n", (int)supply_status.state, supply_status.status_bits);
//        return (-1);
    }

//    if (supply_status.state == SUPPLY_SC_VALID) {
    if (true) {
        if (ids_check("ids_get_supply_info", ids_get_supply_info(IDS_INSTANCE, sIdsIdx, &supply_info))) return (-1);
        if (ids_check("ids_get_supply_id", ids_get_supply_id(IDS_INSTANCE, sIdsIdx, &supply_id))) return (-1);

        LOGD("============= SupplyID =============\n");
        LOGD("supply_id.mfg_site = 0x%02X\n", supply_id.mfg_site);                   /**< Dry cartridge manufacture site. */
        LOGD("supply_id.mfg_line = 0x%02X\n", supply_id.mfg_line);                   /**< Dry cartridge manufacture line. */
        LOGD("supply_id.mfg_year = 0x%04X\n", supply_id.mfg_year);                   /**< Dry cartridge manufacture year (e.g. 2018). */
        LOGD("supply_id.mfg_woy = 0x%02X\n", supply_id.mfg_woy);                     /**< Dry cartridge manufacture week of year (1-52). */
        LOGD("supply_id.mfg_dow = 0x%02X\n", supply_id.mfg_dow);                     /**< Dry cartridge manufacture day of week (0-6 = Sunday-Saturday). */
        LOGD("supply_id.mfg_hour = 0x%02X\n", supply_id.mfg_hour);                   /**< Dry cartridge manufacture hour (0-23). */
        LOGD("supply_id.mfg_min = 0x%02X\n", supply_id.mfg_min);                     /**< Dry cartridge manufacture minute (0-59). */
        LOGD("supply_id.mfg_sec = 0x%02X\n", supply_id.mfg_sec);                     /**< Dry cartridge manufacture second (0-59). */
        LOGD("supply_id.mfg_pos = 0x%02X\n", supply_id.mfg_pos);                     /**< Dry cartridge manufacture position. */

        LOGD("============= SupplyInfo =============\n");
        LOGD("supply_info.mfg_site = 0x%02X\n", supply_info.mfg_site);               /**< Ink fill site. */
        LOGD("supply_info.mfg_line = 0x%02X\n", supply_info.mfg_line);               /**< Ink fill line. */
        LOGD("supply_info.mfg_year = 0x%04X\n", supply_info.mfg_year);               /**< Ink fill year (e.g. 2018). */
        LOGD("supply_info.mfg_woy = 0x%02X\n", supply_info.mfg_woy);                 /**< Ink fill week of year (1-52). */
        LOGD("supply_info.mfg_dow = 0x%02X\n", supply_info.mfg_dow);                 /**< Ink fill day of week (0-6 = Sunday-Saturday). */
        LOGD("supply_info.mfg_hour = 0x%02X\n", supply_info.mfg_hour);               /**< Ink fill hour (0-23). */
        LOGD("supply_info.mfg_min = 0x%02X\n", supply_info.mfg_min);                 /**< Ink fill minute (0-59). */
        LOGD("supply_info.mfg_sec = 0x%02X\n", supply_info.mfg_sec);                 /**< Ink fill second (0-59). */
        LOGD("supply_info.mfg_pos = 0x%02X\n", supply_info.mfg_pos);                 /**< Ink fill position. */
        LOGD("supply_info.sensor_gain = 0x%04X\n", supply_info.sensor_gain);         /**< PILS sensor gain (mV/PSI * 100). */
        LOGD("supply_info.ink_density = 0x%04X\n", supply_info.ink_density);         /**< Ink density (g/ml * 1000). */
        LOGD("supply_info.usable_vol = 0x%04X\n", supply_info.usable_vol);           /**< Usable ink volume (10ths of ml). */
        LOGD("supply_info.insert_count = 0x%02X\n", supply_info.insert_count);       /**< Insertion count for this cartridge. */
        LOGD("supply_info.ext_oem_id = 0x%02X\n", supply_info.ext_oem_id);           /**< Extended OEM ID. */
        LOGD("supply_info.hp_oem_designate = 0x%02X\n", supply_info.hp_oem_designate);   /**< HP/OEM ink designator. */
        LOGD("supply_info.formulator_id = 0x%02X\n", supply_info.formulator_id);     /**< Ink formulator ID. */
        LOGD("supply_info.ink_vehicle = 0x%02X\n", supply_info.ink_vehicle);         /**< Ink vehicle. */
        LOGD("supply_info.ink_family = 0x%02X\n", supply_info.ink_family);           /**< Ink family. */
        LOGD("supply_info.ink_member = 0x%04X\n", supply_info.ink_member);           /**< Ink family member. */
        LOGD("supply_info.ink_revision = 0x%02X\n", supply_info.ink_revision);       /**< Ink revision. */

        LOGD("============= SupplyStatus =============\n");
        LOGD("supply_status.state = 0x%02X\n", supply_status.state);                 /**< Non-zero indicates Out of ink. */
        LOGD("supply_status.status_bits = 0x%02X\n", supply_status.status_bits);     /**< Bits set to indicate various conditions */
        LOGD("supply_status.consumed_volume = 0x%04X\n", supply_status.consumed_volume); /**< Consumed ink volume (10ths of ml). */
    }

    return 0;
}

JNIEXPORT jstring JNICALL Java_com_ids_get_supply_status_info(JNIEnv *env, jclass arg) {
//    LOGD("ResetMCU\n");
//    ResetMCU(sIdsIdx);
//    LOGD("oem_shutdown\n");
//    oem_shutdown(IDS_INSTANCE);
//    usleep(10*1000);
//    LOGD("oem_init\n");
//    oem_init(IDS_INSTANCE);
//    usleep(10*1000);

    char retString[2048];
    char tmpString[96];

    memset(retString, 0x00, 2048);
    strcat(retString, "=== Supply ID ===");
    sprintf(tmpString, "supply_id.mfg_site = 0x%02X\n", supply_id.mfg_site);                   /**< Dry cartridge manufacture site. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_id.mfg_line = 0x%02X\n", supply_id.mfg_line);                   /**< Dry cartridge manufacture line. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_id.mfg_year = 0x%04X\n", supply_id.mfg_year);                   /**< Dry cartridge manufacture year (e.g. 2018). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_id.mfg_woy = 0x%02X\n", supply_id.mfg_woy);                     /**< Dry cartridge manufacture week of year (1-52). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_id.mfg_dow = 0x%02X\n", supply_id.mfg_dow);                     /**< Dry cartridge manufacture day of week (0-6 = Sunday-Saturday). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_id.mfg_hour = 0x%02X\n", supply_id.mfg_hour);                   /**< Dry cartridge manufacture hour (0-23). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_id.mfg_min = 0x%02X\n", supply_id.mfg_min);                     /**< Dry cartridge manufacture minute (0-59). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_id.mfg_sec = 0x%02X\n", supply_id.mfg_sec);                     /**< Dry cartridge manufacture second (0-59). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_id.mfg_pos = 0x%02X\n", supply_id.mfg_pos);                     /**< Dry cartridge manufacture position. */
    strcat(retString, tmpString);

    strcat(retString, "=== Supply Info ===");
    sprintf(tmpString, "supply_info.mfg_site = 0x%02X\n", supply_info.mfg_site);               /**< Ink fill site. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.mfg_line = 0x%02X\n", supply_info.mfg_line);               /**< Ink fill line. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.mfg_year = 0x%04X\n", supply_info.mfg_year);               /**< Ink fill year (e.g. 2018). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.mfg_woy = 0x%02X\n", supply_info.mfg_woy);                 /**< Ink fill week of year (1-52). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.mfg_dow = 0x%02X\n", supply_info.mfg_dow);                 /**< Ink fill day of week (0-6 = Sunday-Saturday). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.mfg_hour = 0x%02X\n", supply_info.mfg_hour);               /**< Ink fill hour (0-23). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.mfg_min = 0x%02X\n", supply_info.mfg_min);                 /**< Ink fill minute (0-59). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.mfg_sec = 0x%02X\n", supply_info.mfg_sec);                 /**< Ink fill second (0-59). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.mfg_pos = 0x%02X\n", supply_info.mfg_pos);                 /**< Ink fill position. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.sensor_gain = 0x%04X\n", supply_info.sensor_gain);         /**< PILS sensor gain (mV/PSI * 100). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.ink_density = 0x%04X\n", supply_info.ink_density);         /**< Ink density (g/ml * 1000). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.usable_vol = 0x%04X\n", supply_info.usable_vol);           /**< Usable ink volume (10ths of ml). */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.insert_count = 0x%02X\n", supply_info.insert_count);       /**< Insertion count for this cartridge. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.ext_oem_id = 0x%02X\n", supply_info.ext_oem_id);           /**< Extended OEM ID. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.hp_oem_designate = 0x%02X\n", supply_info.hp_oem_designate);   /**< HP/OEM ink designator. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.formulator_id = 0x%02X\n", supply_info.formulator_id);     /**< Ink formulator ID. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.ink_vehicle = 0x%02X\n", supply_info.ink_vehicle);         /**< Ink vehicle. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.ink_family = 0x%02X\n", supply_info.ink_family);           /**< Ink family. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.ink_member = 0x%04X\n", supply_info.ink_member);           /**< Ink family member. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_info.ink_revision = 0x%02X\n", supply_info.ink_revision);       /**< Ink revision. */
    strcat(retString, tmpString);

    strcat(retString, "=== Supply Status ===");
    sprintf(tmpString, "supply_status.state = 0x%02X\n", supply_status.state);                 /**< Non-zero indicates Out of ink. */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_status.status_bits = 0x%02X\n", supply_status.status_bits);     /**< Bits set to indicate various conditions */
    strcat(retString, tmpString);
    sprintf(tmpString, "supply_status.consumed_volume = 0x%04X\n", supply_status.consumed_volume); /**< Consumed ink volume (10ths of ml). */
    strcat(retString, tmpString);

    return (*env)->NewStringUTF(env, retString);
/*
    char strTemp[256];

    sprintf(strTemp,"ID = %s\nState = %d\nOut of Ink = %s\nAltered = %s\nExpired = %s\nFaulty = %s\nConsumed vol = %.1f\nUsable vol = %.1f\nSensor gain = %.1f\nInk density = %.1f",
            GetSupplyID(),
            supply_status.state,
            (supply_status.status_bits & STATUS_OOI ? "True" : "False"),
            (supply_status.status_bits & STATUS_ALTERED ? "True" : "False"),
            (supply_status.status_bits & STATUS_EXPIRED ? "True" : "False"),
            (supply_status.status_bits & STATUS_FAULTY ? "True" : "False"),
            supply_status.consumed_volume/10.0,
            supply_info.usable_vol/10.0,
            supply_info.sensor_gain / 100.0,
            supply_info.ink_density / 1000.0);

    return (*env)->NewStringUTF(env, strTemp);*/
}

JNIEXPORT jint JNICALL Java_com_pd_get_print_head_status(JNIEnv *env, jclass arg, jint penIndex) {
    PDResult_t pd_r;

    LOGI("pd_get_print_head_status PEN(%d) ....\n", penIndex);

    pd_r = pd_get_print_head_status(PD_INSTANCE, penIndex, &print_head_status);
// H.M.Wang 2024-11-6 取消该判断，这个是为开机时的初始化设计的，正常运行时执行该操作，会得到    print_head_status.print_head_state == PH_STATE_POWERED_ON，所以会报错
//    if (print_head_status.print_head_state != PH_STATE_PRESENT && print_head_status.print_head_state != PH_STATE_POWERED_OFF) {
//        LOGE("Print head state not valid. print_head_state=%d, print_head_error=%d\n", (int)print_head_status.print_head_state, (int)print_head_status.print_head_error);
//        return (-1);
//    }
// End of H.M.Wang 2024-11-6 取消该判断，这个是为开机时的初始化设计的，正常运行时执行该操作，会得到    print_head_status.print_head_state == PH_STATE_POWERED_ON，所以会报错

    RunningState[PEN0_STATE+penIndex] = STATE_VALID;
    if (print_head_status.print_head_state >= PH_STATE_NOT_PRESENT) {
        LOGE("Print head state[%d]\n", print_head_status.print_head_state);
        sprintf(ERR_STRING, "Print head state[%d]\n", print_head_status.print_head_state);
        RunningState[PEN0_STATE+penIndex] = STATE_INVALID;
        return (-1);
    }

    if (print_head_status.print_head_error != PH_NO_ERROR) {
        LOGE("Print head error = %s\n", ph_error_description(print_head_status.print_head_error));
        sprintf(ERR_STRING, "Print head error = [%d][%s]\n", print_head_status.print_head_error, ph_error_description(print_head_status.print_head_error));
        RunningState[PEN0_STATE+penIndex] = STATE_INVALID;
        return (-1);
    }

    LOGD("============= PrintHeadStatus =============\n");
    LOGD("print_head_state = 0x%02X\n", print_head_status.print_head_state);       /**< Printhead state */
    LOGD("print_head_error = 0x%02X\n", print_head_status.print_head_error);       /**< Printhead error code */
    LOGD("energy_calibrated = 0x%02X\n", print_head_status.energy_calibrated);     /**< Is the Printhead energy calibrated */
    LOGD("temp_calibrated = 0x%02X\n", print_head_status.temp_calibrated);         /**< Is the Printhead temeprature calibrated */
    LOGD("slot_a_purge_completed = 0x%02X\n", print_head_status.slot_a_purge_completed);         /**< Is purge completed for slot a */
    LOGD("slot_b_purge_completed = 0x%02X\n", print_head_status.slot_b_purge_completed);         /**< Is purge completed for slot b */
    LOGD("overdrive_warning = 0x%02X\n", print_head_status.overdrive_warning);     /**< Overdrive warning has occured after the last read of status */
    LOGD("overtemp_warning = 0x%02X\n", print_head_status.overtemp_warning);       /**< Overtemp warning has occured after the last read of status */
    LOGD("supplyexpired_warning = 0x%02X\n", print_head_status.supplyexpired_warning);           /**< Idsexpired warning has occured after the last read of status */

    return pd_r;
}

JNIEXPORT jstring JNICALL Java_com_pd_get_print_head_status_info(JNIEnv *env, jclass arg) {
    char strTemp[1024];

    sprintf(strTemp,
            "print_head_state = %d\nprint_head_error = %d\nenergy_calibrated = %d\ntemp_calibrated = %d\nslot_a_purge_completed = %d\nslot_b_purge_completed = %d\noverdrive_warning = %d\novertemp_warning = %d\nsupplyexpired_warning = %d\n",
            print_head_status.print_head_state,
            print_head_status.print_head_error,
            print_head_status.energy_calibrated,
            print_head_status.temp_calibrated,
            print_head_status.slot_a_purge_completed,
            print_head_status.slot_b_purge_completed,
            print_head_status.overdrive_warning,
            print_head_status.overtemp_warning,
            print_head_status.supplyexpired_warning);

    return (*env)->NewStringUTF(env, strTemp);
}

JNIEXPORT jint JNICALL Java_com_pd_sc_get_status(JNIEnv *env, jclass arg, jint penIndex) {
    LOGI("Enter %s (head = %d)", __FUNCTION__, penIndex);

    uint8_t pd_sc_result;
    if (pd_check_ph("pd_sc_get_status", pd_sc_get_status(PD_INSTANCE, penIndex, &pd_sc_status, &pd_sc_result), penIndex) || pd_sc_result != 0) {
        LOGE("pd_sc_get_status error\n");
        return (-1);
    }
    if (pd_check_ph("pd_sc_read_oem_field", pd_sc_read_oem_field(PD_INSTANCE, penIndex, PD_SC_OEM_RW_FIELD_2, &(pd_sc_status.purge_complete_mark_oem), &pd_sc_result), penIndex) || pd_sc_result != 0) {
        LOGE("pd_sc_read_oem_field error\n");
        return (-1);
    }

    LOGD("============= PDSmartCardStatus =============\n");
    LOGD("out_of_ink : %s\n", (pd_sc_status.out_of_ink ? "out of ink" : "Not out of ink"));     /**< Out of ink. Used only in the case of single-use printheads. 0 = Not out of ink, 1 = out of ink */
    LOGD("purge_complete_slot_a : %s\n", (pd_sc_status.purge_complete_slot_a ? "Purge completed" : "Purge not completed")); /**< Shipping fluid Purge complete for slot A. 0 = Purge not complete, 1 = Purge completed */
    LOGD("purge_complete_slot_b : %s\n", (pd_sc_status.purge_complete_slot_b ? "Purge completed" : "Purge not completed")); /**< Shipping fluid Purge complete for slot B. 0 = Purge not complete, 1 = Purge completed */
    LOGD("purge_complete_mark_oem : %d\n", pd_sc_status.purge_complete_mark_oem); /**< Purge completion mark written in OEM area. 1:SlotA done, 2:SlotB done, 3:Both done */
    LOGD("altered_ph_detected_slot_a : %s\n", (pd_sc_status.altered_ph_detected_slot_a ? "Altered printhead detected" : "Altered printhead not detected")); /**< Altered Printhead detected on slot A. 0 = Altered printhead not detected, 1 = Altered printhead detected */
    LOGD("altered_ph_detected_slot_b : %s\n", (pd_sc_status.altered_ph_detected_slot_b ? "Altered printhead detected" : "Altered printhead not detected")); /**< Altered Printhead detected on slot A. 0 = Altered printhead not detected, 1 = Altered printhead detected */
    LOGD("altered_supply_detected_slot_a : %s\n", (pd_sc_status.altered_supply_detected_slot_a ? "Altered supply detected" : "Altered supply not detected")); /**< Altered supply detected on slot A. 0 = Altered supply not detected, 1 = Altered supply detected */
    LOGD("altered_supply_detected_slot_b : %s\n", (pd_sc_status.altered_supply_detected_slot_b ? "Altered supply detected" : "Altered supply not detected")); /**< Altered supply detected on slot A. 0 = Altered supply not detected, 1 = Altered supply detected */
    LOGD("faulty_replace_immediately : %s\n", (pd_sc_status.faulty_replace_immediately ? "Faulty printhead replace immediately" : "OK"));     /**< Faulty printhead. 0 = OK, 1 = Faulty printhead replace immediately */
    LOGD("pen_short_detected_slot_a : %s\n", (pd_sc_status.pen_short_detected_slot_a ? "Pen short detected" : "No short")); /**< Pen short short for slot A. 0 = No short, 1 = Pen short detected */
    LOGD("pen_short_detected_slot_b : %s\n", (pd_sc_status.pen_short_detected_slot_b ? "Pen short detected" : "No short")); /**< Pen short short for slot B. 0 = No short, 1 = Pen short detected */
    LOGD("expired_supply_slot_a : %s\n", (pd_sc_status.expired_supply_slot_a ? "Expired supply" : "Not expired supply")); /**< Expired supply for slot A. 0 = Not expired supply, 1 = Expired supply */
    LOGD("expired_supply_slot_b : %s\n", (pd_sc_status.expired_supply_slot_b ? "Expired supply" : "Not expired supply")); /**< Expired supply for slot B. 0 = Not expired supply, 1 = Expired supply */
    LOGD("crtdg_insertion_count = 0x%02X\n", pd_sc_status.crtdg_insertion_count);       /**< Cartridge insertion count */
    LOGD("last_failure_code = 0x%02X\n", pd_sc_status.last_failure_code);       /**< Last failure code */

    return 0;
}

JNIEXPORT jstring JNICALL Java_com_pd_sc_get_status_info(JNIEnv *env, jclass arg) {
    char retString[1024];
    char tmpString[256];

    memset(retString, 0x00, 1024);
    sprintf(tmpString, "out_of_ink : %s\n", (pd_sc_status.out_of_ink ? "out of ink" : "Not out of ink"));     /**< Out of ink. Used only in the case of single-use printheads. 0 = Not out of ink, 1 = out of ink */
    strcat(retString, tmpString);
    sprintf(tmpString, "purge_complete_slot_a : %s\n", (pd_sc_status.purge_complete_slot_a ? "Purge completed" : "Purge not completed")); /**< Shipping fluid Purge complete for slot A. 0 = Purge not complete, 1 = Purge completed */
    strcat(retString, tmpString);
    sprintf(tmpString, "purge_complete_slot_b : %s\n", (pd_sc_status.purge_complete_slot_b ? "Purge completed" : "Purge not completed")); /**< Shipping fluid Purge complete for slot B. 0 = Purge not complete, 1 = Purge completed */
    strcat(retString, tmpString);
    sprintf(tmpString, "purge_complete_mark_oem : %d\n", pd_sc_status.purge_complete_mark_oem); /**< Purge completion mark written in OEM area. 1:SlotA done, 2:SlotB done, 3:Both done */
    strcat(retString, tmpString);
    sprintf(tmpString, "altered_ph_detected_slot_a : %s\n", (pd_sc_status.altered_ph_detected_slot_a ? "Altered printhead detected" : "Altered printhead not detected")); /**< Altered Printhead detected on slot A. 0 = Altered printhead not detected, 1 = Altered printhead detected */
    strcat(retString, tmpString);
    sprintf(tmpString, "altered_ph_detected_slot_b : %s\n", (pd_sc_status.altered_ph_detected_slot_b ? "Altered printhead detected" : "Altered printhead not detected")); /**< Altered Printhead detected on slot A. 0 = Altered printhead not detected, 1 = Altered printhead detected */
    strcat(retString, tmpString);
    sprintf(tmpString, "altered_supply_detected_slot_a : %s\n", (pd_sc_status.altered_supply_detected_slot_a ? "Altered supply detected" : "Altered supply not detected")); /**< Altered supply detected on slot A. 0 = Altered supply not detected, 1 = Altered supply detected */
    strcat(retString, tmpString);
    sprintf(tmpString, "altered_supply_detected_slot_b : %s\n", (pd_sc_status.altered_supply_detected_slot_b ? "Altered supply detected" : "Altered supply not detected")); /**< Altered supply detected on slot A. 0 = Altered supply not detected, 1 = Altered supply detected */
    strcat(retString, tmpString);
    sprintf(tmpString, "faulty_replace_immediately : %s\n", (pd_sc_status.faulty_replace_immediately ? "Faulty printhead replace immediately" : "OK"));     /**< Faulty printhead. 0 = OK, 1 = Faulty printhead replace immediately */
    strcat(retString, tmpString);
    sprintf(tmpString, "pen_short_detected_slot_a : %s\n", (pd_sc_status.pen_short_detected_slot_a ? "Pen short detected" : "No short")); /**< Pen short short for slot A. 0 = No short, 1 = Pen short detected */
    strcat(retString, tmpString);
    sprintf(tmpString, "pen_short_detected_slot_b : %s\n", (pd_sc_status.pen_short_detected_slot_b ? "Pen short detected" : "No short")); /**< Pen short short for slot B. 0 = No short, 1 = Pen short detected */
    strcat(retString, tmpString);
    sprintf(tmpString, "expired_supply_slot_a : %s\n", (pd_sc_status.expired_supply_slot_a ? "Expired supply" : "Not expired supply")); /**< Expired supply for slot A. 0 = Not expired supply, 1 = Expired supply */
    strcat(retString, tmpString);
    sprintf(tmpString, "expired_supply_slot_b : %s\n", (pd_sc_status.expired_supply_slot_b ? "Expired supply" : "Not expired supply")); /**< Expired supply for slot B. 0 = Not expired supply, 1 = Expired supply */
    strcat(retString, tmpString);
    sprintf(tmpString, "crtdg_insertion_count = 0x%02X\n", pd_sc_status.crtdg_insertion_count);       /**< Cartridge insertion count */
    strcat(retString, tmpString);
    sprintf(tmpString, "last_failure_code = 0x%02X\n", pd_sc_status.last_failure_code);       /**< Last failure code */
    strcat(retString, tmpString);

    return (*env)->NewStringUTF(env, retString);

/*    char strTemp[1024];

    sprintf(strTemp,
            "Slot A = %s\nSlot B = %s\nOEM Purge Mark - %d (1:SlotA done; 2:SlotB done; 3:Both done)\nFaulty = %s",
            (pd_sc_status.purge_complete_slot_a ? "Purge Complete" : "Not Purged"),
            (pd_sc_status.purge_complete_slot_b ? "Purge Complete" : "Not Purged"),
            pd_sc_status.purge_complete_mark_oem,
            (pd_sc_status.faulty_replace_immediately ? "True" : "False"));

    return (*env)->NewStringUTF(env, strTemp);*/
}

JNIEXPORT jint JNICALL Java_com_pd_sc_get_info(JNIEnv *env, jclass arg, jint penIndex) {
    PDResult_t pd_r;

    uint8_t pd_sc_result;
    if (pd_check_ph("pd_sc_get_info", pd_sc_get_info(PD_INSTANCE, penIndex, &pd_sc_info, &pd_sc_result), penIndex) || pd_sc_result != 0) {
        LOGE("pd_sc_get_info error\n");
        return (-1);
    }

    LOGD("============= PDSmartCardInfo =============\n");
    LOGD("max_usable_slot_volume = 0x%04X\n", pd_sc_info.max_usable_slot_volume);           /**< Usable volume per slot in ml */
    LOGD("column_spacing_slota_ldw = 0x%02X\n", pd_sc_info.column_spacing_slota_ldw);       /**< column-to-column spacing in 1/2400th of an inch */
    LOGD("column_spacing_slota_hdw = 0x%02X\n", pd_sc_info.column_spacing_slota_hdw);       /**< column-to-column spacing in 1/2400th of an inch */
    LOGD("column_spacing_slotb_ldw = 0x%02X\n", pd_sc_info.column_spacing_slotb_ldw);       /**< column-to-column spacing in 1/2400th of an inch */
    LOGD("column_spacing_slotb_hdw = 0x%02X\n", pd_sc_info.column_spacing_slotb_hdw);       /**< column-to-column spacing in 1/2400th of an inch */
    LOGD("pen_serial_num1 = 0x%08X\n", pd_sc_info.pen_serial_num1);                         /**< Pen serial number 1 */
    LOGD("pen_serial_num2 = 0x%08X\n", pd_sc_info.pen_serial_num2);                         /**< Pen serial number 2 */

    LOGD("ctrdg_fill_site_id = 0x%02X\n", pd_sc_info.ctrdg_fill_site_id);                   /**< Cartridge Fill manufacturer location identifier. */
    LOGD("ctrdg_fill_line = 0x%02X\n", pd_sc_info.ctrdg_fill_line);                         /**< Cartridge Fill manufacturer line identifier */
    LOGD("ctrdg_fill_year = 0x%04X\n", pd_sc_info.ctrdg_fill_year);                         /**< Cartridge Fill year (e.g. 2018). */
    LOGD("ctrdg_fill_woy = 0x%02X\n", pd_sc_info.ctrdg_fill_woy);                           /**< Cartridge Fill week of the year (1-52). */
    LOGD("ctrdg_fill_dow = 0x%02X\n", pd_sc_info.ctrdg_fill_dow);                           /**< Cartridge Fill day of week (0-6 = Sunday-Saturday). */
    LOGD("ctrdg_fill_hour = 0x%02X\n", pd_sc_info.ctrdg_fill_hour);                         /**< Cartridge Fill hour of day. */
    LOGD("ctrdg_fill_min = 0x%02X\n", pd_sc_info.ctrdg_fill_min);                           /**< Cartridge Fill minute of hour. */
    LOGD("ctrdg_fill_sec = 0x%02X\n", pd_sc_info.ctrdg_fill_sec);                           /**< Cartridge Fill second of minute. */
    LOGD("ctrdg_fill_procpos = 0x%02X\n", pd_sc_info.ctrdg_fill_procpos);                   /**< Cartridge Fill tooling process position. */

    LOGD("ink_formulator_id_slota = 0x%02X\n", pd_sc_info.ink_formulator_id_slota);         /**< Cartridge Fill tooling process position. */
    LOGD("ink_vehicle_slota = 0x%02X\n", pd_sc_info.ink_vehicle_slota);                     /**< ink vehicle type. */
    LOGD("ink_family_slota = 0x%04X\n", pd_sc_info.ink_family_slota);                       /**< Ink formulator ID. */
    LOGD("ink_family_member_slota = 0x%04X\n", pd_sc_info.ink_family_member_slota);         /**< Ink family member. */
    LOGD("ink_revision_slota = 0x%02X\n", pd_sc_info.ink_revision_slota);                   /**< Ink revision number. */
    LOGD("ink_formulator_id_slotb = 0x%02X\n", pd_sc_info.ink_formulator_id_slotb);         /**< Cartridge Fill tooling process position. */
    LOGD("ink_vehicle_slotb = 0x%02X\n", pd_sc_info.ink_vechicle_slotb);                     /**< ink vehicle type. */
    LOGD("ink_family_slotb = 0x%04X\n", pd_sc_info.ink_family_slotb);                       /**< Ink formulator ID. */
    LOGD("ink_family_member_slotb = 0x%04X\n", pd_sc_info.ink_family_member_slotb);         /**< Ink family member. */
    LOGD("ink_revision_slotb = 0x%02X\n", pd_sc_info.ink_revision_slotb);                   /**< Ink revision number. */

    LOGD("ink_drop_wt_slota_hi = 0x%02X\n", pd_sc_info.ink_drop_wt_slota_hi);               /**< Drop weight(ng) of High Drop Weight Nozzles in Slot A */
    LOGD("ink_drop_wt_slota_lo = 0x%02X\n", pd_sc_info.ink_drop_wt_slota_lo);               /**< Drop weight(ng) of Low Drop Weight Nozzles in Slot A */
    LOGD("ink_drop_wt_slotb_hi = 0x%02X\n", pd_sc_info.ink_drop_wt_slotb_hi);               /**< Drop weight(ng) of High Drop Weight Nozzles in Slot B */
    LOGD("ink_drop_wt_slotb_lo = 0x%02X\n", pd_sc_info.ink_drop_wt_slotb_lo);               /**< Drop weight(ng) of Low Drop Weight Nozzles in Slot B */
    LOGD("ink_density_slota = %f\n", pd_sc_info.ink_density_slota);                         /**< Ink density in g/ml */
    LOGD("ink_density_slotb = %f\n", pd_sc_info.ink_density_slotb);                         /**< Ink density in g/ml */
    LOGD("shelf_life_weeks = 0x%02X\n", pd_sc_info.shelf_life_weeks);                       /**< Shelf life of ink in weeks from the time of cartrdige fill */
    LOGD("shelf_life_days = 0x%02X\n", pd_sc_info.shelf_life_days);                         /**< Shelf life of ink in days from the time of cartrdige fill */
    LOGD("installed_life_weeks = 0x%02X\n", pd_sc_info.installed_life_weeks);               /**< Installed life of the cartridge in weeks from the time it was first installed in the printer */
    LOGD("installed_life_days = 0x%02X\n", pd_sc_info.installed_life_days);                 /**< Installed life of the cartridge in days from the time it was first installed in the printer */
    LOGD("vert_print_usable_ink_wt_slota = %f\n", pd_sc_info.vert_print_usable_ink_wt_slota); /**< Usable ink weight in grams when printing vertically (single-use) */
    LOGD("horz_print_usable_ink_wt_slota = %f\n", pd_sc_info.horz_print_usable_ink_wt_slota); /**< Usable ink weight in grams when printing horizonally (single-use) */
    LOGD("vert_print_usable_ink_wt_slotb = %f\n", pd_sc_info.vert_print_usable_ink_wt_slotb); /**< Usable ink weight in grams when printing vertically (single-use) */
    LOGD("horz_print_usable_ink_wt_slotb = %f\n", pd_sc_info.horz_print_usable_ink_wt_slotb); /**< Usable ink weight in grams when printing horizonally (single-use) */

    LOGD("operating_temp = 0x%02X\n", pd_sc_info.operating_temp);                             /**< Operating temperature */
    LOGD("high_temp_warning = 0x%02X\n", pd_sc_info.high_temp_warning);                       /**< Warning temperature */
    LOGD("max_firing_freq = 0x%02X\n", pd_sc_info.max_firing_freq);                           /**< Maximum firing frequency (KHz) */
    LOGD("oe_override_percent_slota = 0x%02X\n", pd_sc_info.oe_override_percent_slota);       /**< Over energy percent */
    LOGD("oe_override_percent_slotb = 0x%02X\n", pd_sc_info.oe_override_percent_slotb);       /**< Over energy percent */
    LOGD("volt_offset_override_percent = 0x%02X\n", pd_sc_info.volt_offset_override_percent); /**< Voltage offset override percent */
    LOGD("operating_temp_ovrride = 0x%02X\n", pd_sc_info.operating_temp_ovrride);             /**< Operating Temperature override */
    LOGD("shf_present_slota = 0x%02X\n", pd_sc_info.shf_present_slota);                       /**< "1" if this printhead was shipped with shipping fluid */
    LOGD("shf_present_slotb = 0x%02X\n", pd_sc_info.shf_present_slotb);                       /**< "1" if this printhead was shipped with shipping fluid */

    LOGD("first_platform_mfg_year = 0x%04X\n", pd_sc_info.first_platform_mfg_year);           /**< Printer platform manufacture year (e.g. 2018) in which this cartrdige was first installed. */
    LOGD("first_platform_mfg_woy = 0x%02X\n", pd_sc_info.first_platform_mfg_woy);             /**< Printer platform manufacture week of year (1-52) in which this cartrdige was first installed. */
    LOGD("first_platform_mfg_country = 0x%02X\n", pd_sc_info.first_platform_mfg_country);     /**< Printer platform country of manufacture in which this cartrdige was first installed. */
    LOGD("first_platform_fw_rev_major = 0x%02X\n", pd_sc_info.first_platform_fw_rev_major);   /**< Printer platform FW major revision into which this cartrdige was first installed */
    LOGD("first_platform_fw_rev_minor = 0x%02X\n", pd_sc_info.first_platform_fw_rev_minor);   /**< Printer platform FW major revision into which this cartrdige was first installed */

    /* Check the data type */
    LOGD("first_install_ctrdg_count = 0x%02X\n", pd_sc_info.first_install_ctrdg_count);       /**< number of unique cartridges used on the print platform */
    LOGD("ctrdg_first_install_year = 0x%04X\n", pd_sc_info.ctrdg_first_install_year);         /**< Year (e.g.2018) in which this cartridge was first installed in a printer platform */
    LOGD("ctrdg_first_install_woy = 0x%02X\n", pd_sc_info.ctrdg_first_install_woy);           /**< Week of year (1-52) in which this cartridge was first installed in a printer platform */
    LOGD("ctrdg_first_install_dow = 0x%02X\n", pd_sc_info.ctrdg_first_install_dow);           /**< Day of week (0-6 = Sunday-Saturday) this cartridge was first installed in a printer platform */
    LOGD("ilg_resolution = 0x%02X\n", pd_sc_info.ilg_resolution);                             /**< Ink Level Gauge Resolution */

    /* Check data type */
    LOGD("ph_orientation = 0x%02X\n", pd_sc_info.ph_orientation);       /**< PH Orientation. 0=Vertical, 1=Horizontal */
    LOGD("post_purged_ink_family_member_slota = 0x%04X\n", pd_sc_info.post_purged_ink_family_member_slota); /**< Post purged ink family member on slot a */
    LOGD("post_purged_ink_family_member_slotb = 0x%04X\n", pd_sc_info.post_purged_ink_family_member_slotb); /**< Post purged ink family member on slot b */
    LOGD("ext_oem_id = 0x%02X\n", pd_sc_info.ext_oem_id);       /**< Extended OEM ID */
    LOGD("single_use = 0x%02X\n", pd_sc_info.single_use);       /**< 0=Single use, 1=Bulk use */
    LOGD("hp_or_oem_ink_designator_slota = 0x%02X\n", pd_sc_info.hp_or_oem_ink_designator_slota);   /**< 0=OEM Ink, 1=HP Ink */
    LOGD("hp_or_oem_ink_designator_slotb = 0x%02X\n", pd_sc_info.hp_or_oem_ink_designator_slotb);   /**< 0=OEM Ink, 1=HP Ink */
    LOGD("regionalization_id = 0x%02X\n", pd_sc_info.regionalization_id);                     /**< Region where this cartridge will be accepted by the printer. */

    LOGD("drop_weight_cfg_slota = 0x%02X\n", pd_sc_info.drop_weight_cfg_slota);               /**< 0=Single drop weight, 1=Dual drop weight */
    LOGD("nozzle_density_cfg_slota = 0x%02X\n", pd_sc_info.nozzle_density_cfg_slota);         /**< Dots per inch. 0=2400, 1=1200, 2=600, 3=300 */
    LOGD("drop_weight_cfg_slotb = 0x%02X\n", pd_sc_info.drop_weight_cfg_slotb);               /**< 0=Single drop weight, 1=Dual drop weight */
    LOGD("nozzle_density_cfg_slotb = 0x%02X\n", pd_sc_info.nozzle_density_cfg_slotb);         /**< Dots per inch. 0=2400, 1=1200, 2=600, 3=300 */

    LOGD("platform_id = [%s]\n", pd_sc_info.platform_id);                                     /**< 12-character Platform ID string */
    LOGD("trademark_string = [%s]\n", pd_sc_info.trademark_string);                           /**< 5-character trademark string */
    LOGD("ctrdg_reorder_part_num = [%s]\n", pd_sc_info.ctrdg_reorder_part_num);               /**< 12-character reorder part number string */

    return 0;
}

JNIEXPORT jstring JNICALL Java_com_pd_sc_get_info_info(JNIEnv *env, jclass arg) {
    char retString[3072];
    char tmpString[256];

    memset(retString, 0x00, 3072);
    strcat(retString, "=== PD SmartCard Info ===");
    sprintf(tmpString, "max_usable_slot_volume = 0x%04X\n", pd_sc_info.max_usable_slot_volume);           /**< Usable volume per slot in ml */
    strcat(retString, tmpString);
    sprintf(tmpString, "column_spacing_slota_ldw = 0x%02X\n", pd_sc_info.column_spacing_slota_ldw);       /**< column-to-column spacing in 1/2400th of an inch */
    strcat(retString, tmpString);
    sprintf(tmpString, "column_spacing_slota_hdw = 0x%02X\n", pd_sc_info.column_spacing_slota_hdw);       /**< column-to-column spacing in 1/2400th of an inch */
    strcat(retString, tmpString);
    sprintf(tmpString, "column_spacing_slotb_ldw = 0x%02X\n", pd_sc_info.column_spacing_slotb_ldw);       /**< column-to-column spacing in 1/2400th of an inch */
    strcat(retString, tmpString);
    sprintf(tmpString, "column_spacing_slotb_hdw = 0x%02X\n", pd_sc_info.column_spacing_slotb_hdw);       /**< column-to-column spacing in 1/2400th of an inch */
    strcat(retString, tmpString);
    sprintf(tmpString, "pen_serial_num1 = 0x%08X\n", pd_sc_info.pen_serial_num1);                         /**< Pen serial number 1 */
    strcat(retString, tmpString);
    sprintf(tmpString, "pen_serial_num2 = 0x%08X\n", pd_sc_info.pen_serial_num2);                         /**< Pen serial number 2 */
    strcat(retString, tmpString);

    sprintf(tmpString, "ctrdg_fill_site_id = 0x%02X\n", pd_sc_info.ctrdg_fill_site_id);                   /**< Cartridge Fill manufacturer location identifier. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_fill_line = 0x%02X\n", pd_sc_info.ctrdg_fill_line);                         /**< Cartridge Fill manufacturer line identifier */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_fill_year = 0x%04X\n", pd_sc_info.ctrdg_fill_year);                         /**< Cartridge Fill year (e.g. 2018). */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_fill_woy = 0x%02X\n", pd_sc_info.ctrdg_fill_woy);                           /**< Cartridge Fill week of the year (1-52). */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_fill_dow = 0x%02X\n", pd_sc_info.ctrdg_fill_dow);                           /**< Cartridge Fill day of week (0-6 = Sunday-Saturday). */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_fill_hour = 0x%02X\n", pd_sc_info.ctrdg_fill_hour);                         /**< Cartridge Fill hour of day. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_fill_min = 0x%02X\n", pd_sc_info.ctrdg_fill_min);                           /**< Cartridge Fill minute of hour. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_fill_sec = 0x%02X\n", pd_sc_info.ctrdg_fill_sec);                           /**< Cartridge Fill second of minute. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_fill_procpos = 0x%02X\n", pd_sc_info.ctrdg_fill_procpos);                   /**< Cartridge Fill tooling process position. */
    strcat(retString, tmpString);

    sprintf(tmpString, "ink_formulator_id_slota = 0x%02X\n", pd_sc_info.ink_formulator_id_slota);         /**< Cartridge Fill tooling process position. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_vehicle_slota = 0x%02X\n", pd_sc_info.ink_vehicle_slota);                     /**< ink vehicle type. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_family_slota = 0x%04X\n", pd_sc_info.ink_family_slota);                       /**< Ink formulator ID. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_family_member_slota = 0x%04X\n", pd_sc_info.ink_family_member_slota);         /**< Ink family member. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_revision_slota = 0x%02X\n", pd_sc_info.ink_revision_slota);                   /**< Ink revision number. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_formulator_id_slotb = 0x%02X\n", pd_sc_info.ink_formulator_id_slotb);         /**< Cartridge Fill tooling process position. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_vehicle_slotb = 0x%02X\n", pd_sc_info.ink_vechicle_slotb);                     /**< ink vehicle type. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_family_slotb = 0x%04X\n", pd_sc_info.ink_family_slotb);                       /**< Ink formulator ID. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_family_member_slotb = 0x%04X\n", pd_sc_info.ink_family_member_slotb);         /**< Ink family member. */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_revision_slotb = 0x%02X\n", pd_sc_info.ink_revision_slotb);                   /**< Ink revision number. */
    strcat(retString, tmpString);

    sprintf(tmpString, "ink_drop_wt_slota_hi = 0x%02X\n", pd_sc_info.ink_drop_wt_slota_hi);               /**< Drop weight(ng) of High Drop Weight Nozzles in Slot A */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_drop_wt_slota_lo = 0x%02X\n", pd_sc_info.ink_drop_wt_slota_lo);               /**< Drop weight(ng) of Low Drop Weight Nozzles in Slot A */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_drop_wt_slotb_hi = 0x%02X\n", pd_sc_info.ink_drop_wt_slotb_hi);               /**< Drop weight(ng) of High Drop Weight Nozzles in Slot B */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_drop_wt_slotb_lo = 0x%02X\n", pd_sc_info.ink_drop_wt_slotb_lo);               /**< Drop weight(ng) of Low Drop Weight Nozzles in Slot B */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_density_slota = %f\n", pd_sc_info.ink_density_slota);                         /**< Ink density in g/ml */
    strcat(retString, tmpString);
    sprintf(tmpString, "ink_density_slotb = %f\n", pd_sc_info.ink_density_slotb);                         /**< Ink density in g/ml */
    strcat(retString, tmpString);
    sprintf(tmpString, "shelf_life_weeks = 0x%02X\n", pd_sc_info.shelf_life_weeks);                       /**< Shelf life of ink in weeks from the time of cartrdige fill */
    strcat(retString, tmpString);
    sprintf(tmpString, "shelf_life_days = 0x%02X\n", pd_sc_info.shelf_life_days);                         /**< Shelf life of ink in days from the time of cartrdige fill */
    strcat(retString, tmpString);
    sprintf(tmpString, "installed_life_weeks = 0x%02X\n", pd_sc_info.installed_life_weeks);               /**< Installed life of the cartridge in weeks from the time it was first installed in the printer */
    strcat(retString, tmpString);
    sprintf(tmpString, "installed_life_days = 0x%02X\n", pd_sc_info.installed_life_days);                 /**< Installed life of the cartridge in days from the time it was first installed in the printer */
    strcat(retString, tmpString);
    sprintf(tmpString, "vert_print_usable_ink_wt_slota = %f\n", pd_sc_info.vert_print_usable_ink_wt_slota); /**< Usable ink weight in grams when printing vertically (single-use) */
    strcat(retString, tmpString);
    sprintf(tmpString, "horz_print_usable_ink_wt_slota = %f\n", pd_sc_info.horz_print_usable_ink_wt_slota); /**< Usable ink weight in grams when printing horizonally (single-use) */
    strcat(retString, tmpString);
    sprintf(tmpString, "vert_print_usable_ink_wt_slotb = %f\n", pd_sc_info.vert_print_usable_ink_wt_slotb); /**< Usable ink weight in grams when printing vertically (single-use) */
    strcat(retString, tmpString);
    sprintf(tmpString, "horz_print_usable_ink_wt_slotb = %f\n", pd_sc_info.horz_print_usable_ink_wt_slotb); /**< Usable ink weight in grams when printing horizonally (single-use) */
    strcat(retString, tmpString);

    sprintf(tmpString, "operating_temp = 0x%02X\n", pd_sc_info.operating_temp);                             /**< Operating temperature */
    strcat(retString, tmpString);
    sprintf(tmpString, "high_temp_warning = 0x%02X\n", pd_sc_info.high_temp_warning);                       /**< Warning temperature */
    strcat(retString, tmpString);
    sprintf(tmpString, "max_firing_freq = 0x%02X\n", pd_sc_info.max_firing_freq);                           /**< Maximum firing frequency (KHz) */
    strcat(retString, tmpString);
    sprintf(tmpString, "oe_override_percent_slota = 0x%02X\n", pd_sc_info.oe_override_percent_slota);       /**< Over energy percent */
    strcat(retString, tmpString);
    sprintf(tmpString, "oe_override_percent_slotb = 0x%02X\n", pd_sc_info.oe_override_percent_slotb);       /**< Over energy percent */
    strcat(retString, tmpString);
    sprintf(tmpString, "volt_offset_override_percent = 0x%02X\n", pd_sc_info.volt_offset_override_percent); /**< Voltage offset override percent */
    strcat(retString, tmpString);
    sprintf(tmpString, "operating_temp_ovrride = 0x%02X\n", pd_sc_info.operating_temp_ovrride);             /**< Operating Temperature override */
    strcat(retString, tmpString);
    sprintf(tmpString, "shf_present_slota = 0x%02X\n", pd_sc_info.shf_present_slota);                       /**< "1" if this printhead was shipped with shipping fluid */
    strcat(retString, tmpString);
    sprintf(tmpString, "shf_present_slotb = 0x%02X\n", pd_sc_info.shf_present_slotb);                       /**< "1" if this printhead was shipped with shipping fluid */
    strcat(retString, tmpString);

    sprintf(tmpString, "first_platform_mfg_year = 0x%04X\n", pd_sc_info.first_platform_mfg_year);           /**< Printer platform manufacture year (e.g. 2018) in which this cartrdige was first installed. */
    strcat(retString, tmpString);
    sprintf(tmpString, "first_platform_mfg_woy = 0x%02X\n", pd_sc_info.first_platform_mfg_woy);             /**< Printer platform manufacture week of year (1-52) in which this cartrdige was first installed. */
    strcat(retString, tmpString);
    sprintf(tmpString, "first_platform_mfg_country = 0x%02X\n", pd_sc_info.first_platform_mfg_country);     /**< Printer platform country of manufacture in which this cartrdige was first installed. */
    strcat(retString, tmpString);
    sprintf(tmpString, "first_platform_fw_rev_major = 0x%02X\n", pd_sc_info.first_platform_fw_rev_major);   /**< Printer platform FW major revision into which this cartrdige was first installed */
    strcat(retString, tmpString);
    sprintf(tmpString, "first_platform_fw_rev_minor = 0x%02X\n", pd_sc_info.first_platform_fw_rev_minor);   /**< Printer platform FW major revision into which this cartrdige was first installed */
    strcat(retString, tmpString);

    /* Check the data type */
    sprintf(tmpString, "first_install_ctrdg_count = 0x%02X\n", pd_sc_info.first_install_ctrdg_count);       /**< number of unique cartridges used on the print platform */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_first_install_year = 0x%04X\n", pd_sc_info.ctrdg_first_install_year);         /**< Year (e.g.2018) in which this cartridge was first installed in a printer platform */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_first_install_woy = 0x%02X\n", pd_sc_info.ctrdg_first_install_woy);           /**< Week of year (1-52) in which this cartridge was first installed in a printer platform */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_first_install_dow = 0x%02X\n", pd_sc_info.ctrdg_first_install_dow);           /**< Day of week (0-6 = Sunday-Saturday) this cartridge was first installed in a printer platform */
    strcat(retString, tmpString);
    sprintf(tmpString, "ilg_resolution = 0x%02X\n", pd_sc_info.ilg_resolution);                             /**< Ink Level Gauge Resolution */
    strcat(retString, tmpString);

    /* Check data type */
    sprintf(tmpString, "ph_orientation = 0x%02X\n", pd_sc_info.ph_orientation);       /**< PH Orientation. 0=Vertical, 1=Horizontal */
    strcat(retString, tmpString);
    sprintf(tmpString, "post_purged_ink_family_member_slota = 0x%04X\n", pd_sc_info.post_purged_ink_family_member_slota); /**< Post purged ink family member on slot a */
    strcat(retString, tmpString);
    sprintf(tmpString, "post_purged_ink_family_member_slotb = 0x%04X\n", pd_sc_info.post_purged_ink_family_member_slotb); /**< Post purged ink family member on slot b */
    strcat(retString, tmpString);
    sprintf(tmpString, "ext_oem_id = 0x%02X\n", pd_sc_info.ext_oem_id);       /**< Extended OEM ID */
    strcat(retString, tmpString);
    sprintf(tmpString, "single_use = 0x%02X\n", pd_sc_info.single_use);       /**< 0=Single use, 1=Bulk use */
    strcat(retString, tmpString);
    sprintf(tmpString, "hp_or_oem_ink_designator_slota = 0x%02X\n", pd_sc_info.hp_or_oem_ink_designator_slota);   /**< 0=OEM Ink, 1=HP Ink */
    strcat(retString, tmpString);
    sprintf(tmpString, "hp_or_oem_ink_designator_slotb = 0x%02X\n", pd_sc_info.hp_or_oem_ink_designator_slotb);   /**< 0=OEM Ink, 1=HP Ink */
    strcat(retString, tmpString);
    sprintf(tmpString, "regionalization_id = 0x%02X\n", pd_sc_info.regionalization_id);                     /**< Region where this cartridge will be accepted by the printer. */
    strcat(retString, tmpString);

    sprintf(tmpString, "drop_weight_cfg_slota = 0x%02X\n", pd_sc_info.drop_weight_cfg_slota);               /**< 0=Single drop weight, 1=Dual drop weight */
    strcat(retString, tmpString);
    sprintf(tmpString, "nozzle_density_cfg_slota = 0x%02X\n", pd_sc_info.nozzle_density_cfg_slota);         /**< Dots per inch. 0=2400, 1=1200, 2=600, 3=300 */
    strcat(retString, tmpString);
    sprintf(tmpString, "drop_weight_cfg_slotb = 0x%02X\n", pd_sc_info.drop_weight_cfg_slotb);               /**< 0=Single drop weight, 1=Dual drop weight */
    strcat(retString, tmpString);
    sprintf(tmpString, "nozzle_density_cfg_slotb = 0x%02X\n", pd_sc_info.nozzle_density_cfg_slotb);         /**< Dots per inch. 0=2400, 1=1200, 2=600, 3=300 */
    strcat(retString, tmpString);

    sprintf(tmpString, "platform_id = [%s]\n", pd_sc_info.platform_id);                                     /**< 12-character Platform ID string */
    strcat(retString, tmpString);
    sprintf(tmpString, "trademark_string = [%s]\n", pd_sc_info.trademark_string);                           /**< 5-character trademark string */
    strcat(retString, tmpString);
    sprintf(tmpString, "ctrdg_reorder_part_num = [%s]\n", pd_sc_info.ctrdg_reorder_part_num);               /**< 12-character reorder part number string */
    strcat(retString, tmpString);

    return (*env)->NewStringUTF(env, retString);

/*    char strTemp[1024];

    sprintf(strTemp,
            "ID = %d_%d_%d_%d_%d_%d_%d_%d_%d",
            pd_sc_info.ctrdg_fill_site_id,
            pd_sc_info.ctrdg_fill_line,
            pd_sc_info.ctrdg_fill_year,
            pd_sc_info.ctrdg_fill_woy,
            pd_sc_info.ctrdg_fill_dow,
            pd_sc_info.ctrdg_fill_hour,
            pd_sc_info.ctrdg_fill_min,
            pd_sc_info.ctrdg_fill_sec,
            pd_sc_info.ctrdg_fill_procpos);

    return (*env)->NewStringUTF(env, strTemp);
*/
}

JNIEXPORT jint JNICALL Java_com_DeletePairing(JNIEnv *env, jclass arg) {
    if (DeletePairing()) {
        LOGE("DeletePairing failed!\n");
        return (-1);
    }
    return 0;
}

JNIEXPORT jint JNICALL Java_com_DoPairing(JNIEnv *env, jclass arg) {
    if (DoPairing(sIdsIdx, PenArg)) {
        LOGE("DoPairing failed!\n");
        return (-1);
    };
    return 0;
}

JNIEXPORT jint JNICALL Java_com_DoOverrides(JNIEnv *env, jclass arg) {
    if (DoOverrides(sIdsIdx, PenArg)) {
        LOGE("DoOverrides failed!\n");
        return (-1);
    }
    return 0;
}

JNIEXPORT jint JNICALL Java_com_Pressurize(JNIEnv *env, jclass arg, jboolean async) {
    return CmdPressurize(async);
}

JNIEXPORT jint JNICALL Java_com_SetPressurePSI(JNIEnv *env, jclass arg, jfloat psi) {
    SUPPLY_PRESSURE = psi;
    PRESSURE_OK_LINE = 0.73 * psi;
    return 0;
}

JNIEXPORT jstring JNICALL Java_com_getPressurizedValue(JNIEnv *env, jclass arg) {
    char strTemp[256];

    sprintf(strTemp,"Press Value = %f", ADCGetPressurePSI(sIdsIdx));

    return (*env)->NewStringUTF(env, strTemp);
}

JNIEXPORT jint JNICALL Java_com_Depressurize(JNIEnv *env, jclass arg) {
    CmdDepressurize();
    return 0;
}

JNIEXPORT jint JNICALL Java_com_UpdatePDFW(JNIEnv *env, jclass arg, jstring path) {
    PDResult_t pd_r;

    const char *c_path = (*env)->GetStringUTFChars(env, path, NULL);

    Air_Pump_State_t a = Air_Pump_State;
    PD_Power_State_t p = PD_Power_State;

    Air_Pump_State = AIR_STATE_PUMP_OFF;
    PD_Power_State = PD_POWER_STATE_OFF;

    sleep(1);

    pd_r = pd_micro_fw_reflash(PD_INSTANCE, c_path, true);
    if (pd_check("pd_micro_fw_reflash_no_reset", pd_r)) {
        pd_r = pd_micro_fw_reflash(PD_INSTANCE, c_path, true);
        if (pd_check("pd_micro_fw_reflash_no_reset", pd_r)) {
            Air_Pump_State = a;
            PD_Power_State = p;
            (*env)->ReleaseStringUTFChars(env, path, c_path);
            return (-1);
        }
    }

    Air_Pump_State = a;
    PD_Power_State = p;
    (*env)->ReleaseStringUTFChars(env, path, c_path);
    return 0;
}

JNIEXPORT jint JNICALL Java_com_UpdateFPGAFlash(JNIEnv *env, jclass arg, int type, jstring path) {
    PDResult_t pd_r;

    const char *c_path = (*env)->GetStringUTFChars(env, path, NULL);

    Air_Pump_State_t a = Air_Pump_State;
    PD_Power_State_t p = PD_Power_State;

    Air_Pump_State = AIR_STATE_PUMP_OFF;
    PD_Power_State = PD_POWER_STATE_OFF;

    sleep(1);

    pd_r = pd_lib_init();
    if (pd_check("pd_lib_init", pd_r)) return -1;
    pd_r = pd_init(PD_INSTANCE);
    if (pd_check("pd_init", pd_r)) return -1;

    if(108 == type) {
        pd_r = pd_fpga_fw_reflash_108(PD_INSTANCE, c_path, true);
    } else {
        pd_r = pd_fpga_fw_reflash(PD_INSTANCE, c_path, true);
    }
    if (pd_check("pd_fpga_fw_reflash", pd_r)) {
        if(108 == type) {
            pd_r = pd_fpga_fw_reflash_108(PD_INSTANCE, c_path, true);
        } else {
            pd_r = pd_fpga_fw_reflash(PD_INSTANCE, c_path, true);
        }
        if (pd_check("pd_fpga_fw_reflash", pd_r)) {
            Air_Pump_State = a;
            PD_Power_State = p;
            (*env)->ReleaseStringUTFChars(env, path, c_path);
            return (-1);
        }
    }

    Air_Pump_State = a;
    PD_Power_State = p;
    (*env)->ReleaseStringUTFChars(env, path, c_path);
    return 0;
}

JNIEXPORT jint JNICALL Java_com_UpdateIDSFW(JNIEnv *env, jclass arg, jstring path) {
    IDSResult_t ids_r;

    const char *c_path = (*env)->GetStringUTFChars(env, path, NULL);

    Air_Pump_State_t a = Air_Pump_State;
    PD_Power_State_t p = PD_Power_State;

    Air_Pump_State = AIR_STATE_PUMP_OFF;
    PD_Power_State = PD_POWER_STATE_OFF;

    sleep(1);

    ids_r = ids_micro_fw_reflash(IDS_INSTANCE, c_path, true);
    if (ids_check("ids_micro_fw_reflash", ids_r)) {
        ids_r = ids_micro_fw_reflash(IDS_INSTANCE, c_path, true);
        if (ids_check("ids_micro_fw_reflash", ids_r)) {
            Air_Pump_State = a;
            PD_Power_State = p;
            (*env)->ReleaseStringUTFChars(env, path, c_path);
            return (-1);
        }
    }

    Air_Pump_State = a;
    PD_Power_State = p;
    (*env)->ReleaseStringUTFChars(env, path, c_path);
    return 0;
}

int _CmdPressurize(float set_pressure) {
    float pressure;

    if (set_pressure > 0.0)
        pressure = set_pressure;
    else
        pressure = SUPPLY_PRESSURE;

    IDS_MonitorPressure(sIdsIdx);
    IDS_DAC_SetSetpointPSI(sIdsIdx, pressure);        // set pressure target
    IDS_GPIO_ClearBits(sIdsIdx, COMBO_INK_BOTH);      // ink Off
    IDS_GPIO_SetBits(sIdsIdx, COMBO_AIR_PUMP_ALL);    // pump enabled; air valve On/Hold
    IDS_LED_On(sIdsIdx, LED_Y);

    LOGD("Pressurizing Supply %d to %.1f psi...\n", sIdsIdx, pressure);

    sleep(1);       // delay

    IDS_GPIO_ClearBits(sIdsIdx, GPIO_O_AIR_VALVE_ON); // turn Off air valve (leave Hold)

    LOGD("Waiting on pumps...\n");
    int limit_sec = PRESSURIZE_SEC;
    bool pressurized;
    do {
        sleep(1);   // delay 1 sec

        pressurized = true;
        LOGD("ADCGetPressurePSI(%d) = %f\n", sIdsIdx, ADCGetPressurePSI(sIdsIdx));
        if(ADCGetPressurePSI(sIdsIdx) < PRESSURE_OK_LINE) pressurized = false;
//        if (IDS_GPIO_ReadBit(sIdsIdx, GPIO_I_AIR_PRESS_LOW)) pressurized = false;

        // check for timeout
        if (--limit_sec <= 0) {
            LOGE("ERROR: Supply not pressurized in %d seconds\n", PRESSURIZE_SEC);
            CmdDepressurize();
            RunningState[IDS_STATE] = STATE_INVALID;
            return -1;
        }
    } while (!pressurized);

    LOGD("Opening ink valves...\n");

    IDS_GPIO_SetBits(sIdsIdx, COMBO_INK_BOTH);        // ink valve On/Hold

    sleep(1);

    IDS_GPIO_ClearBits(sIdsIdx, GPIO_O_INK_VALVE_ON); // turn Off ink valve (leave Hold)
//    IDS_MonitorPILS(sIdsIdx);

    RunningState[IDS_STATE] = STATE_VALID;
    return 0;
}

int CmdPressurize(jboolean async) {
    if (async) {
        if(Air_Pump_State == AIR_STATE_PUMP_OFF) Air_Pump_State = AIR_STATE_LAUNCH_PUMP;
        return 0;
    } else {
        return _CmdPressurize(-1);
    }
}

void CmdDepressurize() {
    LOGD("Depressurizing...\n");
    Air_Pump_State = AIR_STATE_PUMP_OFF;

    IDS_GPIO_ClearBits(sIdsIdx, COMBO_INK_AIR_PUMP_ALL);     // pump disabled; ink/air valves closed
    IDS_MonitorOff(sIdsIdx);
    IDS_LED_Off(sIdsIdx, LED_Y);
}

// H.M.Wang 2025-6-11 修改为log可设置为输出和不输出
JNIEXPORT jint JNICALL Java_com_enableLogOutput(JNIEnv *env, jclass arg, jint output) {
    gOutputLog = output;
    return gOutputLog;
}
// End of H.M.Wang 2025-6-11 修改为log可设置为输出和不输出

// H.M.Wang 2026-2-5 增加在monitorThread中缩小读取状态的时间间隔（到0.1秒），并且启动或者停止该测试实验的功能
JNIEXPORT jint JNICALL Java_com_test100msInterval(JNIEnv *env, jclass arg, jint start) {
    if(start == 0) {
        gPollRate = POLL_SEC * 1000000;
    } else {
        for(int i=0; i<=PRINTHEAD_TARGETTEMP_NOTREACHED_ERROR; i++) {
            gPrintHeadErrorCount[i] = 0;
        }
        gPollRate = 100000;
    }
}
JNIEXPORT jintArray JNICALL Java_com_getErrorCounts(JNIEnv *env, jclass arg) {
    jintArray result = (*env)->NewIntArray(env, PRINTHEAD_TARGETTEMP_NOTREACHED_ERROR+1);
    (*env)->SetIntArrayRegion(env, result, 0, PRINTHEAD_TARGETTEMP_NOTREACHED_ERROR+1, gPrintHeadErrorCount);

    return result;
}
// End of H.M.Wang 2026-2-5 增加在monitorThread中缩小读取状态的时间间隔（到0.1秒），并且启动或者停止该测试实验的功能

/**
 * HP22MM操作jni接口
 */
static JNINativeMethod gMethods[] = {
        {"init_ids",				        "(I)I",	                    (void *)Java_com_hp22mm_init_ids},
        {"ids_get_sys_info",	            "()Ljava/lang/String;",	    (void *)Java_com_ids_get_sys_info},
        {"init_pd",				            "(I)I",	                    (void *)Java_com_hp22mm_init_pd},
        {"pd_get_sys_info",	                "()Ljava/lang/String;",	    (void *)Java_com_pd_get_sys_info},
        {"ids_set_platform_info",           "()I",	                    (void *)Java_com_ids_set_platform_info},
        {"pd_set_platform_info",	        "()I",	                    (void *)Java_com_pd_set_platform_info},
        {"ids_set_date",                    "()I",	                    (void *)Java_com_ids_set_date},
        {"pd_set_date",	                    "()I",	                    (void *)Java_com_pd_set_date},
        {"ids_set_stall_insert_count",	    "()I",	                    (void *)Java_com_ids_set_stall_insert_count},
        {"ids_get_supply_status",		    "()I",	                    (void *)Java_com_ids_get_supply_status},
        {"ids_get_supply_status_info",	    "()Ljava/lang/String;",	    (void *)Java_com_ids_get_supply_status_info},
        {"pd_get_print_head_status",		"(I)I",	                    (void *)Java_com_pd_get_print_head_status},
        {"pd_get_print_head_status_info",   "()Ljava/lang/String;",     (void *)Java_com_pd_get_print_head_status_info},
        {"pd_sc_get_status",		"(I)I",	                    (void *)Java_com_pd_sc_get_status},
        {"pd_sc_get_status_info",   "()Ljava/lang/String;",     (void *)Java_com_pd_sc_get_status_info},
        {"pd_sc_get_info",		"(I)I",	                    (void *)Java_com_pd_sc_get_info},
        {"pd_sc_get_info_info",   "()Ljava/lang/String;",     (void *)Java_com_pd_sc_get_info_info},
        {"DeletePairing",		            "()I",	                    (void *)Java_com_DeletePairing},
        {"DoPairing",		                "()I",	                    (void *)Java_com_DoPairing},
        {"DoOverrides",		                "()I",	                    (void *)Java_com_DoOverrides},
        {"Pressurize", "(Z)I",	                    (void *)Java_com_Pressurize},
        {"SetPressurePSI", "(F)I",	                    (void *)Java_com_SetPressurePSI},
        {"CheckPenStatusAndRepowerOnIfNeed",		                "()I",	    (void *)Java_com_checkPenStatusAndRepowerOnIfNeed},
        {"EnableWarming",		                "(I)I",	                    (void *)Java_com_EnableWarming},

        {"StartMonitor",		                "()I",	                    (void *)Java_com_StartMonitor},
        {"getPressurizedValue",	            "()Ljava/lang/String;",     (void *)Java_com_getPressurizedValue},
        {"Depressurize",		            "()I",	                    (void *)Java_com_Depressurize},
        {"pdPowerOn",	    "(II)I",	    (void *)Java_com_PDPowerOn},
        {"pdPowerOff",		                "(I)I",	                    (void *)Java_com_PDPowerOff},
// H.M.Wang 2024-11-13 追加22mm打印头purge功能
        {"pdPurge",		                "(I)I",	                    (void *)Java_com_purge},
// End of H.M.Wang 2024-11-13 追加22mm打印头purge功能
        {"getErrString",		            "()Ljava/lang/String;",	                    (void *)Java_com_GetErrorString},
        {"getRunningState",				            "(I)I",	                    (void *)Java_com_GetRunningState},
        {"getConsumedVol",		                "()I",	                    (void *)Java_com_GetConsumedVol},
        {"getUsableVol",		                "()I",	                    (void *)Java_com_GetUsableVol},
// H.M.Wang 2024-12-10 22mm本来应该使用内部的统计系统统计墨水的消耗情况，但是暂时看似乎没有动作，因此启用独自的统计系统，计数值保存在OEM_RW区域
        {"getLocalInk",		        "(I)I",						(void *)Java_com_getLocalInk},
        {"downLocal",		        "(II)I",						(void *)Java_com_downLocal},
// End of H.M.Wang 2024-12-10 22mm本来应该使用内部的统计系统统计墨水的消耗情况，但是暂时看似乎没有动作，因此启用独自的统计系统，计数值保存在OEM_RW区域
        {"UpdatePDFW",		                "(Ljava/lang/String;)I",	                    (void *)Java_com_UpdatePDFW},
        {"UpdateFPGAFlash",		            "(ILjava/lang/String;)I",	                    (void *)Java_com_UpdateFPGAFlash},
        {"UpdateIDSFW",		                "(Ljava/lang/String;)I",	                    (void *)Java_com_UpdateIDSFW},
// H.M.Wang 2025-6-11 修改为log可设置为输出和不输出
        {"enableLog",	    	    "(I)I",						(void *)Java_com_enableLogOutput},
// End of H.M.Wang 2025-6-11 修改为log可设置为输出和不输出
// H.M.Wang 2026-2-5 增加在monitorThread中缩小读取状态的时间间隔（到0.1秒），并且启动或者停止该测试实验的功能
        {"test100msInterval",	    	    "(I)I",						(void *)Java_com_test100msInterval},
        {"getErrorCounts",	    	    "()[I",						(void *)Java_com_getErrorCounts},
// End of H.M.Wang 2026-2-5 增加在monitorThread中缩小读取状态的时间间隔，并且启动或者停止该测试实验的功能
// H.M.Wang 2026-5-22 增加一个记录累计墨水消耗量的数值
        {"getUsedInkVolume",	    	    "()[F",						(void *)Java_com_GetUsedInkVolume},
// End of H.M.Wang 2026-5-22 增加一个记录累计墨水消耗量的数值
        {"setMaxVolmue",				        "(I)I",	                    (void *)Java_com_hp22mm_set_max_volume},
// H.M.Wang 2026-6-30 增加L2-L5的编程功能
        {"readPDProgramingFields",				        "()Ljava/lang/String;",	                    (void *)Java_com_ReadPDProgramingFields},
        {"readIDSProgramingFields",				        "()Ljava/lang/String;",	                    (void *)Java_com_ReadIDSProgramingFields},
        {"writePDProgramingFields",		        "(IIIII)I",						(void *)Java_com_WritePDProgramingFields},
        {"writeIDSProgramingFields",		        "(IIIIIII)I",						(void *)Java_com_WriteIDSProgramingFields},
        {"writeIDSProgramingFields",		        "(IIIIIII)I",						(void *)Java_com_WriteIDSProgramingFields},
        {"lockPDProgramingFields",		        "()I",						(void *)Java_com_LockPDProgramingFields},
        {"lockIDSProgramingFields",		        "()I",						(void *)Java_com_LockIDSProgramingFields},
// End of H.M.Wang 2026-6-30 增加L2-L5的编程功能
// H.M.Wang 2026-10-16 增加开始打印和停止打印接口，当前只设置打印中的标识，EnableWarming仍然由源路径设置
        {"startPrint",		        "()I",						(void *)Java_com_StartPrint},
        {"stopPrint",		        "()I",						(void *)Java_com_StopPrint},
// End of H.M.Wang 2026-10-16 增加开始打印和停止打印接口，当前只设置打印中的标识，EnableWarming仍然由源路径设置
// H.M.Wang 2026-11-30 增加关机命令，将初始化状态全部清空
        {"reInit",		        "()I",						(void *)Java_com_ReInit},
        {"standby",		        "()I",						(void *)Java_com_Standby},
// End of H.M.Wang 2026-11-30 增加关机命令，将初始化状态全部清空

/*
// H.M.Wang 2023-7-27 将startPrint函数的返回值修改为String型，返回错误的具体内容
        {"startPrint",		            "()Ljava/lang/String;",	                    (void *)Java_com_StartPrint},
// End of H.M.Wang 2023-7-27 将startPrint函数的返回值修改为String型，返回错误的具体内容
        {"dumpRegisters",	    "()Ljava/lang/String;",	    (void *)Java_com_DumpRegisters},
        {"spiTest",	    "()Ljava/lang/String;",	    (void *)Java_com_SpiTest},
        {"mcu2fifo",		            "()I",	                    (void *)Java_com_MCU2FIFO},
        {"fifo2ddr",		            "()I",	                    (void *)Java_com_FIFO2DDR},
        {"ddr2fifo",		            "()I",	                    (void *)Java_com_DDR2FIFO},
        {"fifo2mcu",		            "()I",	                    (void *)Java_com_FIFO2MCU},*/
};

/**
 * 注册HP22MM操作的JNI方法
 */
int register_hp22mm(JNIEnv* env) {
    const char* kClassPathName = "com/industry/printer/hardware/Hp22mm";
    jclass clazz = (*env)->FindClass(env, kClassPathName);
    if(clazz == NULL) {
        return JNI_FALSE;
    }
    gPollRate = POLL_SEC * 1000000;
    for(int i=0; i<=PRINTHEAD_TARGETTEMP_NOTREACHED_ERROR; i++) {
        gPrintHeadErrorCount[i] = 0;
    }

    return (*env)->RegisterNatives(env, clazz, gMethods, sizeof(gMethods)/sizeof(gMethods[0]));
}

JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void* reserved)
{
    JNIEnv* env = NULL;
    jint result = -1;

    LOGI("hp22mm.so %s Loaded.", VERSION_CODE);

    if ((*vm)->GetEnv(vm, (void**) &env, JNI_VERSION_1_4) != JNI_OK) {
        //__android_log_print(ANDROID_LOG_INFO, JNI_TAG,"ERROR: GetEnv failed\n");
        goto fail;
    }

    if (register_hp22mm(env) < 0) {
        goto fail;
    }

    if (pthread_mutex_init(&mutex, NULL) != 0){
        goto fail;
    }

    /* success -- return valid version number */
    result = JNI_VERSION_1_4;

    fail:
    return result;
}

#ifdef __cplusplus
}
#endif
