#include "Rte_RadarInput.h"

/* Test stimulus inputs */
Distance_Raw_T stub_dist_left_raw    = 0;
Status_Raw_T   stub_status_left_raw  = 0;
Distance_Raw_T stub_dist_right_raw   = 0;
Status_Raw_T   stub_status_right_raw = 0;

/* Captured outputs */
Distance_m_T   out_dist_left    = 0.0f;
RadarStatus_T  out_status_left  = RADAR_FAIL;
Distance_m_T   out_dist_right   = 0.0f;
RadarStatus_T  out_status_right = RADAR_FAIL;

/* Rte_IRead stubs */
Distance_Raw_T Rte_IRead_RE_RadarInput_Run_RPort_RadarLeft_Distance_Raw(void)  { return stub_dist_left_raw;    }
Status_Raw_T   Rte_IRead_RE_RadarInput_Run_RPort_RadarLeft_Status_Raw(void)    { return stub_status_left_raw;  }
Distance_Raw_T Rte_IRead_RE_RadarInput_Run_RPort_RadarRight_Distance_Raw(void) { return stub_dist_right_raw;   }
Status_Raw_T   Rte_IRead_RE_RadarInput_Run_RPort_RadarRight_Status_Raw(void)   { return stub_status_right_raw; }

/* Rte_IWrite stubs */
void Rte_IWrite_RE_RadarInput_Run_PPort_RadarData_Left_Status(RadarStatus_T u)  { out_status_left  = u; }
void Rte_IWrite_RE_RadarInput_Run_PPort_RadarData_Left_Distance(Distance_m_T u) { out_dist_left    = u; }
void Rte_IWrite_RE_RadarInput_Run_PPort_RadarData_Right_Status(RadarStatus_T u) { out_status_right = u; }
void Rte_IWrite_RE_RadarInput_Run_PPort_RadarData_Right_Distance(Distance_m_T u){ out_dist_right   = u; }