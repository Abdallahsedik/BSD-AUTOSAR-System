#include <stdio.h>
#include <string.h>
#include "../../04_STM32_Application/App_layer/Rte_Type.h"
#include "Algorithm.h"

extern float32        stub_dist_l;
extern RadarStatus_T  stub_st_l;
extern float32        stub_dist_r;
extern RadarStatus_T  stub_st_r;
extern float32        stub_speed;
extern SignalStatus_T stub_spd_st;
extern TurnSignal_T   stub_turn;
extern SignalStatus_T stub_turn_st;

extern BSDState_T out_state_l;
extern BSDState_T out_state_r;

/* Usage: sil_runner_alg <distL,stL,distR,stR,speed,spdSt,turn,turnSt> [more steps...] */
int main(int argc, char *argv[]) {
    memset(&Algorithm_ARID_DEF, 0, sizeof(Algorithm_ARID_DEF));
    Algorithm_Init();

    printf("step,state_l,state_r\n");
    for (int i = 1; i < argc; i++) {
        float dl, dr, spd;
        unsigned int sl, sr, spds, trn, trns;
        if (sscanf(argv[i], "%f,%u,%f,%u,%f,%u,%u,%u",
                   &dl, &sl, &dr, &sr, &spd, &spds, &trn, &trns) != 8) {
            fprintf(stderr, "Invalid step arg: %s\n", argv[i]);
            return 1;
        }
        stub_dist_l  = (float32)dl;
        stub_st_l    = (RadarStatus_T)sl;
        stub_dist_r  = (float32)dr;
        stub_st_r    = (RadarStatus_T)sr;
        stub_speed   = (float32)spd;
        stub_spd_st  = (SignalStatus_T)spds;
        stub_turn    = (TurnSignal_T)trn;
        stub_turn_st = (SignalStatus_T)trns;

        RE_Algorithm_Run();

        printf("%d,%d,%d\n", i, out_state_l, out_state_r);
    }
    return 0;
}
