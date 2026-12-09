# runtime game module: explicit translation units.

# module
target_sources(nfsmw_decomp PRIVATE
    src/game/runtime/process_state.cpp
    src/game/runtime/frame_deferral.cpp
    src/game/runtime/startup_services.cpp
    src/game/runtime/library_shutdown_registry.cpp
    src/game/runtime/record_search.cpp
    src/game/runtime/diagnostics/codeine_record_stream.cpp
    src/game/runtime/copied_startup_words.cpp
    src/game/runtime/security_cookie.cpp
    src/game/runtime/security_cookie_entries.cpp
    src/game/runtime/floating_point/ieee_exception_record.cpp
    src/game/runtime/floating_point/ieee_exception_record_entries.cpp
    src/game/runtime/floating_point/exception_report.cpp
    src/game/runtime/floating_point/exception_report_entries.cpp
    src/game/runtime/floating_point/exception_policy.cpp
    src/game/runtime/floating_point/exception_policy_entries.cpp
    src/game/runtime/floating_point/double_exponent.cpp
    src/game/runtime/floating_point/double_exponent_entries.cpp
    src/game/runtime/floating_point/double_sign.cpp
    src/game/runtime/floating_point/double_sign_entries.cpp
    src/game/runtime/floating_point/double_classification.cpp
    src/game/runtime/floating_point/double_nan.cpp
    src/game/runtime/floating_point/double_classification_entries.cpp
    src/game/runtime/thread_exception_filter.cpp
    src/game/runtime/thread_unhandled_forwarding.cpp
    src/game/runtime/diagnostics/security_failure_report.cpp
    src/game/runtime/diagnostics/security_failure_report_entries.cpp
    src/game/runtime/diagnostics/stack_cookie_entries.cpp
    src/game/runtime/exceptions/cxx_exception_record.cpp
    src/game/runtime/exceptions/exception_catch_dispatch.cpp
    src/game/runtime/exceptions/exception_catch_dispatch_entries.cpp
    src/game/runtime/exceptions/exception_catch_object.cpp
    src/game/runtime/exceptions/exception_type_metadata.cpp
    src/game/runtime/exceptions/exception_rtti_graph.cpp
    src/game/runtime/exceptions/exception_catch_object_entries.cpp
    src/game/runtime/exceptions/exception_frame_dispatch.cpp
    src/game/runtime/exceptions/exception_handler_search.cpp
    src/game/runtime/exceptions/exception_handler_search_entries.cpp
    src/game/runtime/diagnostics/math_errors.cpp
    src/game/runtime/diagnostics/math_errors_entries.cpp
    src/game/runtime/diagnostics/diagnostic_dialog.cpp
    src/game/runtime/diagnostics/diagnostic_dialog_entries.cpp
    src/game/runtime/diagnostics/diagnostic_report.cpp
    src/game/runtime/diagnostics/diagnostic_report_entries.cpp
    src/game/runtime/diagnostics/report_hooks.cpp
    src/game/runtime/diagnostics/report_hooks_entries.cpp
    src/game/runtime/text_double_parser.cpp
    src/game/runtime/text_double_parser_entries.cpp
    src/game/runtime/unsigned_division.cpp
    src/game/runtime/message_dialog.cpp
    src/game/runtime/message_dialog_entries.cpp
    src/game/runtime/signal_actions.cpp
    src/game/runtime/signal_dispatch.cpp
    src/game/runtime/signal_actions_entries.cpp
    src/game/runtime/signal_console.cpp
    src/game/runtime/signal_console_entries.cpp
    src/game/runtime/processor_classification.cpp
    src/game/runtime/processor_calibration.cpp
    src/game/runtime/processor_features.cpp
    src/game/runtime/cpu_id.cpp
    src/game/runtime/integer_shifts.cpp
    src/game/runtime/locale/resources.cpp
    src/game/runtime/locale/state.cpp
    src/game/runtime/locale/locale_selection.cpp
    src/game/runtime/locale/category_text.cpp
    src/game/runtime/locale/locale_resolution.cpp
    src/game/runtime/locale/locale_resolution_entries.cpp
    src/game/runtime/locale/locale_request.cpp
    src/game/runtime/locale/locale_request_entries.cpp
    src/game/runtime/locale/locale_category.cpp
    src/game/runtime/locale/locale_category_entries.cpp
    src/game/runtime/locale/locale_name.cpp
    src/game/runtime/locale/locale_name_entries.cpp
    src/game/runtime/locale/locale_information.cpp
    src/game/runtime/locale/locale_information_entries.cpp
    src/game/runtime/locale/code_page_conversion.cpp
    src/game/runtime/locale/code_page_conversion_entries.cpp
    src/game/runtime/locale/text_classification.cpp
    src/game/runtime/locale/text_classification_entries.cpp
    src/game/runtime/locale/text_case.cpp
    src/game/runtime/locale/text_case_entries.cpp
    src/game/runtime/locale/text_mapping.cpp
    src/game/runtime/locale/text_mapping_entries.cpp
    src/game/runtime/locale/time_formatting.cpp
    src/game/runtime/locale/time_picture.cpp
    src/game/runtime/locale/time_formatting_entries.cpp
    src/game/runtime/locale/time_number_formatting.cpp
    src/game/runtime/locale/time_number_formatting_entries.cpp
    src/game/runtime/locale/time_category.cpp
    src/game/runtime/locale/time_category_entries.cpp
    src/game/runtime/locale/conversion_category.cpp
    src/game/runtime/locale/conversion_category_entries.cpp
    src/game/runtime/locale/character_category.cpp
    src/game/runtime/locale/character_category_entries.cpp
    src/game/runtime/locale/name_resolver.cpp
    src/game/runtime/locale/name_resolver_entries.cpp
    src/game/runtime/locale/name_text.cpp
    src/game/runtime/locale/name_text_entries.cpp
    src/game/runtime/locale/category_value.cpp
    src/game/runtime/locale/category_value_entries.cpp
    src/game/runtime/locale/category_text_entries.cpp
    src/game/runtime/locale/locale_selection_entries.cpp
    src/game/runtime/locale/characters.cpp
    src/game/runtime/locale/character_conversion.cpp
    src/game/runtime/locale/character_conversion_entries.cpp
    src/game/runtime/locale/daylight_transitions.cpp
    src/game/runtime/locale/daylight_transitions_entries.cpp
    src/game/runtime/locale/collation.cpp
    src/game/runtime/locale/collation_entries.cpp
    src/game/runtime/locale/calendar_composition.cpp
    src/game/runtime/locale/calendar_local_date.cpp
    src/game/runtime/locale/calendar_composition_entries.cpp
    src/game/runtime/locale/calendar_breakdown.cpp
    src/game/runtime/locale/calendar_breakdown_entries.cpp
    src/game/runtime/locale/time_zone_state.cpp
    src/game/runtime/locale/time_zone_state_entries.cpp
    src/game/runtime/locale/wall_clock.cpp
    src/game/runtime/locale/wall_clock_entries.cpp
    src/game/runtime/locale/character_encoding.cpp
    src/game/runtime/locale/character_encoding_entries.cpp
    src/game/runtime/locale/code_page_selection.cpp
    src/game/runtime/locale/code_page_selection_entries.cpp
    src/game/runtime/locale/multibyte_classification.cpp
    src/game/runtime/locale/multibyte_classification_entries.cpp
    src/game/runtime/locale/multibyte_state.cpp
    src/game/runtime/locale/multibyte_state_entries.cpp
    src/game/runtime/locale/multibyte_tables.cpp
    src/game/runtime/locale/multibyte_tables_entries.cpp
    src/game/runtime/locale/character_entries.cpp
    src/game/runtime/lifecycle_callbacks.cpp
    src/game/runtime/startup_callback_order.cpp
    src/game/runtime/environment.cpp
    src/game/runtime/exit_registry.cpp
    src/game/runtime/process_shutdown.cpp
    src/game/runtime/thread_errors.cpp
    src/game/runtime/flow/manager.cpp
    src/game/runtime/frame.cpp
    src/game/runtime/frame_clock.cpp
    src/game/runtime/frame_time.cpp
    src/game/runtime/frame_timing_numeric.cpp
    src/game/runtime/initialization.cpp
    src/game/runtime/thread_exception_handlers.cpp
)

