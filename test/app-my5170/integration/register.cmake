# Exercise the real host and AT module in an isolated package with unchanged media.
# The boot/console observers remain single family integration harnesses.
project_add_console_integration_test(app-my5170-test-integration-my5170-console-lifecycle)
project_add_ini_integration_test(app-my5170-test-integration-ini-cmos-seed
    ibm-5170-model-339-1200k.ini)
project_add_ini_integration_test(session-ini-status-smoke
    ibm-5170-model-339-1200k.ini)
project_add_ini_boot_case(ibm-5170-model-339-1200k.ini)
