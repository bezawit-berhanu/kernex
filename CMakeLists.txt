cmake_minimum_required(VERSION 3.21)

project(kernex
  VERSION 0.2.0
  DESCRIPTION "KERNEX - Kernel-aware Networked Memory Extension System"
  LANGUAGES C CXX
)

include(cmake/ProjectOptions.cmake)
include(cmake/CompilerWarnings.cmake)
include(cmake/Dependencies.cmake)

execute_process(
  COMMAND git rev-parse --short HEAD
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
  OUTPUT_VARIABLE KERNEX_GIT_HASH
  OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET
)
if(NOT KERNEX_GIT_HASH)
  set(KERNEX_GIT_HASH "unknown")
endif()

# Portable Core Library
add_library(kernex_core STATIC
  src/core/error.cpp
  src/core/version.cpp
  src/core/clock.cpp
  src/core/capability.cpp
  src/core/logging.cpp
  src/core/config.cpp
  src/core/backup.cpp
)
target_include_directories(kernex_core PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_compile_definitions(kernex_core PRIVATE
  KERNEX_VERSION_STRING="${PROJECT_VERSION}"
  KERNEX_GIT_COMMIT="${KERNEX_GIT_HASH}"
  KERNEX_BUILD_TYPE="$<CONFIG>"
)
kernex_set_warnings(kernex_core)

# SQLite Metadata Persistence Library
add_library(kernex_db STATIC
  src/db/database.cpp
  src/db/migrations.cpp
  src/db/repositories.cpp
)
target_include_directories(kernex_db PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(kernex_db PUBLIC kernex_core kernex_sqlite3)
kernex_set_warnings(kernex_db)

# Platform Adapter Library
add_library(kernex_platform STATIC
  src/platform/linux_proc_parser.cpp
  src/platform/linux_adapter.cpp
  src/platform/windows_adapter.cpp
  src/platform/adapter_factory.cpp
  src/platform/systemd_service.cpp
)
target_include_directories(kernex_platform PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(kernex_platform PUBLIC kernex_core)
kernex_set_warnings(kernex_platform)

# Monitoring & Diagnostics Library
add_library(kernex_monitor STATIC
  src/monitor/history.cpp
  src/monitor/sampler.cpp
  src/monitor/pressure_classifier.cpp
  src/monitor/diagnosis.cpp
  src/monitor/diagnostics_bundle.cpp
)
target_include_directories(kernex_monitor PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(kernex_monitor PUBLIC kernex_core kernex_platform)
kernex_set_warnings(kernex_monitor)

# CLI Library
add_library(kernex_cli_lib STATIC
  src/cli/formatter.cpp
  src/cli/router.cpp
  src/cli/commands/cmd_help_version.cpp
  src/cli/commands/cmd_status.cpp
  src/cli/commands/cmd_monitor.cpp
  src/cli/commands/cmd_diagnose.cpp
  src/cli/commands/cmd_logs.cpp
  src/cli/commands/cmd_tiers.cpp
  src/cli/commands/cmd_config.cpp
  src/cli/commands/cmd_lifecycle.cpp
  src/cli/commands/cmd_placeholders.cpp
)
target_include_directories(kernex_cli_lib PUBLIC ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(kernex_cli_lib PUBLIC kernex_core kernex_db kernex_platform kernex_monitor)
kernex_set_warnings(kernex_cli_lib)

# Executables
add_executable(kernex src/cli/main.cpp)
target_link_libraries(kernex PRIVATE kernex_cli_lib)
kernex_set_warnings(kernex)

add_executable(kernexd
  src/service/daemon.cpp
  src/service/health.cpp
)
target_include_directories(kernexd PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(kernexd PRIVATE kernex_core kernex_platform kernex_monitor)
kernex_set_warnings(kernexd)

# Tests
if(KERNEX_BUILD_TESTS)
  enable_testing()

  function(kernex_add_unit_test test_name test_source)
    add_executable(${test_name} ${test_source})
    target_include_directories(${test_name} PRIVATE ${CMAKE_SOURCE_DIR}/tests)
    target_compile_definitions(${test_name} PRIVATE
      KERNEX_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
    )
    target_link_libraries(${test_name} PRIVATE
      kernex_core kernex_db kernex_platform kernex_monitor kernex_cli_lib
    )
    kernex_set_warnings(${test_name})
    add_test(NAME ${test_name} COMMAND ${test_name})
  endfunction()

  kernex_add_unit_test(test_result_and_error tests/unit/test_result_and_error.cpp)
  kernex_add_unit_test(test_capability tests/unit/test_capability.cpp)
  kernex_add_unit_test(test_clock tests/unit/test_clock.cpp)
  kernex_add_unit_test(test_logging tests/unit/test_logging.cpp)
  kernex_add_unit_test(test_config tests/unit/test_config.cpp)
  kernex_add_unit_test(test_version tests/unit/test_version.cpp)
  kernex_add_unit_test(test_linux_meminfo_parser tests/unit/test_linux_meminfo_parser.cpp)
  kernex_add_unit_test(test_linux_psi_parser tests/unit/test_linux_psi_parser.cpp)
  kernex_add_unit_test(test_linux_proc_io_cpu_parser tests/unit/test_linux_proc_io_cpu_parser.cpp)
  kernex_add_unit_test(test_vmstat_parser tests/unit/test_vmstat_parser.cpp)
  kernex_add_unit_test(test_linux_loadavg_parser tests/unit/test_linux_loadavg_parser.cpp)
  kernex_add_unit_test(test_linux_adapter_fixtures tests/unit/test_linux_adapter_fixtures.cpp)
  kernex_add_unit_test(test_windows_adapter tests/unit/test_windows_adapter.cpp)
  kernex_add_unit_test(test_history_ring_buffer tests/unit/test_history_ring_buffer.cpp)
  kernex_add_unit_test(test_sampler tests/unit/test_sampler.cpp)
  kernex_add_unit_test(test_pressure_classifier tests/unit/test_pressure_classifier.cpp)
  kernex_add_unit_test(test_diagnosis tests/unit/test_diagnosis.cpp)
  kernex_add_unit_test(test_diagnostics_bundle tests/unit/test_diagnostics_bundle.cpp)
  kernex_add_unit_test(test_database tests/unit/test_database.cpp)
  kernex_add_unit_test(test_cli_router tests/unit/test_cli_router.cpp)
  kernex_add_unit_test(test_formatter tests/unit/test_formatter.cpp)
  kernex_add_unit_test(test_tier_discovery tests/unit/test_tier_discovery.cpp)
  kernex_add_unit_test(test_service_lifecycle_types tests/unit/test_service_lifecycle_types.cpp)
  kernex_add_unit_test(test_cli_monitor_and_logs tests/unit/test_cli_monitor_and_logs.cpp)
  kernex_add_unit_test(test_cli_diagnose_export tests/unit/test_cli_diagnose_export.cpp)
  kernex_add_unit_test(test_db_transactions_and_errors tests/unit/test_db_transactions_and_errors.cpp)
  kernex_add_unit_test(test_log_redaction_patterns tests/unit/test_log_redaction_patterns.cpp)
  kernex_add_unit_test(test_meminfo_overflow_and_units tests/unit/test_meminfo_overflow_and_units.cpp)
  kernex_add_unit_test(test_psi_boundary_values tests/unit/test_psi_boundary_values.cpp)
  kernex_add_unit_test(test_cpu_edge_cases tests/unit/test_cpu_edge_cases.cpp)
  kernex_add_unit_test(test_diskstats_edge_cases tests/unit/test_diskstats_edge_cases.cpp)
  kernex_add_unit_test(test_history_concurrency tests/unit/test_history_concurrency.cpp)
  kernex_add_unit_test(test_diagnosis_correlation tests/unit/test_diagnosis_correlation.cpp)
  kernex_add_unit_test(test_bundle_file_write tests/unit/test_bundle_file_write.cpp)
  kernex_add_unit_test(test_sampler_stats tests/unit/test_sampler_stats.cpp)
  kernex_add_unit_test(test_high_pressure_fixtures tests/unit/test_high_pressure_fixtures.cpp)
  kernex_add_unit_test(test_status_db_persistence tests/unit/test_status_db_persistence.cpp)
  kernex_add_unit_test(test_cli_exit_codes tests/unit/test_cli_exit_codes.cpp)
  kernex_add_unit_test(test_config_json tests/unit/test_config_json.cpp)
  kernex_add_unit_test(test_error_formatting tests/unit/test_error_formatting.cpp)
  kernex_add_unit_test(test_log_severity_filtering tests/unit/test_log_severity_filtering.cpp)
  kernex_add_unit_test(test_metrics_defaults tests/unit/test_metrics_defaults.cpp)
  kernex_add_unit_test(test_pid_status_edge_cases tests/unit/test_pid_status_edge_cases.cpp)
  kernex_add_unit_test(test_capability_states tests/unit/test_capability_states.cpp)
  kernex_add_unit_test(test_clock_formatting tests/unit/test_clock_formatting.cpp)
  kernex_add_unit_test(test_diagnosis_states tests/unit/test_diagnosis_states.cpp)
  kernex_add_unit_test(test_formatter_bytes_edge_cases tests/unit/test_formatter_bytes_edge_cases.cpp)
  kernex_add_unit_test(test_router_all_placeholders tests/unit/test_router_all_placeholders.cpp)
  kernex_add_unit_test(test_result_void_specialization tests/unit/test_result_void_specialization.cpp)
  kernex_add_unit_test(test_logger_json_escaping tests/unit/test_logger_json_escaping.cpp)
  kernex_add_unit_test(test_capability_json_escaping tests/unit/test_capability_json_escaping.cpp)
  kernex_add_unit_test(test_diagnosis_json_escaping tests/unit/test_diagnosis_json_escaping.cpp)
  kernex_add_unit_test(test_history_clear_and_empty tests/unit/test_history_clear_and_empty.cpp)
  kernex_add_unit_test(test_router_empty_args tests/unit/test_router_empty_args.cpp)
  kernex_add_unit_test(test_config_profiles tests/unit/test_config_profiles.cpp)
  kernex_add_unit_test(test_meminfo_swap_zero tests/unit/test_meminfo_swap_zero.cpp)
  kernex_add_unit_test(test_psi_total_overflow tests/unit/test_psi_total_overflow.cpp)
  kernex_add_unit_test(test_loadavg_partial tests/unit/test_loadavg_partial.cpp)
  kernex_add_unit_test(test_diskstats_multiple_devices tests/unit/test_diskstats_multiple_devices.cpp)
  kernex_add_unit_test(test_pid_status_no_swap tests/unit/test_pid_status_no_swap.cpp)
  kernex_add_unit_test(test_cli_unknown_options tests/unit/test_cli_unknown_options.cpp)
  kernex_add_unit_test(test_db_config_overwrite tests/unit/test_db_config_overwrite.cpp)
  kernex_add_unit_test(test_db_metric_null_fields tests/unit/test_db_metric_null_fields.cpp)
  kernex_add_unit_test(test_config_set_get tests/unit/test_config_set_get.cpp)
  kernex_add_unit_test(test_db_v2_migration tests/unit/test_db_v2_migration.cpp)
  kernex_add_unit_test(test_linux_swaps_zram_zswap tests/unit/test_linux_swaps_zram_zswap.cpp)
  kernex_add_unit_test(test_cli_tiers tests/unit/test_cli_tiers.cpp)
  kernex_add_unit_test(test_config_backup_and_cli tests/unit/test_config_backup_and_cli.cpp)
  kernex_add_unit_test(test_systemd_lifecycle tests/unit/test_systemd_lifecycle.cpp)
  add_executable(test_service_health tests/unit/test_service_health.cpp src/service/health.cpp)
  target_include_directories(test_service_health PRIVATE ${CMAKE_SOURCE_DIR}/tests ${CMAKE_SOURCE_DIR}/include)
  target_link_libraries(test_service_health PRIVATE kernex_core)
  kernex_set_warnings(test_service_health)
  add_test(NAME test_service_health COMMAND test_service_health)
  kernex_add_unit_test(cli_smoke_test tests/smoke/cli_smoke_test.cpp)
endif()
