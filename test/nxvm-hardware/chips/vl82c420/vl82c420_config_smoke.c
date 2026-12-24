#include "nxvm-hardware/chips/vl82c420/vl82c420_interface.h"

static lib_bool nxvm_hardware_test_chips_vl82c420_unlock_block2(nxvm_hardware_chips_vl82c420_device *chip)
{
    nxvm_hardware_chips_vl82c420_observe_unlock_read(chip, NXVM_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_FC23);
    nxvm_hardware_chips_vl82c420_observe_unlock_read(chip, NXVM_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_F023);
    nxvm_hardware_chips_vl82c420_observe_unlock_read(chip, NXVM_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_C023);
    nxvm_hardware_chips_vl82c420_observe_unlock_read(chip, NXVM_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_0023);
    return nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u) ==
        LIB_STATUS_OK;
}

static lib_bool nxvm_hardware_test_chips_vl82c420_asmi_contract(nxvm_hardware_chips_vl82c420_device *chip)
{
    const lib_u8 configuration[][2u] = {
        {0xfau, 1u}, {0x84u, 0xeeu}, {0x85u, 0x15u}, {0xb5u, 4u}, {0xb6u, 0x80u}};
    lib_u8 value = 0u;

    if (!nxvm_hardware_test_chips_vl82c420_unlock_block2(chip)) return LIB_FALSE;
    for (lib_size index = 0u; index < sizeof(configuration) / sizeof(configuration[0]); ++index) {
        nxvm_hardware_chips_vl82c420_write_asmi(chip, 0x15eeu);
        if (nxvm_hardware_chips_vl82c420_smi_asserted(chip) ||
            nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2,
                configuration[index][0]) != LIB_STATUS_OK ||
            nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2,
                configuration[index][1]) != LIB_STATUS_OK) return LIB_FALSE;
    }
    nxvm_hardware_chips_vl82c420_write_asmi(chip, 0x15ecu);
    if (nxvm_hardware_chips_vl82c420_smi_asserted(chip)) return LIB_FALSE;
    nxvm_hardware_chips_vl82c420_relock(chip);
    nxvm_hardware_chips_vl82c420_write_asmi(chip, 0x15eeu);
    if (!nxvm_hardware_chips_vl82c420_smi_asserted(chip) || !nxvm_hardware_test_chips_vl82c420_unlock_block2(chip) ||
        nxvm_hardware_chips_vl82c420_read_register(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb7u, &value) !=
            LIB_STATUS_OK || value != 0x20u ||
        nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb7u) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xdfu) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_smi_asserted(chip)) return LIB_FALSE;
    /* A new source between acknowledge and EOSMI remains pending. */
    nxvm_hardware_chips_vl82c420_write_asmi(chip, 0x15eeu);
    if (nxvm_hardware_chips_vl82c420_smi_asserted(chip) ||
        nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xfau) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 1u) != LIB_STATUS_OK ||
        !nxvm_hardware_chips_vl82c420_smi_asserted(chip) ||
        nxvm_hardware_chips_vl82c420_read_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, &value) != LIB_STATUS_OK ||
        value != 0xffu) return LIB_FALSE;
    nxvm_hardware_chips_vl82c420_reset_protocol(chip);
    return !nxvm_hardware_chips_vl82c420_smi_asserted(chip);
}

static lib_bool nxvm_hardware_test_chips_vl82c420_resume_button_contract(nxvm_hardware_chips_vl82c420_device *chip)
{
    lib_u8 value = 0u;

    if (!nxvm_hardware_test_chips_vl82c420_unlock_block2(chip) ||
        nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xa0u) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xfbu) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0x48u) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xfau) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 1u) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_smi_asserted(chip) ||
        nxvm_hardware_chips_vl82c420_set_resume_button(chip, LIB_TRUE) ||
        nxvm_hardware_chips_vl82c420_suspend_refresh_enabled(chip) ||
        nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xffu) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0x82u) != LIB_STATUS_OK ||
        !nxvm_hardware_chips_vl82c420_suspend_refresh_enabled(chip) ||
        nxvm_hardware_chips_vl82c420_set_resume_button(chip, LIB_TRUE) ||
        nxvm_hardware_chips_vl82c420_set_resume_button(chip, LIB_FALSE) ||
        !nxvm_hardware_chips_vl82c420_suspend_refresh_enabled(chip)) return LIB_FALSE;
    nxvm_hardware_chips_vl82c420_relock(chip);
    if (!nxvm_hardware_chips_vl82c420_set_resume_button(chip, LIB_TRUE) ||
        nxvm_hardware_chips_vl82c420_suspend_refresh_enabled(chip) ||
        nxvm_hardware_chips_vl82c420_set_resume_button(chip, LIB_TRUE)) return LIB_FALSE;
    if (!nxvm_hardware_test_chips_vl82c420_unlock_block2(chip) ||
        nxvm_hardware_chips_vl82c420_read_register(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u, &value) !=
            LIB_STATUS_OK || value != 0xa8u ||
        nxvm_hardware_chips_vl82c420_read_register(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xfbu, &value) !=
            LIB_STATUS_OK || value != 0x48u ||
        nxvm_hardware_chips_vl82c420_read_register(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xffu, &value) !=
            LIB_STATUS_OK || value != 2u || nxvm_hardware_chips_vl82c420_smi_asserted(chip) ||
        nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xfau) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 1u) != LIB_STATUS_OK ||
        !nxvm_hardware_chips_vl82c420_smi_asserted(chip)) return LIB_FALSE;
    const lib_u8 registers[] = {0xb8u, 0xfbu};
    for (lib_size index = 0u; index < sizeof(registers); ++index) {
        if (nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, registers[index]) !=
                LIB_STATUS_OK ||
            nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0u) != LIB_STATUS_OK ||
            nxvm_hardware_chips_vl82c420_read_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, &value) !=
                LIB_STATUS_OK || value != 0u) return LIB_FALSE;
    }
    return !nxvm_hardware_chips_vl82c420_smi_asserted(chip) &&
        !nxvm_hardware_chips_vl82c420_set_resume_button(chip, LIB_TRUE) &&
        !nxvm_hardware_chips_vl82c420_set_resume_button(chip, LIB_FALSE);
}

