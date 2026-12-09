# message game module: explicit translation units.

target_sources(nfsmw_decomp PRIVATE
    src/game/message/events/arena.cpp
    src/game/message/events/event_record_storage.cpp
    src/game/message/events/event_record_factory.cpp
    src/game/message/events/event_scratch.cpp
    src/game/message/events/nis_visual_requests.cpp
    src/game/message/events/nis_road_noise_requests.cpp
    src/game/message/events/nis_aerodynamics_requests.cpp
    src/game/message/events/event_list_traversal.cpp
    src/game/message/events/event_key_tree.cpp
    src/game/message/events/e911_call_event.cpp
    src/game/message/events/vector_event.cpp
    src/game/message/events/counted_message_retirement.cpp
    src/game/message/events/arena_retirement_entries.cpp
    src/game/message/events/pursuit_breaker.cpp
    src/game/message/events/infraction_event.cpp
    src/game/message/events/vehicle_events.cpp
    src/game/message/events/online_race_over_message.cpp
    src/game/message/events/fire_event_list.cpp
    src/game/message/events/fire_trigger_speed_condition.cpp
    src/game/message/events/random_trigger_event.cpp
    src/game/message/events/random_event_list.cpp
    src/game/message/io_module.cpp
    src/game/message/observer_slots.cpp
    src/game/message/observers/observer_list.cpp
    src/game/message/observers/subscription_dispatch.cpp
    src/game/message/observers/subscription_delegate.cpp
    src/game/message/observers/subscription_storage.cpp
    src/game/message/observers/observer_registration.cpp
)

# events
target_sources(nfsmw_decomp PRIVATE
    src/game/message/events/event.cpp
    src/game/message/events/dispatcher.cpp
    src/game/message/events/eventhandlerat.cpp
    src/game/message/events/eventobject.cpp
    src/game/message/events/visuallookevent.cpp
)

# legacy
target_sources(nfsmw_decomp PRIVATE
    src/game/message/legacy/announcetwice.cpp
    src/game/message/legacy/bind.cpp
    src/game/message/legacy/builders.cpp
    src/game/message/legacy/bumpnote.cpp
    src/game/message/legacy/carpresolvers.cpp
    src/game/message/legacy/cast.cpp
    src/game/message/legacy/construct.cpp
    src/game/message/legacy/constructfive.cpp
    src/game/message/legacy/constructmessage.cpp
    src/game/message/legacy/ctors.cpp
    src/game/message/legacy/deliver.cpp
    src/game/message/legacy/destroy.cpp
    src/game/message/legacy/destroyandaccount.cpp
    src/game/message/legacy/destroyconstruct.cpp
    src/game/message/legacy/destroyfadescreenon.cpp
    src/game/message/legacy/destruct.cpp
    src/game/message/legacy/efadescreenoff.cpp
    src/game/message/legacy/eplayendnis.cpp
    src/game/message/legacy/handoff.cpp
    src/game/message/legacy/hermesmessage.cpp
    src/game/message/legacy/ids.cpp
    src/game/message/legacy/initresolvers.cpp
    src/game/message/legacy/leaves.cpp
    src/game/message/legacy/lowerheldbit.cpp
    src/game/message/legacy/luarecords.cpp
    src/game/message/legacy/mainhelpers.cpp
    src/game/message/legacy/mainhelpers2.cpp
    src/game/message/events/process_area_stimulus.cpp
    src/game/message/legacy/makemixedentry.cpp
    src/game/message/legacy/makers.cpp
    src/game/message/legacy/messageconstruct.cpp
    src/game/message/legacy/messagestatics.cpp
    src/game/message/legacy/recorders.cpp
    src/game/message/legacy/records.cpp
    src/game/message/legacy/recordwholevalueandglobal.cpp
    src/game/message/legacy/restidle.cpp
    src/game/message/legacy/seedrandomstate.cpp
    src/game/message/legacy/speechhelpers.cpp
    src/game/message/legacy/subrelease.cpp
    src/game/message/legacy/visitfields.cpp
    src/game/message/legacy/walkleavesfirst.cpp
)

# queues
target_sources(nfsmw_decomp PRIVATE
    src/game/message/sequencer/event_sequencer.cpp
    src/game/message/sequencer/system_shutdown.cpp
    src/game/message/sequencer/system_rebinding.cpp
    src/game/message/sequencer/actions.cpp
    src/game/message/sequencer/timed_events.cpp
    src/game/message/sequencer/registry.cpp
    src/game/message/sequencer/storage.cpp
    src/game/message/sequencer/lifecycle.cpp
    src/game/message/sequencer/resume.cpp
    src/game/message/sequencer/sequencer_timing.cpp
    src/game/message/sequencer/state.cpp
    src/game/message/sequencer/stimulus.cpp
    src/game/message/queues/actionqueue.cpp
    src/game/message/queues/legacy_entries.cpp
    src/game/message/queues/registry.cpp
    src/game/message/queues/diagnostics.cpp
    src/game/message/queues/callback_registration.cpp
    src/game/message/queues/input_mapping.cpp
    src/game/message/queues/poll_input.cpp
    src/game/message/queues/input_numeric.cpp
    src/game/message/queues/post.cpp
    src/game/message/queues/send.cpp
    src/game/message/names/name_registry.cpp
    src/game/message/names/event_name_registration.cpp
    src/game/message/names/event_names.cpp
)

list(APPEND nfs_data_sources
    src/game/message/original_data/bss.cpp
    src/game/message/original_data/data.cpp
    src/game/message/original_data/rdata.cpp
)
