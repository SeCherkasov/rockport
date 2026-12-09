# input game module: explicit translation units.

target_sources(nfsmw_decomp PRIVATE
    src/game/input/replay/print_stream.cpp
    src/game/input/replay/print_stream_entries.cpp
    src/game/input/replay/joylog_buffer.cpp
    src/game/input/replay/joylog_encode.cpp
    src/game/input/replay/joylog_recording.cpp
    src/game/input/replay/session.cpp
    src/game/input/replay/text.cpp
    src/game/input/replay/header.cpp
    src/game/input/replay/frame_state.cpp
    src/game/input/replay/diagnostics.cpp
    src/game/input/replay/runtime_parameters.cpp
)

# bindings
target_sources(nfsmw_decomp PRIVATE
    src/game/input/bindings/device_registry.cpp
    src/game/input/bindings/action_binding_values.cpp
    src/game/input/bindings/keyboard_action_bindings.cpp
    src/game/input/bindings/action_binding_defaults.cpp
    src/game/input/bindings/action_binding_entries.cpp
    src/game/input/bindings/action_binding_profile.cpp
)

# devices
target_sources(nfsmw_decomp PRIVATE
    src/game/input/devices/action_device_base_lifecycle.cpp
    src/game/input/devices/action_device_base_frames.cpp
    src/game/input/devices/action_device_base_entries.cpp
    src/game/input/devices/action_device_lifecycle.cpp
    src/game/input/devices/action_device_update.cpp
    src/game/input/devices/action_device_bindings.cpp
    src/game/input/devices/action_device_capture.cpp
    src/game/input/devices/action_device_entries.cpp
    src/game/input/controller.cpp
    src/game/input/devices/devicetables2.cpp
    src/game/input/devices/device_collection.cpp
    src/game/input/devices/device_binding.cpp
    src/game/input/devices/device_enumeration.cpp
    src/game/input/devices/device_binding_entries.cpp
    src/game/input/devices/device_state.cpp
    src/game/input/devices/device_response_curve.cpp
    src/game/input/devices/device_state_entries.cpp
    src/game/input/devices/steering_device_lifecycle.cpp
    src/game/input/devices/steering_device_setup.cpp
    src/game/input/devices/steering_device_factory.cpp
)

# diagnostics
target_sources(nfsmw_decomp PRIVATE
    src/game/input/replay/logging.cpp
)

# events
target_sources(nfsmw_decomp PRIVATE
    src/game/input/events/device_event.cpp
    src/game/input/events/device_event_queue.cpp
    src/game/input/events/device_event_queue_entries.cpp
    src/game/input/events/typed_character_sequences.cpp
    src/game/input/events/typed_character_sequence_entries.cpp
)

# feedback
target_sources(nfsmw_decomp PRIVATE
    src/game/input/feedback/vehicle_force_feedback_lifecycle.cpp
    src/game/input/feedback/vehicle_force_feedback_queries.cpp
    src/game/input/feedback/vehicle_force_feedback_update.cpp
    src/game/input/feedback/vehicle_force_feedback_entries.cpp
    src/game/input/feedback/force_effect_bank.cpp
    src/game/input/feedback/force_effect_parameters.cpp
    src/game/input/feedback/force_feedback_channels.cpp
    src/game/input/feedback/force_feedback_parameters.cpp
    src/game/input/feedback/force_feedback_numeric.cpp
    src/game/input/feedback/force_feedback_rumble.cpp
    src/game/input/feedback/force_feedback_entries.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/input/legacy/constructdefaults.cpp
    src/game/input/library/input_array.cpp
    src/game/input/legacy/emptyslots.cpp
)

# compatibility
target_sources(nfsmw_decomp PRIVATE
    src/game/input/platform/compatibility.cpp
)

# vehicle input player
target_sources(nfsmw_decomp PRIVATE
    src/game/input/player/input_player_lifecycle.cpp
    src/game/input/player/input_player_controls.cpp
    src/game/input/player/input_player_actions.cpp
    src/game/input/player/input_player_entries.cpp
)

# Player input bases
target_sources(nfsmw_decomp PRIVATE
    src/game/input/player/player_input_lifecycle.cpp
    src/game/input/player/player_input_controls.cpp
    src/game/input/player/player_interface.cpp
    src/game/input/player/player_interface_registry.cpp
    src/game/input/player/input_player_drag.cpp
    src/game/input/player/player_base_entries.cpp
)

# Device manager and event dispatch
target_sources(nfsmw_decomp PRIVATE
    src/game/input/devices/device_manager_lifecycle.cpp
    src/game/input/devices/device_manager_state.cpp
    src/game/input/devices/device_manager_enumeration.cpp
    src/game/input/devices/device_manager_entries.cpp
)

# Native-library device state, connections and keyboard/mouse input
target_sources(nfsmw_decomp PRIVATE
    src/game/input/devices/native_device_base.cpp
    src/game/input/devices/native_device_connection.cpp
    src/game/input/devices/native_device_mouse.cpp
    src/game/input/devices/native_device_keyboard.cpp
    src/game/input/devices/native_device_entries.cpp
)

# Native joystick state, publication and compatibility entries
target_sources(nfsmw_decomp PRIVATE
    src/game/input/devices/native_joystick_lifecycle.cpp
    src/game/input/devices/native_joystick_poll.cpp
    src/game/input/devices/native_joystick_entries.cpp
)

# Device effect request, state and concrete pool entries.
target_sources(nfsmw_decomp PRIVATE
    src/game/input/feedback/device_effect_request.cpp
    src/game/input/feedback/device_effect_lifecycle.cpp
    src/game/input/feedback/device_effect_recreate.cpp
    src/game/input/feedback/device_effect_playback.cpp
    src/game/input/feedback/device_effect_entries.cpp
)

# Input library memory registration and requests
target_sources(nfsmw_decomp PRIVATE
    src/game/input/library/input_library_memory.cpp
    src/game/input/library/input_library_entries.cpp
    src/game/input/library/device_interfaces.cpp
    src/game/input/library/device_interface_entries.cpp
    src/game/input/devices/native_guid.cpp
)

# Diagnostic device/channel registry and print dispatch
target_sources(nfsmw_decomp PRIVATE
    src/game/input/diagnostics/input_diagnostics_registry.cpp
    src/game/input/diagnostics/input_diagnostics_settings.cpp
    src/game/input/diagnostics/input_diagnostics_broadcast.cpp
    src/game/input/diagnostics/input_diagnostics_entries.cpp
)

# Configuration text matching, lower-copy and per-thread token continuation.
target_sources(nfsmw_decomp PRIVATE
    src/game/input/diagnostics/configuration_text.cpp
    src/game/input/diagnostics/configuration_text_entries.cpp
)

# Cursor position, frame button edges and shared cursor-state initialization.
target_sources(nfsmw_decomp PRIVATE
    src/game/input/bindings/cursor_state.cpp
    src/game/input/bindings/cursor_state_entries.cpp
)

list(APPEND nfs_data_sources
    src/game/input/original_data/bss.cpp
    src/game/input/original_data/data.cpp
    src/game/input/original_data/rdata.cpp
)
