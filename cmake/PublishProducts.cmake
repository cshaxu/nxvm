# Repository composition owns publishing; shared packages remain independent.
# An indirect Core dependency alone does not qualify a hardware product.
set(repository_whp_products nxvm myob300 mypc110)

function(repository_publish_product app target filename)
    if(NOT WIN32 OR NOT CMAKE_BUILD_TYPE STREQUAL "Release")
        return()
    endif()
    add_custom_target(publish-${app}
        COMMAND "${CMAKE_COMMAND}" "-DINPUT=$<TARGET_FILE:${target}>"
            "-DOUTPUT=${CMAKE_SOURCE_DIR}/assets/${app}/${filename}"
            "-DPROJECT_ARTIFACT_ARCHITECTURE=${PROJECT_ARTIFACT_ARCHITECTURE}"
            -P "${CMAKE_SOURCE_DIR}/cmake/PublishProduct.cmake"
        DEPENDS ${target} VERBATIM)
    if(REPOSITORY_BUILD_WHP AND app IN_LIST repository_whp_products)
        if(NOT TARGET ${target}-whp)
            message(FATAL_ERROR "Missing WHP release target for ${app}")
        endif()
        if(NOT PROJECT_ARTIFACT_ARCHITECTURE STREQUAL "x64" OR NOT filename MATCHES "_x64[.]exe$")
            message(FATAL_ERROR "Hardware publication requires a versioned x64 product")
        endif()
        string(REGEX REPLACE "_x64[.]exe$" "_whp.exe" native_filename "${filename}")
        add_custom_target(publish-${app}-whp
            COMMAND "${CMAKE_COMMAND}" "-DNM=${CMAKE_NM}" "-DOBJDUMP=${CMAKE_OBJDUMP}"
                "-DBINARY=$<TARGET_FILE:${target}-whp>" -DOWNER=x86-core-whp
                -P "${CMAKE_SOURCE_DIR}/test/verify_machine_links.cmake"
            COMMAND "${CMAKE_COMMAND}" "-DINPUT=$<TARGET_FILE:${target}-whp>"
                "-DOUTPUT=${CMAKE_SOURCE_DIR}/assets/${app}/${native_filename}"
                -DPROJECT_ARTIFACT_ARCHITECTURE=x64
                -P "${CMAKE_SOURCE_DIR}/cmake/PublishProduct.cmake"
            DEPENDS ${target}-whp VERBATIM)
        add_dependencies(publish-${app} publish-${app}-whp)
    elseif(TARGET ${target}-whp)
        message(FATAL_ERROR "No WHP release is authorized for ${app}")
    endif()
endfunction()
