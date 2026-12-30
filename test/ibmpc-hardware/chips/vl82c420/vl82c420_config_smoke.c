#include "ibmpc-hardware/chips/vl82c420/vl82c420_interface.h"

static lib_bool ibmpc_hardware_test_chips_vl82c420_unlock_block2(ibmpc_hardware_chips_vl82c420_device *chip)
{
    ibmpc_hardware_chips_vl82c420_observe_unlock_read(chip, IBMPC_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_FC23);
    ibmpc_hardware_chips_vl82c420_observe_unlock_read(chip, IBMPC_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_F023);
    ibmpc_hardware_chips_vl82c420_observe_unlock_read(chip, IBMPC_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_C023);
    ibmpc_hardware_chips_vl82c420_observe_unlock_read(chip, IBMPC_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_0023);
    return ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u) ==
        LIB_STATUS_OK;
}

static lib_bool ibmpc_hardware_test_chips_vl82c420_asmi_contract(ibmpc_hardware_chips_vl82c420_device *chip)
{
    const lib_u8 configuration[][2u] = {
        {0xfau, 1u}, {0x84u, 0xeeu}, {0x85u, 0x15u}, {0xb5u, 4u}, {0xb6u, 0x80u}};
    lib_u8 value = 0u;

    if (!ibmpc_hardware_test_chips_vl82c420_unlock_block2(chip)) return LIB_FALSE;
    for (lib_size index = 0u; index < sizeof(configuration) / sizeof(configuration[0]); ++index) {
        ibmpc_hardware_chips_vl82c420_write_asmi(chip, 0x15eeu);
        if (ibmpc_hardware_chips_vl82c420_smi_asserted(chip) ||
            ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2,
                configuration[index][0]) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2,
                configuration[index][1]) != LIB_STATUS_OK) return LIB_FALSE;
    }
    ibmpc_hardware_chips_vl82c420_write_asmi(chip, 0x15ecu);
    if (ibmpc_hardware_chips_vl82c420_smi_asserted(chip)) return LIB_FALSE;
    ibmpc_hardware_chips_vl82c420_relock(chip);
    ibmpc_hardware_chips_vl82c420_write_asmi(chip, 0x15eeu);
    if (!ibmpc_hardware_chips_vl82c420_smi_asserted(chip) || !ibmpc_hardware_test_chips_vl82c420_unlock_block2(chip) ||
        ibmpc_hardware_chips_vl82c420_read_register(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb7u, &value) !=
            LIB_STATUS_OK || value != 0x20u ||
        ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb7u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xdfu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_smi_asserted(chip)) return LIB_FALSE;
    /* A new source between acknowledge and EOSMI remains pending. */
    ibmpc_hardware_chips_vl82c420_write_asmi(chip, 0x15eeu);
    if (ibmpc_hardware_chips_vl82c420_smi_asserted(chip) ||
        ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xfau) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 1u) != LIB_STATUS_OK ||
        !ibmpc_hardware_chips_vl82c420_smi_asserted(chip) ||
        ibmpc_hardware_chips_vl82c420_read_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, &value) != LIB_STATUS_OK ||
        value != 0xffu) return LIB_FALSE;
    ibmpc_hardware_chips_vl82c420_reset_protocol(chip);
    return !ibmpc_hardware_chips_vl82c420_smi_asserted(chip);
}

static lib_bool ibmpc_hardware_test_chips_vl82c420_resume_button_contract(ibmpc_hardware_chips_vl82c420_device *chip)
{
    lib_u8 value = 0u;

    if (!ibmpc_hardware_test_chips_vl82c420_unlock_block2(chip) ||
        ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xa0u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xfbu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0x48u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xfau) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 1u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_smi_asserted(chip) ||
        ibmpc_hardware_chips_vl82c420_set_resume_button(chip, LIB_TRUE) ||
        ibmpc_hardware_chips_vl82c420_suspend_refresh_enabled(chip) ||
        ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xffu) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0x82u) != LIB_STATUS_OK ||
        !ibmpc_hardware_chips_vl82c420_suspend_refresh_enabled(chip) ||
        ibmpc_hardware_chips_vl82c420_set_resume_button(chip, LIB_TRUE) ||
        ibmpc_hardware_chips_vl82c420_set_resume_button(chip, LIB_FALSE) ||
        !ibmpc_hardware_chips_vl82c420_suspend_refresh_enabled(chip)) return LIB_FALSE;
    ibmpc_hardware_chips_vl82c420_relock(chip);
    if (!ibmpc_hardware_chips_vl82c420_set_resume_button(chip, LIB_TRUE) ||
        ibmpc_hardware_chips_vl82c420_suspend_refresh_enabled(chip) ||
        ibmpc_hardware_chips_vl82c420_set_resume_button(chip, LIB_TRUE)) return LIB_FALSE;
    if (!ibmpc_hardware_test_chips_vl82c420_unlock_block2(chip) ||
        ibmpc_hardware_chips_vl82c420_read_register(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u, &value) !=
            LIB_STATUS_OK || value != 0xa8u ||
        ibmpc_hardware_chips_vl82c420_read_register(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xfbu, &value) !=
            LIB_STATUS_OK || value != 0x48u ||
        ibmpc_hardware_chips_vl82c420_read_register(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xffu, &value) !=
            LIB_STATUS_OK || value != 2u || ibmpc_hardware_chips_vl82c420_smi_asserted(chip) ||
        ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xfau) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 1u) != LIB_STATUS_OK ||
        !ibmpc_hardware_chips_vl82c420_smi_asserted(chip)) return LIB_FALSE;
    const lib_u8 registers[] = {0xb8u, 0xfbu};
    for (lib_size index = 0u; index < sizeof(registers); ++index) {
        if (ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, registers[index]) !=
                LIB_STATUS_OK ||
            ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0u) != LIB_STATUS_OK ||
            ibmpc_hardware_chips_vl82c420_read_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, &value) !=
                LIB_STATUS_OK || value != 0u) return LIB_FALSE;
    }
    return !ibmpc_hardware_chips_vl82c420_smi_asserted(chip) &&
        !ibmpc_hardware_chips_vl82c420_set_resume_button(chip, LIB_TRUE) &&
        !ibmpc_hardware_chips_vl82c420_set_resume_button(chip, LIB_FALSE);
}

