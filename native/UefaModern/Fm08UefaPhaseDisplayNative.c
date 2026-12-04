#include "Fm08UefaPhaseDisplayNative.h"
#include "Fm08UefaPhaseDisplay.h"
#include "Fm08UefaPickerNative.h"
#include "Fm08UefaDomesticRules.h"
int __cdecl fm08_uefa_phase_display_native_configure(void)
{
    fm08_uefa_phase_display_api a={0};a.abi=1;
    a.prepare=fm08_uefa_picker_native_prepare;a.prepare_stage=fm08_uefa_picker_native_prepare_stage;
    a.check=fm08_uefa_picker_native_check;
    a.table=(fm08_phase_table_fn)0x00DC9A30;
    a.settings=(fm08_phase_table_fn)0x00DC7FA0;
    a.rules=fm08_uefa_domestic_rules;
    a.byte=(fm08_phase_scalar_fn)0x00F451A0;
    a.dword=(fm08_phase_scalar_fn)0x00F451F0;
    a.line=(fm08_phase_line_fn)0x00DD4160;
    return fm08_uefa_phase_display_configure(&a);
}
