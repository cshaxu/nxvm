cmake_minimum_required(VERSION 3.23)
# One CPU scan supplies both the repository and package-local contracts.
execute_process(COMMAND "${RUNNER}" COMMAND_ERROR_IS_FATAL ANY)
file(COPY_FILE "${INVENTORY}" "${LOCAL_COPY}" ONLY_IF_DIFFERENT)
