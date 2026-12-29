#ifndef BSW_INT_STUBS_H_
#define BSW_INT_STUBS_H_

#include "Std_Types.h"
#include "Can_GeneralTypes.h"

typedef struct {
    int                      init_count;
    int                      set_mode_count;
    Can_ControllerStateType  last_can_mode;
    Std_ReturnType           set_mode_ret;
    int                      write_count;
    Can_HwHandleType         last_hth;
    uint32                   last_can_id;
    uint8                    last_length;
    uint8                    last_data[8];
    Std_ReturnType           write_ret;
} BswIntCanSpy_T;

extern BswIntCanSpy_T g_int_can_spy;

void BswInt_Stubs_Reset(void);

#endif /* BSW_INT_STUBS_H_ */
