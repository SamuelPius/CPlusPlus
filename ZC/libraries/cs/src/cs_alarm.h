#ifdef FILE_PROLOG
**************************************************************************
*-  File:cs_alarm.h - ARCS Alarm Code definitions.
**************************************************************************
*   Copyright (c) 1994,1996 Science Applications International Corporation
*   All rights reserved.
*
*-  Description:
*       This file contains the Alarm Code definitions for the ARCS.  It
*       shall be included as part of Common Services and available to all
*       components of the system.  Whenever an alarm condition is detected
*       in ARCS, the appropriate component will send an "Alarm Set" or
*       "Equipment Failure" message to the Transaction Processor with the
*       appropriate Alarm Code.
*
*+  Revision History:
*        5-Jun-1995 M. Monaco - Add new alarm code for "Separator Blockage"
*          Feb-1996 J. Jerpseth -- Update for Alpha Based Products
*          Feb-1997 B. Wang -- Add OVS and update LP_1, LP_2 and TREADLE_1
*                              TREADLE_2.
*   10/08/98 R. Johnson - powhtPTR_0104 - add start/end standby mode alarms
*   01/27/99 Y.C. Hsiao - IPASS 1557. Added defines for CS_ALARM_CABINET_ACCESS_GRANTED,
*                         CS_ALARM_CABINET_ACCESS_REVOKED, CS_ALARM_CABINET_ACCESS_DENIED,
*                         and CS_ALARM_INVALID_CARD_SWIPES.
*   02/05/99 R. Johnson - powhtPTR_0705 - add CS_ALARM_MULTIPLE_LANE_LOGON
*   08/18/00 Y.C. Hsiao - IPASS 1705. Added defines for CS_ALARM_ENTER_FREE_FLOW_MODE
*                         and CS_ALARM_EXIT_FREE_FLOW_MODE.
*   01/08/01 Christopher L. --  Defined CS_ALARM_LC_TASK_STOP (138)
*   06-Dec-2001 Ray G.    - Add new alarm code for CS_ALARM_ACM_THROAT issue.
*                           alarm 306 and 307. ITCS1PTR_1885. 
**************************************************************************
#endif

/*      12345678901234567890123456789012  - Max. number of letters in name */

/*
 *  The following Alarm Codes are reserved for problems detected by the ARCS
 *  Message Handler.
 */
#define CS_ALARM_NETWORK_FAIL                   101
#define CS_ALARM_TRAN_FILE_NEAR_OVERFLOW        102
#define CS_ALARM_TRAN_FILE_OVERFLOW             103
#define CS_ALARM_TFM_ABNORMAL_TERM              104
#define CS_ALARM_TF_REXMIT_REQUEST              105
#define CS_ALARM_NETWORK_BOUNCE_FAIL            106
/*
 *  The following Alarm Codes are reserved for problems detected by the Lane
 *  Controller and its associated devices.
 */
#define CS_ALARM_LC_GENERAL_FAIL                120
#define CS_ALARM_MLT_FAIL                       121
#define CS_ALARM_ACM_GENERAL_FAIL               122
#define CS_ALARM_AVI_SYSTEM_FAIL                123
#define CS_ALARM_ACM_VAULTS_FULL                124
#define CS_ALARM_ACM_NO_VAULTS_AVAIL            125

#define CS_ALARM_TREADLE_FAIL                   126
#define CS_ALARM_ENTRY_LOOP_DETECT_FAIL         127
#define CS_ALARM_EXIT_LOOP_DETECT_FAIL          128
#define CS_ALARM_TREADLE_STRIP_FAIL             129
#define CS_ALARM_TREADLE_DEGRADED               130
#define CS_ALARM_TREADLE1_FAIL                  131
#define CS_ALARM_TREADLE1_STRIP_FAIL            132
#define CS_ALARM_TREADLE1_DEGRADED              133
#define CS_ALARM_TREADLE2_FAIL                  134
#define CS_ALARM_TREADLE2_STRIP_FAIL            135
#define CS_ALARM_TREADLE2_DEGRADED              136
#define CS_ALARM_OVS_FAIL                       137
#define CS_ALARM_LC_TASK_STOP                   138
#define CS_ALARM_ACM_COMM_FAIL                  139

#define CS_ALARM_LC_DISK_FAIL                   140

