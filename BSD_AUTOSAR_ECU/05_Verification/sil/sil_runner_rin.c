#include <stdio.h>
#include "RadarInput.h"

extern Distance_Raw_T stub_dist_left_raw;
extern Status_Raw_T   stub_status_left_raw;
extern Distance_Raw_T stub_dist_right_raw;
extern Status_Raw_T   stub_status_right_raw;

extern Distance_m_T   out_dist_left;
extern RadarStatus_T  out_status_left;
extern Distance_m_T   out_dist_right;
extern RadarStatus_T  out_status_right;

/* Usage: sil_runner_rin <distL,stL,distR,stR> [more steps...] */
int main(int argc, char *argv[]) {
    RadarInput_Init();

    printf("step,dist_l,st_l,dist_r,st_r\n");

    for (int i = 1; i < argc; i++) {
        unsigned int dl, sl, dr, sr;
        if (sscanf(argv[i], "%u,%u,%u,%u", &dl, &sl, &dr, &sr) != 4) {
            fprintf(stderr, "Invalid step arg: %s\n", argv[i]);
            return 1;
        }
        stub_dist_left_raw    = (Distance_Raw_T)dl;
        stub_status_left_raw  = (Status_Raw_T)sl;
        stub_dist_right_raw   = (Distance_Raw_T)dr;
        stub_status_right_raw = (Status_Raw_T)sr;

        RE_RadarInput_Run();

        printf("%d,%.2f,%d,%.2f,%d\n",
               i, (float)out_dist_left, out_status_left, (float)out_dist_right, out_status_right);
    }
    return 0;
}