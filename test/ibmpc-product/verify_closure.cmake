cmake_minimum_required(VERSION 3.23)

foreach(file IN LISTS HEADERS)
    file(READ "${file}" deps)
    string(FIND "${deps}" "${file}:" start)
    if(NOT start EQUAL 0 OR (file MATCHES "^(hotkey|floppy|extensions|command_extensions)" AND deps MATCHES "x86-debug/|ibmpc-product/command_interface") OR
       (file MATCHES "^(command|floppy)" AND deps MATCHES "ibmpc-product/hotkey") OR
       (file MATCHES "^hotkey" AND deps MATCHES "ibmpc-product/(command_extensions|extensions|entry|floppy)"))
        message(FATAL_ERROR "Unexpected PC header closure: ${deps}")
    endif()
endforeach()

foreach(target IN ITEMS hotkey hotkey-policy)
    file(READ "ibmpc-product-test-${target}.map" map)
    if(map MATCHES "x86-debug|ibmpc-product-(entry|command|floppy)|libemulator-(session|product[.])|libkvm-(console|window|session)" OR
       (target STREQUAL "hotkey" AND map MATCHES "ibmpc_product_hotkey_configure|emulator_product_monitor_request_lifecycle") OR
       (target STREQUAL "hotkey-policy" AND NOT map MATCHES "ibmpc_product_hotkey_configure"))
        message(FATAL_ERROR "Unexpected Hotkey link closure: ${target}")
    endif()
endforeach()
