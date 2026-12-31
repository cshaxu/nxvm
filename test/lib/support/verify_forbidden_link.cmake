cmake_minimum_required(VERSION 3.23)

# Run the real registration checks without enabling a compiler.
execute_process(COMMAND "${CMAKE_COMMAND}" -G Ninja -S "${ROOT}" -B "${WORK}"
    -DLIB_TEST_LINK_PROBE=ON "-DCMAKE_PROJECT_INCLUDE=${ROOT}/forbidden_link.cmake"
    RESULT_VARIABLE result OUTPUT_VARIABLE log ERROR_VARIABLE error)
if(result EQUAL 0 OR NOT log MATCHES "Checking forbidden test edge" OR
   NOT error MATCHES "${EXPECTED}")
    message(FATAL_ERROR "Expected ${EXPECTED}, got: ${log} ${error}")
endif()
