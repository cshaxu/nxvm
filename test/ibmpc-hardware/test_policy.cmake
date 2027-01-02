set(ibmpc-hardware_test_disk_write NONE)
set(test_layers lib kvm x86-core-base x86-core-soft ibmpc-hardware)
set(test_header_pattern "^board-base/qualification/machine_[0-9]+_timing_manifest_runner[.]c$")
set(test_generated_header [["cpu_timing_manifest_metadata_catalog.inc"]])
set(test_edge ibmpc_hardware_test_edge)
set(test_forbidden_link "lib_test_register[ \t\r\n]*\\([ \t\r\n]*ibmpc-hardware[ \t\r\n]+board-(at|xt)/[^)]*[ \t\r\n]+ibmpc-hardware-board-base")

function(ibmpc_hardware_test_edge relative dependency)
    if((relative MATCHES "^board-(at|xt)/" AND dependency MATCHES "^(board-base|machine|product)/") OR
       (relative MATCHES "^chips/" AND dependency MATCHES "^(board-[^/]+|machine|product)/"))
        lib_reject("Outward test component include: ${relative} -> ${dependency}")
    endif()
endfunction()