lib_i32 main(void)
{
    nxvm_hardware_chips_vl82c420_device *chip = LIB_NULL;
    lib_u8 value = 0u;
    lib_bool failed = nxvm_hardware_chips_vl82c420_create(LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT;

    failed |= nxvm_hardware_chips_vl82c420_create(&chip) != LIB_STATUS_OK || chip == LIB_NULL;
    failed |= nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, 0x80u) !=
        LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, 0x5au) !=
        LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, 0u) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_read_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, &value) !=
        LIB_STATUS_OK || value != 0x5au ||
        nxvm_hardware_chips_vl82c420_selected_index(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, &value) !=
        LIB_STATUS_OK || value != 0u ||
        nxvm_hardware_chips_vl82c420_selected_index(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, LIB_NULL) !=
        LIB_STATUS_INVALID_ARGUMENT ||
        nxvm_hardware_chips_vl82c420_selected_index(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, &value) !=
        LIB_STATUS_INVALID_STATE;

    failed |= nxvm_hardware_chips_vl82c420_read_register(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_SCAMP,
            0u, LIB_NULL) != LIB_STATUS_INVALID_ARGUMENT ||
        nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, 2u) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_read_register(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, 0x80u,
            &value) != LIB_STATUS_OK || value != 0x5au ||
        nxvm_hardware_chips_vl82c420_read_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_SCAMP, &value) !=
            LIB_STATUS_OK || value != 0u ||
        nxvm_hardware_chips_vl82c420_read_register(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u,
            &value) != LIB_STATUS_INVALID_STATE;

    failed |= nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u) !=
        LIB_STATUS_INVALID_STATE;
    nxvm_hardware_chips_vl82c420_observe_unlock_read(chip, NXVM_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_FC23);
    nxvm_hardware_chips_vl82c420_observe_unlock_read(chip, NXVM_HARDWARE_CHIPS_VL82C420_UNLOCK_READ_C023);
    failed |= nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u) !=
        LIB_STATUS_INVALID_STATE;
    failed |= !nxvm_hardware_test_chips_vl82c420_unlock_block2(chip) ||
        nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0x3cu) !=
        LIB_STATUS_OK;
    nxvm_hardware_chips_vl82c420_relock(chip);
    failed |= nxvm_hardware_chips_vl82c420_read_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, &value) !=
        LIB_STATUS_INVALID_STATE;

    failed |= !nxvm_hardware_test_chips_vl82c420_unlock_block2(chip) ||
        nxvm_hardware_chips_vl82c420_read_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, &value) !=
        LIB_STATUS_OK || value != 0x3cu;
    failed |= nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_ECED, 0x02u) !=
        LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_write_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_ECED, 0x0bu) !=
        LIB_STATUS_OK;
    nxvm_hardware_chips_vl82c420_reset_protocol(chip);
    failed |= nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_BLOCK2, 0xb8u) !=
        LIB_STATUS_INVALID_STATE ||
        nxvm_hardware_chips_vl82c420_select(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_ECED, 0x02u) != LIB_STATUS_OK ||
        nxvm_hardware_chips_vl82c420_read_selected(chip, NXVM_HARDWARE_CHIPS_VL82C420_BANK_ECED, &value) !=
        LIB_STATUS_OK || value != 0x0bu;
    failed |= !nxvm_hardware_test_chips_vl82c420_asmi_contract(chip);
    failed |= !nxvm_hardware_test_chips_vl82c420_resume_button_contract(chip);
    nxvm_hardware_chips_vl82c420_destroy(chip);
    return failed ? 1 : 0;
}
