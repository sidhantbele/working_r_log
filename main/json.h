#ifndef JSON_H
#define JSON_H
#include <stdbool.h>  // Include this header to use bool, true, and false
#include <time.h>
cJSON *parse_and_validate_json(const char *data, int len);
bool validate_json_params(cJSON *root, cJSON **params, cJSON **value, cJSON **cid);
void init_arrays(void);

// Declaration of tb_json function
extern volatile bool is_fault;
extern volatile int isP1On;
extern volatile int isP2On;
extern volatile int isP3On;
// void telemetry_json(struct tm rtcinfo);
// void attribute_json(struct tm rtcinfo);   
// void write_response(int cid, struct tm rtcinfo, char* name); 
// void fault_check(struct tm rtcinfo);  // Function to check for faults


void telemetry_json(uint64_t timestamp);
void attribute_json(uint64_t timestamp);   
void write_response_int(int cid); 
void write_response_float(int cid);
void write_response_coil(uint8_t cid);
bool fault_check();  // Function to check for faults
 extern  char *keysCoil[];
 
//         "POWER_ON-OFF_INDI",
//         "BOR_PUM_ON_OFF_INDI",
//         "BOR_PUMP_TRIP_INDI",
//         "UG_PUMP_INDI",
//         "UG_PUMP_TRIP_INDI",
//         "UG_SEN_FAU_INDI",
//         "OH_SEN_FAU_INDI",
//         "O_STR_CMD_PLS",
//         "O_STP_CMD_PLS",
//         "BOR_PUMP_A_M_SWT",
//         "UG_PUMP_A_M_SWT",
//         "O_STR_CMD-PLS",
//         "OFF_STP_CMD_PLS",
//         "PLS_RTC_SET",
//         "MOV_TME-1_SET_SWT",
//         "CHK1",
//         "MOV_TME-2_SET_SWT",
//         "CHK_ON_OFF",
//         "MOV_TME-3_SET_SWT",
//         "MOV-3_CHK",
//         "MOV_TME-4_SET_SWT",
//         "MOV-4_CHK",
//         "BOE_TME-1_SET_SWT",
//         "BOR_TIM-1-CHK",
//         "BOR_TIM-2_SET-SWT",
//         "BOR_TME-2_CHK",
//         "VALVE-STS_ON-OFF_INDI",
//         "valve-am",
//         "valve-open",
//         "valve-close",

//     };
    //  uint32_t size_t keysCoil = sizeof(keysCoil)/sizeof(keysCoil[0]);

 extern char *keysInput[];
//  {
//       "DIP_UG_LVL",
//             "DIS_OH_LVL",
//             "TDS_SEN_DIS",
//             "RTC_DATE",
//             "RTC_TIME",
//             "RTC_DD",
//             "RTC_D_MM",
//             "RTC_D_YY",
//             "RTC_T_HH",
//             "RTC_T_MM",
//             "RTC_T_SS",

//     };
    //  uint32_t size_t keysInput = sizeof(keysInput)/sizeof(keysInput[0]);



  extern char *keysHoldings_16[];
//    {
//         "FLW_SEN_DISP",
//         "BOR_PUMP_SET_START",
//         "BOR_PUMP_SET_STOP",
//         "UG_PUMP_PNT_START",
//         "UG_PUMP_PNT_STOP",
//         "TME_D_STS_TDS-SEN",
//         "sch_1_hr_start",
//         "sch_1_min_start",
//         "sch_1_sec_start",
//         "sch_1_hr_end",
//         "sch_1_min_end",
//         "sch_1_sec_end",
//         "sch_2_hr_start",
//         "sch_2_min_start",
//         "sch_2_sec_start",
//         "sch_2_hr_end",
//         "sch_2_min_end",
//         "sch_2_sec_end",
//         "sch_3_hr_start",
//         "sch_3_min_start",
//         "sch_3_sec_start",
//         "sch_3_hr_end",
//         "sch_3_min_end",
//         "sch_3_sec_end",
//         "sch_4_hr_start",
//         "sch_4_min_start",
//         "sch_4_sec_start",
//         "sch_4_hr_end",
//         "sch_4_min_end",
//         "sch_4_sec_end",
//         "sch_bp_1_hr_start",
//         "sch_bp_1_min_start",
//         "sch_bp_1_sec_start",
//         "sch_bp_1_hr_end",
//         "sch_bp_1_min_end",
//         "sch_bp_1_sec_end",
//         "sch_bp_2_hr_start",
//         "sch_bp_2_min_start",
//         "sch_bp_2_sec_start",
//         "sch_bp_2_hr_end",
//         "sch_bp_2_min_end",
//         "sch_bp_2_sec_end",
//         "SET_T_HH",
//         "SET_T_MM",
//         "SET_T_SS",
//         "SET_D_DD",
//         "SET_D_MM",
//         "SET_D_YY",
//         "CUMMULATIVE_HSB",
//     };
//    uint32_t keysHoldings_16 = sizeof(keysHoldings_16)/sizeof(keysHoldings_16[0]);



#endif // JSON_H

  



