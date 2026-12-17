#include "x86-nxvm/machine/machine_interface.h"
#include "lib/types/types_interface.h"
#include "lib/types/file_interface.h"

#include "../../x86-nxvm/board-base/support/controller_fixture_interface.h"
#include "x86-nxvm/board-base/media_interface.h"
#include "x86-nxvm/machine/media/media_interface.h"
#include "../../x86-nxvm/machine/support/session_checks_interface.h"
#include "../support/model40_session_assets_interface.h"

#define MODEL40_FDD_BYTES (80u * 2u * 15u * 512u)
#define MODEL40_COMPATIBLE_MEDIA_BYTES (40u * 2u * 9u * 512u)

lib_i32 main(void)
{
    static lib_u8 image[MODEL40_FDD_BYTES];
    x86_nxvm_machine *model40 = LIB_NULL;
    x86_nxvm_machine *model40_360k = LIB_NULL;
    x86_nxvm_board_media_info info;
    lib_i32 failed = 1;

    if (vm_model40_fixture_create(&model40) != LIB_STATUS_OK ||
        model40 == LIB_NULL || test_x86_nxvm_session_observe(model40).construction->floppy_kind != X86_NXVM_BOARD_FLOPPY_525_1200K ||
        !test_x86_nxvm_session_fdd_matches(model40, 80u, 2u, 15u) ||
        test_x86_nxvm_session_floppy_info(model40).geometry.bytes_per_sector != 512u ||
        test_x86_nxvm_session_floppy_size(model40) != MODEL40_FDD_BYTES ||
        test_x86_nxvm_session_replace_floppy(model40, image, sizeof(image) - 1u) != LIB_STATUS_INVALID_ARGUMENT ||
        test_x86_nxvm_session_replace_floppy(model40, image, sizeof(image)) != LIB_STATUS_OK ||
        !test_x86_nxvm_session_query_floppy(model40, &info) ||
        !info.present || info.geometry.cylinders != 80u || info.geometry.heads != 2u ||
        info.geometry.sectors_per_track != 15u || info.geometry.bytes_per_sector != 512u)
        goto done;
    const x86_nxvm_board_fdc_config config = test_board_fdc_connection_config(test_x86_nxvm_session_observe(model40).board);
    if (config.irq != 6u || config.dma_channel != 2u) goto done;

    if (!test_x86_nxvm_session_reset(model40) ||
        !test_x86_nxvm_session_fdd_matches(model40, 80u, 2u, 15u) ||
        test_x86_nxvm_session_floppy_info(model40).geometry.bytes_per_sector != 512u ||
        !test_x86_nxvm_session_floppy_info(model40).present) goto done;

    {
        lib_u8 even_bytes[MYDESKPRO386_ROM_CHIP_BYTES] = {0};
        lib_u8 odd_bytes[MYDESKPRO386_ROM_CHIP_BYTES];
        static lib_u8 compatible_media[MODEL40_COMPATIBLE_MEDIA_BYTES];

        lib_memory_set(odd_bytes, 1, sizeof(odd_bytes));
        if (vm_model40_fixture_create_bytes_with_floppy_format(even_bytes, odd_bytes,
                X86_NXVM_MACHINE_FLOPPY_FORMAT_360K, &model40_360k) !=
                LIB_STATUS_OK || model40_360k == LIB_NULL ||
            test_x86_nxvm_session_observe(model40_360k).construction->floppy_kind != X86_NXVM_BOARD_FLOPPY_525_1200K ||
            test_x86_nxvm_session_observe(model40_360k).construction->media_kind != X86_NXVM_BOARD_FLOPPY_525_360K ||
            test_x86_nxvm_session_floppy_info(model40_360k).geometry.cylinders != 40u ||
            test_x86_nxvm_session_replace_floppy(model40_360k, compatible_media,
                sizeof(compatible_media)) != LIB_STATUS_OK) goto done;
    }

    failed = 0;

done:
    failed |= x86_nxvm_machine_destroy(model40_360k) != LIB_STATUS_OK;
    failed |= x86_nxvm_machine_destroy(model40) != LIB_STATUS_OK;
    if (failed) return 1;
    lib_c_printf("MODEL40-FDD-GEOMETRY:OK\n");
    lib_c_printf("MODEL40-FDD-MEDIA:OK\n");
    lib_c_printf("MODEL40-FDD-RESET-BINDING:OK\n");
    return 0;
}
