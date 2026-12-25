#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "VehicleSignals.h"

extern uint16 stub_speed_raw;
extern sint16 stub_steer_raw;
extern uint8  stub_turn_raw;
extern uint8  stub_gear_raw;

extern float32        out_speed;
extern SignalStatus_T out_speed_status;
extern float32        out_steer;
extern SignalStatus_T out_steer_status;
extern TurnSignal_T   out_turn;
extern SignalStatus_T out_turn_status;
extern Gear_T         out_gear;
extern SignalStatus_T out_gear_status;

/* Usage: sil_runner_vsg <speed_raw,steer_raw,turn_raw,gear_raw> [more steps...] */
int main(int argc, char *argv[]) {
    memset(&VehicleSignals_ARID_DEF, 0, sizeof(VehicleSignals_ARID_DEF));
    VehicleSignals_Init();

    printf("step,speed,speed_st,steer,steer_st,turn,turn_st,gear,gear_st\n");

    for (int i = 1; i < argc; i++) {
        unsigned int spd, trn, gr;
        int str;
        if (sscanf(argv[i], "%u,%d,%u,%u", &spd, &str, &trn, &gr) != 4) {
            fprintf(stderr, "Invalid step arg: %s\n", argv[i]);
            return 1;
        }
        stub_speed_raw = (uint16)spd;
        stub_steer_raw = (sint16)str;
        stub_turn_raw  = (uint8)trn;
        stub_gear_raw  = (uint8)gr;

        RE_VehicleSignals_Run();

        printf("%d,%.2f,%d,%.1f,%d,%d,%d,%d,%d\n",
               i, out_speed, out_speed_status,
               out_steer, out_steer_status,
               out_turn, out_turn_status,
               out_gear, out_gear_status);
    }
    return 0;
}