#define CS_ALARM_ACM_MOTOR_LOCK_JAM             141
#define CS_ALARM_ACM_COIN_CHUTE_JAM             142
#define CS_ALARM_ACM_ESCROW_JAM                 143
#define CS_ALARM_ACM_DUMP_JAM                   144
#define CS_ALARM_ACM_COIN_SENSOR_FAIL           145
#define CS_ALARM_ACM_DISPLAY_FAIL               146
#define CS_ALARM_ACM_VAULT_FAIL                 147
#define CS_ALARM_ACM_PROTOCOL_FAIL              148
#define CS_ALARM_ACM_DRIVER_SHUTDOWN            149

#define CS_ALARM_ACM_COIN_JAM_FAIL              150
#define CS_ALARM_VAULT_TRANS_PERFORMED          151
#define CS_ALARM_VAULT_TRANS_FAIL               152

/* 
 * if any vault security messages are updated please
 * update the min and MAX parameters!!!
 */
#define CS_ALARM_MIN_VAULT_SECURITY             153

#define CS_ALARM_VLT_DOOR_UNLOCKED              153
#define CS_ALARM_VLT_DOOR_OPENED                154
#define CS_ALARM_VLT_DOOR_CLOSED                155
#define CS_ALARM_VLT_DOOR_OPEN_TOO_LONG         156
#define CS_ALARM_VLT_DOOR_LOCKED                157
#define CS_ALARM_VLT_PANEL_GRANTED              158
#define CS_ALARM_VLT_PANEL_DENIED               159
#define CS_ALARM_VLT_ACCESS_GRANTED             160
#define CS_ALARM_VLT_ACCESS_DENIED              161
#define CS_ALARM_VAULT_KEY_USED                 162
#define CS_ALARM_VLT_CSM_OPENED                 163
#define CS_ALARM_VLT_CSM_CLOSED                 164
#define CS_ALARM_VLT_COLL_W_DOOR_OPEN           165
#define CS_ALARM_VLT_NEAR_FULL                  166
#define CS_ALARM_VLT_ACCESS_FAILURE             167
#define CS_ALARM_PANEL_DOOR_OPENED              168
#define CS_ALARM_PANEL_DOOR_CLOSED              169
#define CS_ALARM_MAX_VAULT_SECURITY             169


#define CS_ALARM_TCT_CARD_READER_FAIL           170
#define CS_ALARM_ACM_CARD_READER_FAIL           171
#define CS_ALARM_DISCRETE_CONTROL_FAIL          172

#define CS_ALARM_ISS_FAILURE                    174

#define CS_ALARM_RECEIPT_PRINTER_LOW            175
#define CS_ALARM_RECEIPT_PRINTER_FAIL           176
#define CS_ALARM_RECEIPT_PRINTER_OUT            177
 #define CS_ALARM_SEPARATOR1_FAILURE            178
#define CS_ALARM_SEPARATOR2_FAILURE             179

#define CS_ALARM_PTD_FAILURE                    180
#define CS_ALARM_CLS_FAILURE                    181
#define CS_ALARM_GATE_FAILURE                   182
#define CS_ALARM_LTS_FAILURE                    183
#define CS_ALARM_VAL_FAILURE                    184
#define CS_ALARM_VES_FAILURE                    185
#define CS_ALARM_GATE_LOOP_FAILURE              186 
#define CS_ALARM_SONIC_FAILURE                  187 
#define CS_ALARM_VMSIGN_FAILURE                 188 
#define CS_ALARM_MMS_FAILURE                    189
#define CS_ALARM_LC_OVERHEAT                    190
#define CS_ALARM_LOOP_DEGRADED                  192
#define CS_ALARM_LCSWT_FAILURE                  193
#define CS_ALARM_CCS_PRINTER_OUT                194
#define CS_ALARM_CCS_CARD_READER_FAIL           195
#define CS_ALARM_CCS_PRINTER_LOW                196
#define CS_ALARM_CCS_PRINTER_FAIL               197
#define CS_ALARM_CCS_SI_FAILURE                 198
#define CS_ALARM_LSI_FAILURE                    199
#define CS_ALARM_CCR_FAILURE                    200
#define CS_ALARM_SEPARATOR_BLOCKAGE             201
#define CS_ALARM_VAL2_FAILURE                   202
#define CS_ALARM_CUBIC_LC_FAILURE               203
#define CS_ALARM_AVI_MASTER_FAIL                204
#define CS_ALARM_AVI_SLAVE_FAIL                 205
#define CS_ALARM_VMS_1_FAIL                     206
#define CS_ALARM_VMS_2_FAIL                     207
#define CS_ALARM_VMS_3_FAIL                     208
#define CS_ALARM_MODEM_1_FAIL                   209
#define CS_ALARM_MODEM_2_FAIL                   210
#define CS_ALARM_MODEM_3_FAIL                   211
#define CS_ALARM_BC_FAIL                        213
#define CS_ALARM_EXCESSIVE_VIOLATIONS           214