# Integral floating-point exponent classification
target_sources(nfsmw_decomp PRIVATE
    src/game/runtime/floating_integer.cpp
    src/game/runtime/power_special_values.cpp
)

# Runtime failure reporting and termination policy
target_sources(nfsmw_decomp PRIVATE
    src/game/runtime/failure_policy.cpp
    src/game/runtime/failure_policy_entries.cpp
)

# Runtime error messages and banner output
target_sources(nfsmw_decomp PRIVATE
    src/game/runtime/runtime_messages.cpp
    src/game/runtime/runtime_messages_entries.cpp
)

# Per-thread structured-exception signal table and delivery
target_sources(nfsmw_decomp PRIVATE
    src/game/runtime/exception_signal_table.cpp
    src/game/runtime/exception_signal_table_entries.cpp
)

# Floating-point environment and per-thread runtime services
target_sources(nfsmw_decomp PRIVATE
    src/game/runtime/floating_point_environment.cpp
    src/game/runtime/floating_point_environment_entries.cpp
    src/game/runtime/thread_random.cpp
    src/game/runtime/thread_error_text.cpp
    src/game/runtime/thread_error_text_entries.cpp
)

# Active exception chain and saved per-thread exception state
target_sources(nfsmw_decomp PRIVATE
    src/game/runtime/exceptions/active_exception_chain.cpp
    src/game/runtime/exceptions/active_exception_chain_entries.cpp
    src/game/runtime/exceptions/exception_object.cpp
    src/game/runtime/exceptions/exception_entries.cpp
)

target_sources(nfsmw_decomp PRIVATE
    src/game/runtime/thread_record.cpp
    src/game/runtime/properties/bounded_integer_property.cpp
)

list(APPEND nfs_data_sources
    src/game/runtime/original_data/bss.cpp
    src/game/runtime/original_data/data.cpp
    src/game/runtime/original_data/rdata.cpp
)
