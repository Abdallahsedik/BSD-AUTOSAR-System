#include <stdio.h>
#include <string.h>
#include "Diagnostic.h"

extern RadarStatus_T  stub_radar_l_st;
extern RadarStatus_T  stub_radar_r_st;
extern SignalStatus_T stub_speed_st;
extern SignalStatus_T stub_turn_st;
extern SignalStatus_T stub_gear_st;
extern SignalStatus_T stub_steer_st;

extern DiagEventStatus_T out_radar_l_evt;
extern DiagEventStatus_T out_radar_r_evt;
extern DiagEventStatus_T out_speed_evt;
extern DiagEventStatus_T out_turn_evt;
extern DiagEventStatus_T out_gear_evt;
extern DiagEventStatus_T out_steer_evt;

/* Usage: sil_runner_dia <rl,rr,spd,trn,gr,str> [more steps...] */
int main(int argc, char *argv[]) {
    memset(&Diagnostic_ARID_DEF, 0, sizeof(Diagnostic_ARID_DEF));
    Diagnostic_Init();

    printf("step,rl_evt,rr_evt,spd_evt,trn_evt,gr_evt,str_evt\n");
    for (int i = 1; i < argc; i++) {
        unsigned int rl, rr, spd, trn, gr, str;
        if (sscanf(argv[i], "%u,%u,%u,%u,%u,%u", &rl, &rr, &spd, &trn, &gr, &str) != 6) {
            fprintf(stderr, "Invalid step arg: %s\n", argv[i]);
            return 1;
        }
        stub_radar_l_st = (RadarStatus_T)rl;
        stub_radar_r_st = (RadarStatus_T)rr;
        stub_speed_st   = (SignalStatus_T)spd;
        stub_turn_st    = (SignalStatus_T)trn;
        stub_gear_st    = (SignalStatus_T)gr;
        stub_steer_st   = (SignalStatus_T)str;

        RE_Diagnostic_Run();

        printf("%d,%d,%d,%d,%d,%d,%d\n",
               i,
               out_radar_l_evt, out_radar_r_evt,
               out_speed_evt, out_turn_evt,
               out_gear_evt, out_steer_evt);
    }
    return 0;
}
