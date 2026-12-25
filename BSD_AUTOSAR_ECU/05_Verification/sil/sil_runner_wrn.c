#include <stdio.h>
#include "Warning.h"

extern BSDState_T stub_state_left;
extern BSDState_T stub_state_right;

extern LedState_T out_led_left;
extern LedState_T out_led_right;
extern BSDState_T out_warn_left;
extern BSDState_T out_warn_right;

/* Usage: sil_runner_wrn <stateL,stateR> [more steps...] */
int main(int argc, char *argv[]) {
    Warning_Init();

    printf("step,led_l,led_r,warn_l,warn_r\n");

    for (int i = 1; i < argc; i++) {
        unsigned int sl, sr;
        if (sscanf(argv[i], "%u,%u", &sl, &sr) != 2) {
            fprintf(stderr, "Invalid step arg: %s\n", argv[i]);
            return 1;
        }
        stub_state_left  = (BSDState_T)sl;
        stub_state_right = (BSDState_T)sr;

        Warning_Step();

        printf("%d,%d,%d,%d,%d\n",
               i, out_led_left, out_led_right, out_warn_left, out_warn_right);
    }
    return 0;
}