/*
 *  The following Alarm Codes are reserved for items detected by the Lane
 *  Controller related to vehicle traffic.
 */
#define CS_ALARM_VES_EVENT                      220
#define CS_ALARM_ACM_VIOLATION                  221
#define CS_ALARM_AVI_INSUFFICIENT_FUNDS         222
#define CS_ALARM_AVI_INVALID_TAG                223

/*
 *  The following Alarm Codes are reserved for Commona alarms 250 - 275 
 */
#define CS_ALARM_DMV_MODEM_ERROR                250
#define CS_ALARM_PA_COMM_ERROR                  251
#define CS_ALARM_PA_AUTH_FAILURE                252
#define CS_ALARM_PA_INCOMPLETE_AUTH             253
#define CS_ALARM_PA_FAIL_FILE_RETREIVE          254
#define CS_ALARM_PA_INVALID_CARD_FAILURE        255
#define CS_ALARM_PA_SETTLEMENT_FAILURE          256
#define CS_ALARM_DB_VEHICLE_SUMMARY             257
#define CS_PAYAUTH_FATAL_ERROR                  258
#define CS_PAYAUTH_WARNING                      259


#define CS_ALARM_TREADLE2_STRIP1_FAIL           275
#define CS_ALARM_TREADLE2_STRIP2_FAIL           276
#define CS_ALARM_TREADLE2_STRIP3_FAIL           277
#define CS_ALARM_TREADLE2_STRIP4_FAIL           278



/*
 *  The following Alarm Codes are reserved for security events detected by 
 *  the Lane Controller. 300 - 325
 */
#define CS_ALARM_MIN_LANE_SECURITY              300
#define CS_ALARM_LANE_DOOR_OPEN                 300
#define CS_ALARM_VLT_REM_WITHOUT_PRIVS          301
#define CS_ALARM_CABINET_ACCESS_GRANTED         302
#define CS_ALARM_CABINET_ACCESS_REVOKED         303
#define CS_ALARM_CABINET_ACCESS_DENIED          304
#define CS_ALARM_INVALID_CARD_SWIPES            305
#define CS_ALARM_ACM_THROAT_BLOCKED             306
#define CS_ALARM_ACM_THROAT_CLEARED             307
#define CS_ALARM_MAX_LANE_SECURITY              325

/*
 *  The following Alarm Codes are reserved for miscellaneous events.
 *  ( 350 - 375 )
 */
#define CS_ALARM_MIN_MISC_EVENT                 350
#define CS_ALARM_STANDBY_ALARM                  350
#define CS_ALARM_START_STANDBY_MODE             351
#define CS_ALARM_END_STANDBY_MODE               352
#define CS_ALARM_MULTIPLE_LANE_LOGON            353
#define CS_ALARM_MODE_CHANGE_KEYPAD             354
#define CS_ALARM_CLOSED_BY_SOMEONE_DIFF         355
#define CS_ALARM_RUNTHRU                        356
#define CS_ALARM_UNDER_CLASS                    357
#define CS_ALARM_STOLEN_TAG                     358
#define CS_ALARM_USE_CASH_KEY                   359
#define CS_ALARM_INVALID_TAG                    360
#define CS_ALARM_OVER_CLASS                     361
#define CS_ALARM_COLLECTOR_RECLASS              362
#define CS_ALARM_FAILED_KEYIN                   363
#define CS_ALARM_FAILED_KEYOUT                  364
#define CS_ALARM_COLLECTOR_CANCEL               365
#define CS_ALARM_ENTER_FREE_FLOW_MODE           366
#define CS_ALARM_EXIT_FREE_FLOW_MODE            367
#define CS_ALARM_MAX_MISC_EVENT                 375

/*
 *  The following Alarm Codes are reserved for problems detected by the ARCS
 *  UPS Monitor(UM).
 */
