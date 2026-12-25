#include "kvm/base/publisher_interface.h"
#include "lib/types/text_interface.h"
#include "lib/types/test_interface.h"

#include "product/command_interface.h"
#include "emulator/machine/machine_interface.h"
#include "machine/driver_interface.h"
#include "lib/base/sync_interface.h"
#include "lib/storage/file_interface.h"

static void app_mynes_test_integration_wait_state(emulator_machine *machine, emulator_machine_state state)
{ lib_u32 i; for (i=0u;i<1000u;++i) { if (emulator_machine_state_get(machine)==state) return; lib_base_sync_sleep_milliseconds(1u); } lib_test_assert(0); }
static void app_mynes_test_integration_write_rom(void)
{ lib_u8 b[16400]={0}; lib_storage_file_writer*w=0; b[0]='N';b[1]='E';b[2]='S';b[3]=0x1a;b[4]=1;b[16]=0xea;b[16396]=0;b[16397]=0x80; lib_test_assert(lib_storage_file_writer_open("mynes-app-snapshot.nes",LIB_STORAGE_FILE_WRITER_TRUNCATE,&w)==LIB_STATUS_OK);lib_test_assert(lib_storage_file_writer_write(w,b,sizeof(b))==LIB_STATUS_OK);lib_test_assert(lib_storage_file_writer_close(&w)==LIB_STATUS_OK); }
int main(void)
{ app_mynes_machine_driver*d=0;emulator_machine*m=0;emulator_machine_driver cd;app_mynes_product_command_context app;emulator_session_command_result result;
 app_mynes_test_integration_write_rom();lib_test_assert(app_mynes_machine_driver_create(&d,&(app_mynes_machine_driver_options){0})==LIB_STATUS_OK);lib_test_assert(app_mynes_machine_driver_make_driver(d,&cd)==LIB_STATUS_OK);kvm_base_publisher publisher;
lib_test_assert(kvm_base_publisher_initialize(&publisher) == LIB_STATUS_OK);
lib_test_assert(emulator_machine_create(&cd, kvm_base_publisher_output(&publisher), &m)==LIB_STATUS_OK);lib_test_assert(emulator_machine_set_removable_media(m,"mynes-app-snapshot.nes",LIB_STORAGE_MEDIUM_READONLY));lib_test_assert(emulator_machine_reset(m));app_mynes_test_integration_wait_state(m,EMULATOR_MACHINE_PAUSED);app_mynes_product_command_initialize(&app,m,LIB_TRUE);
 app_mynes_product_command_submit_line(&app,EMULATOR_SESSION_MACHINE_PAUSED,"save mynes-app-snapshot.mns",&result);lib_test_assert(lib_text_compare(result.text,"Machine saved and paused.\r\n")==0);app_mynes_test_integration_wait_state(m,EMULATOR_MACHINE_PAUSED);lib_test_assert(emulator_machine_resume(m));app_mynes_test_integration_wait_state(m,EMULATOR_MACHINE_RUNNING);
 app_mynes_product_command_submit_line(&app,EMULATOR_SESSION_MACHINE_RUNNING,"save mynes-app-snapshot.mns",&result);lib_test_assert(result.text[0]=='\0' && !result.arm_prompt);app_mynes_test_integration_wait_state(m,EMULATOR_MACHINE_PAUSED);app_mynes_product_command_note_runtime(&app,EMULATOR_SESSION_MACHINE_RUNNING,EMULATOR_SESSION_MACHINE_PAUSED,&result);lib_test_assert(lib_text_compare(result.text,"Machine saved and paused.\r\n")==0);lib_test_assert(emulator_machine_stop(m));app_mynes_test_integration_wait_state(m,EMULATOR_MACHINE_STOPPED);
 app_mynes_product_command_submit_line(&app,EMULATOR_SESSION_MACHINE_STOPPED,"load mynes-app-snapshot.mns",&result);lib_test_assert(result.text[0]=='\0' && !result.arm_prompt);app_mynes_test_integration_wait_state(m,EMULATOR_MACHINE_PAUSED);app_mynes_product_command_note_runtime(&app,EMULATOR_SESSION_MACHINE_STOPPED,EMULATOR_SESSION_MACHINE_PAUSED,&result);lib_test_assert(lib_text_compare(result.text,"Machine loaded and paused.\r\n")==0);lib_test_assert(emulator_machine_stop(m));app_mynes_test_integration_wait_state(m,EMULATOR_MACHINE_STOPPED);
 app_mynes_product_command_submit_line(&app,EMULATOR_SESSION_MACHINE_STOPPED,"load missing.mns",&result);lib_test_assert(lib_text_compare(result.text,"Cannot load machine state.\r\n")==0);lib_test_assert(emulator_machine_state_get(m)==EMULATOR_MACHINE_STOPPED);lib_test_assert(emulator_machine_shutdown(m)==LIB_STATUS_OK);lib_test_assert(emulator_machine_destroy(m)==LIB_STATUS_OK);
kvm_base_publisher_dispose(&publisher);lib_test_assert(app_mynes_machine_driver_destroy(d)==LIB_STATUS_OK);return 0; }
