# Direct providers of the host. Backend contracts cross the service ABI.
function(exe_nxvm_dependencies target)
    set_property(TARGET "${target}" PROPERTY SHARED_DIRECT_PROVIDERS "${ARGN}")
endfunction()

exe_nxvm_dependencies(exe-nxvm-config lib-ini lib-base lib-storage)
exe_nxvm_dependencies(exe-nxvm-storage lib-types)
exe_nxvm_dependencies(exe-nxvm-product emulator-product lib-window lib-console)
exe_nxvm_dependencies(exe-nxvm exe-nxvm-storage exe-nxvm-config exe-nxvm-product
    lib-console lib-neutral-corpus emulator-snapshot lib-types kvm-types)
if(MINGW)
    get_property(host_dir TARGET exe-nxvm-services PROPERTY BINARY_DIR)
    exe_nxvm_dependencies(exe-nxvm-services "${host_dir}/services.a" lib-types kvm-types)
elseif(WIN32)
    exe_nxvm_dependencies(exe-nxvm-services exe-nxvm)
else()
    exe_nxvm_dependencies(exe-nxvm-services lib-types kvm-types)
endif()