#define CS_ALARM_UPS_ON_BATTERY                 400
#define CS_ALARM_UPS_NEAR_LOW_BATTERY           401
#define CS_ALARM_UPS_AT_LOW_BATTERY             402
#define CS_ALARM_UPS_HIGH_BATTERY               403
#define CS_ALARM_UPS_BATTERY_PROBLEM            404
#define CS_ALARM_UPS_HAS_LOW_RUNTIME            405
#define CS_ALARM_UPS_LOW_AC_VOLTS_OUT           406
#define CS_ALARM_UPS_HIGH_AC_VOLTS_OUT          407
#define CS_ALARM_UPS_OUTPUT_OVERLOAD            408

#define CS_ALARM_UPS_HIGH_AMBIENT_TEMP          410
#define CS_ALARM_UPS_HEATSINK_OVERTEMP          411
#define CS_ALARM_UPS_CABINENT_TEMP_HIGH         412
#define CS_ALARM_UPS_INVERTER_PROBLEM           413
#define CS_ALARM_UPS_MEMORY_PROBLEM             414
#define CS_ALARM_UPS_CONNECTION_ERROR           415
#define CS_ALARM_UPS_HUMIDITY_PROBLEM           416
#define CS_ALARM_UPS_READ_WRITE_ERROR           417

#define CS_ALARM_UPS_SHUTDOWN_ACTIVATED         420

#define CS_ALARM_UPS_HI_TRNSFORMER_TEMP         421
#define CS_ALARM_UPS_HI_PF_MODULE_TEMP          422
#define CS_ALARM_UPS_TEMP_PROBE_MISSING         423
#define CS_ALARM_UPS_HI_AC_VOLTS_IN             424
#define CS_ALARM_UPS_CALL_SERVICE               425
/*      123456789012345678901234567890        */

/*
 *  The following Alarm Codes are reserved for problems detected by the ARCS
 *  Time Monitor. (TS=TimeSource(clock), 
 *  TM=Time Monitor Process component ID,
 *  SNAP=Snapshot )
 */
#define CS_ALARM_TM_ACTS_ACCESS_FAIL            500
#define CS_ALARM_TM_CLK_CONNECT_ERROR           501
#define CS_ALARM_TM_CLK_READ_ERROR              502
#define CS_ALARM_TM_SNAP_CREATE_ERROR           503
#define CS_ALARM_TM_UPDATE_SEND_ERROR           504
#define CS_ALARM_TM_STATUS_SEND_ERROR           505
#define CS_ALARM_TM_SYS_CLOCK_SET_ERR           506
#define CS_ALARM_TM_CLK_DISCONNECT_ERR          507
#define CS_ALARM_TM_SNAP_WRITE_ERROR            508
#define CS_ALARM_TM_CLUSTER_TIME_BLD            509
#define CS_ALARM_TM_CLUSTER_TIME_EXE            510
#define CS_ALARM_TM_CLUSTER_TIME_DEL            511
/*      123456789012345678901234567890        */
/*
 *  The following Alarm Codes are reserved for problems detected by the ARCS
 *  Pager management functions.
 */
#define CS_ALARM_PAGER_MEM_ALLOC_ERROR          520
#define CS_ALARM_PAGER_CONNECT_ERROR            521
#define CS_ALARM_PAGER_WRITE_ERROR              522
#define CS_ALARM_PAGER_DIAL_ERROR               523
#define CS_ALARM_PAGER_CONF_KEY_ERROR           524
#define CS_ALARM_PAGER_CONF_TOKEN_ERROR         525
#define CS_ALARM_PAGER_ALLOC_EVENT_ERR          526
#define CS_ALARM_PAGER_EVENT_ASSOC_ERR          527
#define CS_ALARM_PAGER_CSIOCTL_SET_ERR          528
#define CS_ALARM_PAGER_DEVICE_SETUP_ERR         529

/*
 *  The following Alarm Codes are reserved for problems detected by the ARCS
 *  LC UPS management functions.
 */
#define CS_ALARM_LC_UPS_STATE_FAILURE           550     // ups ultity failure
#define CS_ALARM_LC_UPS_STATE_LOW_BATTERY       551
#define CS_ALARM_LC_UPS_STATE_ON_BATTERY        552
#define CS_ALARM_LC_UPS_STATE_FAILED            553
#define CS_ALARM_LC_UPS_STATE_SHUTDOWN          554 
#define CS_ALARM_LC_UPS_COMM_LINK_DOWN          555
/*
 *  The following 200 Alarm Codes are reserved for problems detected 
 *  by the ARCS Security Monitor.
 */
#define CS_ALARM_D612_IO_ERROR                  600
#define CS_ALARM_PASS_FAILURE                   601