lib_i32 main(void)
{
    ibmpc_hardware_chips_vl82c420_device *chip = LIB_NULL;
    lib_u8 value = 0u;
    lib_bool failed = ibmpc_hardware_chips_vl82c420_create(LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT;

    failed |= ibmpc_hardware_chips_vl82c420_create(&chip) != LIB_STATUS_OK || chip == LIB_NULL;
    failed |= ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, 0x80u) !=
        LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, 0x5au) !=
        LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, 0u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_read_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, &value) !=
        LIB_STATUS_OK || value != 0x5au ||
        ibmpc_hardware_chips_vl82c420_selected_index(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, &value) !=
        LIB_STATUS_OK || value != 0u ||
        ibmpc_hardware_chips_vl82c420_selected_index(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, LIB_NULL) !=
        LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_chips_vl82c420_selected_index(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, &value) !=
        LIB_STATUS_INVALID_STATE;

    failed |= ibmpc_hardware_chips_vl82c420_read_register(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_SCAMP,
            0u, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT ||
        ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, 2u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_read_register(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, 0x80u,
            &value) != LIB_STATUS_OK || value != 0x5au ||
        ibmpc_hardware_chips_vl82c420_read_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, &value) !=
            LIB_STATUS_OK || value != 0u ||
        ibmpc_hardware_chips_vl82c420_read_register(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u,
            &value) != LIB_STATUS_INVALID_STATE;

    failed |= ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u) !=
        LIB_STATUS_INVALID_STATE;
    ibmpc_hardware_chips_vl82c420_observe_unlock_read(chip, IBMPC_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_FC23);
    ibmpc_hardware_chips_vl82c420_observe_unlock_read(chip, IBMPC_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_C023);
    failed |= ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u) !=
        LIB_STATUS_INVALID_STATE;
    failed |= !ibmpc_hardware_test_chips_vl82c420_unlock_block2(chip) ||
        ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0x3cu) !=
        LIB_STATUS_OK;
    ibmpc_hardware_chips_vl82c420_relock(chip);
    failed |= ibmpc_hardware_chips_vl82c420_read_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, &value) !=
        LIB_STATUS_INVALID_STATE;

    failed |= !ibmpc_hardware_test_chips_vl82c420_unlock_block2(chip) ||
        ibmpc_hardware_chips_vl82c420_read_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, &value) !=
        LIB_STATUS_OK || value != 0x3cu;
    failed |= ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_ECED, 0x02u) !=
        LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_write_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_ECED, 0x0bu) !=
        LIB_STATUS_OK;
    ibmpc_hardware_chips_vl82c420_reset_protocol(chip);
    failed |= ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u) !=
        LIB_STATUS_INVALID_STATE ||
        ibmpc_hardware_chips_vl82c420_select(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_ECED, 0x02u) != LIB_STATUS_OK ||
        ibmpc_hardware_chips_vl82c420_read_selected(chip, IBMPC_HARDWARE_CHIPS_VL82C420_BANK_ECED, &value) !=
        LIB_STATUS_OK || value != 0x0bu;
    failed |= !ibmpc_hardware_test_chips_vl82c420_asmi_contract(chip);
    failed |= !ibmpc_hardware_test_chips_vl82c420_resume_button_contract(chip);
    ibmpc_hardware_chips_vl82c420_destroy(chip);
    return failed ? 1 : 0;
}