#define CS_ALARM_MIN_SECURITY_MONITOR           620
#define CS_ALARM_D612_MSG_UNKNOWN               620
#define CS_ALARM_D612_READER_UP                 621
#define CS_ALARM_D612_SYSTEM_RESTART            622
#define CS_ALARM_D612_READER_DOWN               623
#define CS_ALARM_D612_FACILITY_CODE             624
#define CS_ALARM_D612_SYS_ERR_FACILITY          625
#define CS_ALARM_D612_INVALID_CARD              626
#define CS_ALARM_D612_ANTI_PASS_TIMER           627
#define CS_ALARM_D612_UNAUTH_READER             628
#define CS_ALARM_D612_INVALID_IN_X_IT           629
#define CS_ALARM_D612_INV_TIME_ZONE             630
#define CS_ALARM_D612_PIN_CODE_ERROR            631
#define CS_ALARM_D612_INV_ISSUE_LEVEL           632
#define CS_ALARM_D612_INV_READER_TZ             633
#define CS_ALARM_D612_ACC_DENIED_CEN            634
#define CS_ALARM_D612_EXECUTIVE_PRIV            635
#define CS_ALARM_D612_ACC_GRANTED               636
#define CS_ALARM_D612_ACC_GRANTED_CEN           637
#define CS_ALARM_D612_INPUT_PT_SET              638
#define CS_ALARM_D612_INPUT_PT_RESET            639
#define CS_ALARM_D612_ALARM_ACK                 640
#define CS_ALARM_D612_TAMPER_ALARM_ACT          641
#define CS_ALARM_D612_TAMPER_ALARM_CLR          642
#define CS_ALARM_D612_DOOR_OPENED               643
#define CS_ALARM_D612_DURESS_ALARM              644
#define CS_ALARM_D612_PIN_CODE_RETRY            645
#define CS_ALARM_D612_FORCED_DOOR               646
#define CS_ALARM_D612_CARD_PARITY_ERR           647
#define CS_ALARM_D612_CARD_LOW_BATTERY          648
#define CS_ALARM_D612_NO_AC_ALARM               649
#define CS_ALARM_D612_AC_OK                     650
#define CS_ALARM_D612_LOW_BATTERY               651
#define CS_ALARM_D612_BATTERY_OK                652
#define CS_ALARM_D612_INPUT_PT_SHORT            653
#define CS_ALARM_D612_INPUT_PT_OPEN             654
#define CS_ALARM_D612_STI_TAMPER_SET            655
#define CS_ALARM_D612_STI_TAMPER_RESET          656
#define CS_ALARM_D612_PANIC_BUTTON              657
#define CS_ALARM_D612_MOTION_SET                658
#define CS_ALARM_D612_MOTION_RESET              659
#define CS_ALARM_D612_FIRE_SET                  660
#define CS_ALARM_D612_FIRE_RESET                661
#define CS_ALARM_D612_FIRE_TRBLE_SET            662
#define CS_ALARM_D612_FIRE_TRBLE_RESET          663
#define CS_ALARM_D612_SIREN_TAMPER_SET          664
#define CS_ALARM_D612_SIREN_TAMPER_RSET         665
#define CS_ALARM_MAX_SECURITY_MONITOR           799
/*
 *  Note: All other security alarms codes are defined in D612.MSG
 *
 *        This file can be found under cms_kernel:[sm.src].
 *        d612.msg contains values reserved by #define's within cs_alarm.h
 *        and mapped to text strings.
 *        There may not be a direct reference of certain CS_ALARM_D612*
 *        codes 'by name' but will be used 'by hard coded value' in the
 *        d612.msg file.
 */
#define CS_ALARM_ACM_RECOVERY                   800
#define CS_ALARM_AVI_RECOVERY                   801
#define CS_ALARM_GATE_RECOVERY                  802
#define CS_ALARM_MLT_RECOVERY                   803
#define CS_ALARM_NETWORK_RECOVERY               804
#define CS_ALARM_PFD_RECOVERY                   805
#define CS_ALARM_REC_PRN_RECOVERY               806
#define CS_ALARM_XX_SEPARATOR_RECOVERY          807
#define CS_ALARM_XX_LOOP_RECOVERY               808
#define CS_ALARM_XX_TREADLE_RECOVERY            809
#define CS_ALARM_UPS_RECOVERY                   810
#define CS_ALARM_LC_OVERHEAT_RECOVERY           811
