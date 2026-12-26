#include "callback/file_callbacks.h"
#include "callback/file_callbacks_async.h"
#include "callback/file_callbacks_sync.h"
#include "classes/dir_access.hpp"
#include "classes/engine.hpp"
#include "classes/os.hpp"
#include "data/performance_data.h"
#include "fmod_logging.h"
#include "helpers/common.h"
#include "helpers/maths.h"
#include "plugins/ios_plugins_loader.h"
#include "plugins/plugins_helper.h"

#include <callback/audio_callbacks.h>
#include <fmod_server.h>
#include <nodes/fmod_runtime.h>

#include <classes/node3d.hpp>
#include <classes/project_settings.hpp>
#include <classes/scene_tree.hpp>
#include <classes/window.hpp>
#include <cmath>
#include <core/object.hpp>
#include <limits>

#ifdef WEB_ENABLED
#include <emscripten.h>
#endif

using namespace godot;

FmodServer* FmodServer::singleton = nullptr;

void FmodServer::_bind_methods() {
    // LIFECYCLE
    ClassDB::bind_method(D_METHOD("init", "settings"), &FmodServer::init, DEFVAL(Variant()));
    ClassDB::bind_method(D_METHOD("update"), &FmodServer::update);
    ClassDB::bind_method(D_METHOD("shutdown"), &FmodServer::shutdown);
    ClassDB::bind_method(D_METHOD("get_godot_audio_bus"), &FmodServer::get_godot_audio_bus);

    // SETTINGS
    ClassDB::bind_method(
        D_METHOD("set_spatialization", "doppler_scale", "rolloff_scale"),
        &FmodServer::set_spatialization
    );
    ClassDB::bind_method(D_METHOD("set_distance_factors", "factor_2d", "factor_3d"), &FmodServer::set_distance_factors);
    ClassDB::bind_method(D_METHOD("get_system_dsp_buffer_length"), &FmodServer::get_system_dsp_buffer_length);
    ClassDB::bind_method(D_METHOD("get_system_dsp_num_buffers"), &FmodServer::get_system_dsp_num_buffers);

    // OBJECT
    ClassDB::bind_method(D_METHOD("check_vca_guid", "guid"), &FmodServer::check_vca_guid);
    ClassDB::bind_method(D_METHOD("check_vca_path", "vca_path"), &FmodServer::check_vca_path);
    ClassDB::bind_method(D_METHOD("check_bus_guid", "guid"), &FmodServer::check_bus_guid);
    ClassDB::bind_method(D_METHOD("check_bus_path", "bus_path"), &FmodServer::check_bus_path);
    ClassDB::bind_method(D_METHOD("check_event_guid", "guid"), &FmodServer::check_event_guid);
    ClassDB::bind_method(D_METHOD("check_event_path", "event_path"), &FmodServer::check_event_path);
    ClassDB::bind_method(D_METHOD("get_vca_from_guid", "guid"), &FmodServer::get_vca_from_guid);
    ClassDB::bind_method(D_METHOD("get_vca", "vca_path"), &FmodServer::get_vca);
    ClassDB::bind_method(D_METHOD("get_bus_from_guid", "guid"), &FmodServer::get_bus_from_guid);
    ClassDB::bind_method(D_METHOD("get_bus", "bus_path"), &FmodServer::get_bus);
    ClassDB::bind_method(D_METHOD("get_event_from_guid", "guid"), &FmodServer::get_event_from_guid);
    ClassDB::bind_method(D_METHOD("get_event", "event_path"), &FmodServer::get_event);
    ClassDB::bind_method(D_METHOD("get_event_guid", "event_path"), &FmodServer::get_event_guid);
    ClassDB::bind_method(D_METHOD("get_event_path", "guid"), &FmodServer::get_event_path);
    ClassDB::bind_method(D_METHOD("get_all_vca"), &FmodServer::get_all_vca);
    ClassDB::bind_method(D_METHOD("get_all_buses"), &FmodServer::get_all_buses);
    ClassDB::bind_method(D_METHOD("get_all_event_descriptions"), &FmodServer::get_all_event_descriptions);
    ClassDB::bind_method(D_METHOD("get_all_banks"), &FmodServer::get_all_banks);

    // DEBUGGING
    ClassDB::bind_method(D_METHOD("get_available_drivers"), &FmodServer::get_available_drivers);
    ClassDB::bind_method(D_METHOD("get_driver"), &FmodServer::get_driver);
    ClassDB::bind_method(D_METHOD("set_driver", "id"), &FmodServer::set_driver);
    ClassDB::bind_method(D_METHOD("get_performance_data"), &FmodServer::get_performance_data);
    ClassDB::bind_method(D_METHOD("get_master_peak_db"), &FmodServer::get_master_peak_db);
    ClassDB::bind_method(D_METHOD("get_master_rms_db"), &FmodServer::get_master_rms_db);

    // GLOBAL PARAMETERS
    ClassDB::bind_method(D_METHOD("set_global_parameter_by_name", "parameter_name", "value"), &FmodServer::set_global_parameter_by_name);
    ClassDB::bind_method(D_METHOD("set_global_parameter_by_name_with_label", "parameter_name", "label"), &FmodServer::set_global_parameter_by_name_with_label);
    ClassDB::bind_method(D_METHOD("get_global_parameter_by_name", "parameter_name"), &FmodServer::get_global_parameter_by_name);
    ClassDB::bind_method(D_METHOD("set_global_parameter_by_id", "parameter_id", "value"), &FmodServer::set_global_parameter_by_id);
    ClassDB::bind_method(D_METHOD("set_global_parameter_by_id_with_label", "parameter_id", "label"), &FmodServer::set_global_parameter_by_id_with_label);
    ClassDB::bind_method(D_METHOD("get_global_parameter_by_id", "parameter_id"), &FmodServer::get_global_parameter_by_id);
    ClassDB::bind_method(D_METHOD("get_global_parameter_user_value_by_name", "parameter_name"), &FmodServer::get_global_parameter_user_value_by_name);
    ClassDB::bind_method(D_METHOD("get_global_parameter_user_value_by_id", "parameter_id"), &FmodServer::get_global_parameter_user_value_by_id);
    ClassDB::bind_method(D_METHOD("get_global_parameter_desc_by_name", "parameter_name"), &FmodServer::get_global_parameter_desc_by_name);
    ClassDB::bind_method(D_METHOD("get_global_parameter_desc_by_id", "parameter_id"), &FmodServer::get_global_parameter_desc_by_id);
    ClassDB::bind_method(D_METHOD("get_global_parameter_desc_count"), &FmodServer::get_global_parameter_desc_count);
    ClassDB::bind_method(D_METHOD("get_global_parameter_desc_list"), &FmodServer::get_global_parameter_desc_list);

    // LISTENERS
    ClassDB::bind_method(D_METHOD("add_listener", "index", "game_obj"), &FmodServer::add_listener);
    ClassDB::bind_method(D_METHOD("remove_listener", "index", "game_obj"), &FmodServer::remove_listener);
    ClassDB::bind_method(D_METHOD("set_listener_number", "listener_number"), &FmodServer::set_system_listener_number);
    ClassDB::bind_method(D_METHOD("get_listener_number"), &FmodServer::get_system_listener_number);
    ClassDB::bind_method(D_METHOD("get_listener_weight", "index"), &FmodServer::get_system_listener_weight);
    ClassDB::bind_method(D_METHOD("set_listener_weight", "index", "weight"), &FmodServer::set_system_listener_weight);
    ClassDB::bind_method(D_METHOD("get_listener_transform_3d", "index"), &FmodServer::get_listener_transform_3d);
    ClassDB::bind_method(D_METHOD("get_listener_transform_2d", "index"), &FmodServer::get_listener_transform_2d);
    ClassDB::bind_method(D_METHOD("get_listener_velocity_3d", "index"), &FmodServer::get_listener_velocity_3d);
    ClassDB::bind_method(D_METHOD("get_listener_velocity_2d", "index"), &FmodServer::get_listener_velocity_2d);
    ClassDB::bind_method(
        D_METHOD("set_listener_transform_3d", "index", "transform"),
        &FmodServer::set_listener_transform_3d
    );
    ClassDB::bind_method(
        D_METHOD("set_listener_transform_2d", "index", "transform"),
        &FmodServer::set_listener_transform_2d
    );
    ClassDB::bind_method(D_METHOD("set_listener_lock", "index", "is_locked"), &FmodServer::set_listener_lock);
    ClassDB::bind_method(D_METHOD("get_listener_lock", "index"), &FmodServer::get_listener_lock);
    ClassDB::bind_method(D_METHOD("get_object_attached_to_listener", "index"), &FmodServer::get_object_attached_to_listener);

    // BANKS
    ClassDB::bind_method(D_METHOD("load_bank", "bank_path", "flags"), &FmodServer::load_bank);
    ClassDB::bind_method(D_METHOD("wait_for_all_loads"), &FmodServer::wait_for_all_loads);
    ClassDB::bind_method(D_METHOD("banks_still_loading"), &FmodServer::banks_still_loading);

    // PLUGINS
    ClassDB::bind_method(D_METHOD("load_plugin", "plugin_path", "priority"), &FmodServer::load_plugin, DEFVAL(0));
    ClassDB::bind_method(D_METHOD("unload_plugin", "plugin_handle"), &FmodServer::unload_plugin);
    ClassDB::bind_method(D_METHOD("is_plugin_loaded", "plugin_handle"), &FmodServer::is_plugin_loaded);

    ClassDB::bind_method(D_METHOD("load_file_as_sound", "path"), &FmodServer::load_file_as_sound);
    ClassDB::bind_method(D_METHOD("load_file_as_music", "path"), &FmodServer::load_file_as_music);

    ClassDB::bind_method(D_METHOD("create_event_instance_with_guid", "guid"), &FmodServer::create_event_instance_with_guid);
    ClassDB::bind_method(D_METHOD("create_event_instance", "event_path"), &FmodServer::create_event_instance);
    ClassDB::bind_method(D_METHOD("create_event_instance_from_description", "event_description"), &FmodServer::create_event_instance_from_description);
    ClassDB::bind_method(D_METHOD("play_one_shot_using_guid", "guid"), &FmodServer::play_one_shot_using_guid);
    ClassDB::bind_method(D_METHOD("play_one_shot", "event_name"), &FmodServer::play_one_shot);
    ClassDB::bind_method(D_METHOD("play_one_shot_using_event_description", "event_description"), &FmodServer::play_one_shot_using_event_description);
    ClassDB::bind_method(D_METHOD("play_one_shot_using_guid_with_params", "guid", "parameters"), &FmodServer::play_one_shot_using_guid_with_params);
    ClassDB::bind_method(D_METHOD("play_one_shot_with_params", "event_name", "parameters"), &FmodServer::play_one_shot_with_params);
    ClassDB::bind_method(
      D_METHOD("play_one_shot_using_event_description_with_params", "event_description", "parameters"),
      &FmodServer::play_one_shot_using_event_description_with_params
    );
    ClassDB::bind_method(D_METHOD("play_one_shot_using_guid_attached", "guid", "game_obj"), &FmodServer::play_one_shot_using_guid_attached);
    ClassDB::bind_method(D_METHOD("play_one_shot_attached", "event_name", "game_obj"), &FmodServer::play_one_shot_attached);
    ClassDB::bind_method(
      D_METHOD("play_one_shot_using_event_description_attached", "event_description", "game_obj"),
      &FmodServer::play_one_shot_using_event_description_attached
    );
    ClassDB::bind_method(
      D_METHOD("play_one_shot_using_guid_attached_with_params", "guid", "game_obj", "parameters"),
      &FmodServer::play_one_shot_using_guid_attached_with_params
    );
    ClassDB::bind_method(D_METHOD("play_one_shot_attached_with_params", "event_name", "game_obj", "parameters"), &FmodServer::play_one_shot_attached_with_params);
    ClassDB::bind_method(
      D_METHOD("play_one_shot_using_event_description_attached_with_params", "event_description", "game_obj", "parameters"),
      &FmodServer::play_one_shot_using_event_description_attached_with_params
    );
    ClassDB::bind_method(D_METHOD("pause_all_events"), &FmodServer::pause_all_events);
    ClassDB::bind_method(D_METHOD("unpause_all_events"), &FmodServer::unpause_all_events);
    ClassDB::bind_method(D_METHOD("mute_all_events"), &FmodServer::mute_all_events);
    ClassDB::bind_method(D_METHOD("unmute_all_events"), &FmodServer::unmute_all_events);
    ClassDB::bind_method(D_METHOD("mixer_suspend"), &FmodServer::mixer_suspend);
    ClassDB::bind_method(D_METHOD("mixer_resume"), &FmodServer::mixer_resume);
}

FmodServer::FmodServer() : system(nullptr), coreSystem(nullptr), isNotInitializedPrinted(false), cache(nullptr) {
    ERR_FAIL_COND(singleton != nullptr);
    singleton = this;
    performanceData = create_ref<FmodPerformanceData>();
#ifndef WEB_ENABLED
    Callbacks::GodotFileRunner::get_singleton()->start();
#endif
}

FmodServer::~FmodServer() {
    callbacks_to_process.clear();

    ERR_FAIL_COND(singleton != this);
    singleton = nullptr;
}

FmodServer* FmodServer::get_singleton() {
    return singleton;
}

void FmodServer::init(const Ref<FmodSettings>& p_settings) {
    if (isInitialized) {
        GODOT_LOG_WARNING("Fmod system already initialized.")
        return;
    }

    Ref<FmodSettings> settings = p_settings.is_valid() ? p_settings : FmodSettings::get_from_project_settings();

    logging_init(settings);

    // initialize FMOD Studio and FMOD Core System with provided flags
    if (system == nullptr && coreSystem == nullptr) {
        ERROR_CHECK(FMOD::Studio::System::create(&system));
        ERROR_CHECK(system->getCoreSystem(&coreSystem));
    }

    ERROR_CHECK_WITH_REASON(
        coreSystem->setSoftwareFormat(
            settings->get_sample_rate(),
            fmod_enum_cast<FMOD_SPEAKERMODE>(settings->get_speaker_mode()),
            settings->get_raw_speaker_count()
        ),
        "Cannot set the software format"
    );
    ERROR_CHECK_WITH_REASON(
        coreSystem->setDSPBufferSize(settings->get_dsp_buffer_size(), settings->get_dsp_buffer_count()),
        "Cannot set the DSP buffer size"
    );

    // editing advanced settings to set random seed before system initialization
    FMOD_ADVANCEDSETTINGS advancedSettings = {};
    advancedSettings.cbSize = sizeof(FMOD_ADVANCEDSETTINGS);
    ERROR_CHECK(coreSystem->getAdvancedSettings(&advancedSettings));

    advancedSettings.randomSeed = static_cast<unsigned int>(std::time(nullptr));// Use time as a seed
    int per_codec_channel_count = settings->get_per_codec_channel_count();
    advancedSettings.maxMPEGCodecs = per_codec_channel_count;
    advancedSettings.maxADPCMCodecs = per_codec_channel_count;
    advancedSettings.maxXMACodecs = per_codec_channel_count;
    advancedSettings.maxVorbisCodecs = per_codec_channel_count;
    advancedSettings.maxAT9Codecs = per_codec_channel_count;
    advancedSettings.maxFADPCMCodecs = per_codec_channel_count;
    advancedSettings.maxOpusCodecs = per_codec_channel_count;
    ERROR_CHECK(coreSystem->setAdvancedSettings(&advancedSettings));
    ERROR_CHECK_WITH_REASON(
        coreSystem->setSoftwareChannels(settings->get_real_channel_count()),
        "Cannot set the real channel count"
    );

    FMOD_STUDIO_INITFLAGS studio_init_flags = FMOD_STUDIO_INIT_NORMAL;

    if (
#ifdef TOOLS_ENABLED
        !Engine::get_singleton()->is_editor_hint() &&
#endif
        settings->get_live_update()
    ) {
        studio_init_flags |= FMOD_STUDIO_INIT_LIVEUPDATE;
    }

    if (settings->get_memory_tracking()) { studio_init_flags |= FMOD_STUDIO_INIT_MEMORY_TRACKING; }
    if (settings->get_studio_processing() == FmodSettings::MAIN_THREAD) {
        studio_init_flags |= FMOD_STUDIO_INIT_SYNCHRONOUS_UPDATE;
    }

    FMOD_INITFLAGS init_flags = FMOD_INIT_3D_RIGHTHANDED;

#ifdef WEB_ENABLED
    // FMOD's audio worklet looks its mixer up with Module.cwrap, which only finds the main module's exports. This
    // library is a side module, whose exports Emscripten's dynamic linker keeps in wasmImports.
    // FMOD starts that worklet on the page's first click or touch only: a key press, the other user gesture browsers
    // accept to start audio, starts it too.
    EM_ASM({
        Module['_FMOD_JS_MixerFastpathFunction'] = wasmImports['FMOD_JS_MixerFastpathFunction'];
        Module['_FMOD_JS_MixerSlowpathFunction'] = wasmImports['FMOD_JS_MixerSlowpathFunction'];
        window.addEventListener('keydown', () => Module['OutputAudioWorklet_resumeAudio'] && Module['OutputAudioWorklet_resumeAudio']());
    });
#endif
#if defined(WEB_ENABLED) && defined(THREADS_ENABLED)
    // The default AUDIOWORKLETP output needs Emscripten's Wasm Audio Worklets, which Godot's web runtime does not have.
    ERROR_CHECK_WITH_REASON(coreSystem->setOutput(FMOD_OUTPUTTYPE_AUDIOWORKLET), "Cannot select the audio worklet output");
#endif

#ifdef WEB_ENABLED
    if (settings->get_output_routing() == FmodSettings::GODOT_BUS) {
        GODOT_LOG_WARNING("FMOD Sound System: The Godot bus output is not available on the web, FMOD plays to the audio device")
    }
#else
    if (settings->get_output_routing() == FmodSettings::GODOT_BUS) {
        bool on_demand = settings->get_godot_bus_mixing() == FmodSettings::ON_DEMAND;

        int godot_mix_rate = ProjectSettings::get_singleton()->get_setting("audio/driver/mix_rate", 44100);
        if (settings->get_sync_to_godot_mix_rate() && godot_mix_rate > 0) {
            int sample_rate;
            FMOD_SPEAKERMODE speaker_mode;
            int raw_speakers_count;
            if (ERROR_CHECK(coreSystem->getSoftwareFormat(&sample_rate, &speaker_mode, &raw_speakers_count))) {
                ERROR_CHECK_WITH_REASON(
                  coreSystem->setSoftwareFormat(godot_mix_rate, speaker_mode, raw_speakers_count),
                  "Cannot set the sample rate to Godot's mix rate"
                );
            }
        }

        unsigned int godot_output = 0;
        if (ERROR_CHECK_WITH_REASON(
                coreSystem->registerOutput(FmodAudioStream::get_fmod_output(on_demand), &godot_output),
                "Cannot register the Godot output"
            )
            && ERROR_CHECK_WITH_REASON(coreSystem->setOutputByPlugin(godot_output), "Cannot select the Godot output")) {
            godotAudioBus = settings->get_godot_audio_bus();
        }
    }
#endif

    if (ERROR_CHECK(system->initialize(settings->get_channel_count(), studio_init_flags, init_flags, nullptr))) {
        isInitialized = true;
        GODOT_LOG_INFO("FMOD Sound System: Successfully initialized")

        // FMOD starting with the engine starts before the scene tree exists.
        callable_mp(this, &FmodServer::add_runtime_to_scene_tree).call_deferred();

        if ((studio_init_flags & FMOD_STUDIO_INIT_LIVEUPDATE) == FMOD_STUDIO_INIT_LIVEUPDATE) {
            GODOT_LOG_INFO("FMOD Sound System: Live update enabled!")
        }

        if ((studio_init_flags & FMOD_STUDIO_INIT_MEMORY_TRACKING) == FMOD_STUDIO_INIT_MEMORY_TRACKING) {
            GODOT_LOG_INFO("FMOD Sound System: Memory tracking enabled!")
        }
    }

#ifdef WEB_ENABLED
    if (ERROR_CHECK(coreSystem->setFileSystem(&Callbacks::godotFileOpen, &Callbacks::godotFileClose, &Callbacks::godotFileRead, &Callbacks::godotFileSeek, nullptr, nullptr, -1))) {
#else
    if (ERROR_CHECK(coreSystem->setFileSystem(
            &Callbacks::godotFileOpen,
            &Callbacks::godotFileClose,
            nullptr,
            nullptr,
            &Callbacks::godotFileAsyncRead,
            &Callbacks::godotFileAsyncCancel,
            -1
        ))) {
#endif
        GODOT_LOG_VERBOSE("Custom File System enabled.")
    }
    cache = new FmodCache(system, coreSystem);

    set_spatialization(settings->get_doppler_scale(), settings->get_rolloff_scale());
    set_distance_factors(settings->get_distance_factor_2d(), settings->get_distance_factor_3d());
    set_system_listener_number(settings->get_listener_count());
    if (settings->get_plugins().is_valid()) { load_all_plugins(settings->get_plugins()); }
}

void FmodServer::update() {
    if (!isInitialized) {
        if (!isNotInitializedPrinted) {
            GODOT_LOG_ERROR("FMOD Sound System: Fmod should be initialized before calling update")
            isNotInitializedPrinted = true;
        }
        return;
    }

    // Check if bank are loaded, load buses, vca and event descriptions.
    cache->update_pending();

    {
        MutexLock lock(callback_mutex);
        for (const Callback& callback : callbacks_to_process) {
            if (!callback.callable.is_valid()) { continue; }// Don't run the callback if the object has been killed
            godot::Array args = godot::Array();
            args.append(callback.fmod_callback_properties);
            args.append(callback.type);
            callback.callable.callv(args);
        }
        callbacks_to_process.clear();
    }

    Vector<OneShot*> one_shots_copy = oneShots;
    for (OneShot* oneShot : one_shots_copy) {
        if (!oneShot->instance->is_valid() || !oneShot->wrapper.is_valid()) {
            // We free oneShot when their event or Object is dead.
            oneShots.erase(oneShot);
            delete oneShot;
            continue;
        }
        oneShot->instance->set_node_attributes(oneShot->wrapper.get_node());
    }

    Vector<Ref<FmodEvent>> events_copy = runningEvents;
    for (const Ref<FmodEvent>& event : events_copy) {
        if (!event->is_valid()) { runningEvents.erase(event); }
    }

#ifdef TOOLS_ENABLED
    if (!Engine::get_singleton()->is_editor_hint()) {
#endif
        // Editor only needs to run the server for events preview in the explorer.
        //  We don't need to update performance_data and listeners
        _set_listener_attributes();
        _update_performance_data();
#ifdef TOOLS_ENABLED
    }
#endif

    ERROR_CHECK(system->update());
}

void FmodServer::_set_listener_attributes() {
    for (int i = 0; i < systemListenerNumber; ++i) {
        Listener* listener = &listeners[i];
        if (listener->listenerLock) { continue; }
        if (!listener->wrapper.is_valid()) {
            listener->wrapper.set_node(nullptr);
            ERROR_CHECK_WITH_REASON(system->setListenerWeight(i, 0), vformat("Cannot set listener %d weight to 0", i));
            continue;
        }

        Node* node {listener->wrapper.get_node()};
        if (!node->is_inside_tree()) { return; }

        if (auto* ci {Node::cast_to<CanvasItem>(node)}) {
            FMOD_3D_ATTRIBUTES attr = FmodSpatial::attributes_to_fmod_2d(ci->get_global_transform());
            ERROR_CHECK_WITH_REASON(system->setListenerAttributes(i, &attr), vformat("Cannot set listener %d attributes", i));
            continue;
        }

        if (auto* s {Node::cast_to<Node3D>(node)}) {
            FMOD_3D_ATTRIBUTES attr = FmodSpatial::attributes_to_fmod_3d(s->get_global_transform());
            ERROR_CHECK_WITH_REASON(system->setListenerAttributes(i, &attr), vformat("Cannot set listener %d attributes", i));
            continue;
        }
    }
}

void FmodServer::shutdown() {
    if (!isInitialized) { return; }

    FMOD::Debug_Initialize(FMOD_DEBUG_LEVEL_ERROR | FMOD_DEBUG_LEVEL_WARNING, FMOD_DEBUG_MODE_TTY, nullptr, nullptr);

    isInitialized = false;
    isNotInitializedPrinted = false;
    godotAudioBus = String();
    Node* runtime_node = Object::cast_to<Node>(ObjectDB::get_instance(runtime));
    if (runtime_node) {
        runtime_node->set_process(false);
        runtime_node->queue_free();
    }
    runtime = ObjectID();
    ERROR_CHECK(system->unloadAll());
    ERROR_CHECK(system->release());
    system = nullptr;
    coreSystem = nullptr;
    masterMeterDsp = nullptr;
    delete cache;
    cache = nullptr;
    GODOT_LOG_INFO("FMOD Sound System: System released")
}

String FmodServer::get_godot_audio_bus() const {
    return godotAudioBus;
}

void FmodServer::add_runtime_to_scene_tree() {
    SceneTree* tree = Object::cast_to<SceneTree>(Engine::get_singleton()->get_main_loop());
    if (!isInitialized || !tree || ObjectDB::get_instance(runtime)) { return; }

    FmodRuntime* runtime_node = memnew(FmodRuntime);
    tree->get_root()->add_child(runtime_node);
    runtime = runtime_node->get_instance_id();
}

void FmodServer::set_system_listener_number(int p_listenerNumber) {
    if (p_listenerNumber > 0 && p_listenerNumber <= FMOD_MAX_LISTENERS) {
        if (ERROR_CHECK_WITH_REASON(system->setNumListeners(p_listenerNumber), vformat("Cannot set listener count to %d", p_listenerNumber))) {
            systemListenerNumber = p_listenerNumber;
        }
    } else {
        GODOT_LOG_ERROR("Number of listeners must be set between 1 and 8")
    }
}

void FmodServer::add_listener(int index, Node* game_obj) {
    if (index >= 0 && index < systemListenerNumber) {
        Listener* listener = &listeners[index];
        listener->wrapper.set_node(game_obj);
        ERROR_CHECK_WITH_REASON(
          system->setListenerWeight(index, listener->weight),
          vformat("Cannot set listener %d weight to %f", index, listener->weight)
        );
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
    }
}

void FmodServer::remove_listener(int index, Node* game_obj) {
    if (index >= 0 && index < systemListenerNumber) {
        Listener* listener = &listeners[index];

        if (listener->wrapper.get_node() != game_obj) { return; }

        listener->wrapper.set_node(nullptr);
        ERROR_CHECK_WITH_REASON(system->setListenerWeight(index, 0), vformat("Cannot set listener %d weight to 0", index));
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
    }
}

int FmodServer::get_system_listener_number() const {
    return systemListenerNumber;
}

float FmodServer::get_system_listener_weight(const int index) {
    if (index >= 0 && index < systemListenerNumber) {
        float weight = 0;
        ERROR_CHECK_WITH_REASON(system->getListenerWeight(index, &weight), vformat("Cannot get listener %d weight", index));
        listeners[index].weight = weight;
        return weight;
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
        return 0;
    }
}

void FmodServer::set_system_listener_weight(const int index, float weight) {
    if (index >= 0 && index < systemListenerNumber) {
        listeners[index].weight = weight;
        ERROR_CHECK_WITH_REASON(system->setListenerWeight(index, weight), vformat("Cannot set listener %d weight to %f", index, weight));
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
    }
}

Transform3D FmodServer::get_listener_transform_3d(int index) {
    Transform3D transform;
    if (index >= 0 && index < systemListenerNumber) {
        FMOD_3D_ATTRIBUTES attr;
        ERROR_CHECK_WITH_REASON(
            system->getListenerAttributes(index, &attr),
            vformat("Cannot get listener %d transform_3d", index)
        );
        transform = FmodSpatial::transform_to_godot_3d(attr);
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
    }
    return transform;
}

Transform2D FmodServer::get_listener_transform_2d(int index) {
    Transform2D transform;
    if (index >= 0 && index < systemListenerNumber) {
        FMOD_3D_ATTRIBUTES attr;
        ERROR_CHECK_WITH_REASON(
            system->getListenerAttributes(index, &attr),
            vformat("Cannot get listener %d transform_2d", index)
        );
        transform = FmodSpatial::transform_to_godot_2d(attr);
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
    }
    return transform;
}

Vector3 FmodServer::get_listener_velocity_3d(int index) {
    Vector3 velocity;
    if (index >= 0 && index < systemListenerNumber) {
        FMOD_3D_ATTRIBUTES attr;
        ERROR_CHECK_WITH_REASON(system->getListenerAttributes(index, &attr), vformat("Cannot get listener %d velocity", index));
        velocity = FmodSpatial::vector_to_godot_3d(attr.velocity);
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
    }
    return velocity;
}

Vector2 FmodServer::get_listener_velocity_2d(int index) {
    Vector2 velocity;
    if (index >= 0 && index < systemListenerNumber) {
        FMOD_3D_ATTRIBUTES attr;
        ERROR_CHECK_WITH_REASON(system->getListenerAttributes(index, &attr), vformat("Cannot get listener %d velocity", index));
        velocity = FmodSpatial::vector_to_godot_2d(attr.velocity);
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
    }
    return velocity;
}

void FmodServer::set_listener_transform_3d(int index, const Transform3D& transform) {
    if (index >= 0 && index < systemListenerNumber) {
        FMOD_3D_ATTRIBUTES attr = FmodSpatial::attributes_to_fmod_3d(transform);
        ERROR_CHECK_WITH_REASON(
            system->setListenerAttributes(index, &attr),
            vformat("Cannot set listener %d transform_3d", index)
        );
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
    }
}

void FmodServer::set_listener_transform_2d(int index, const Transform2D& transform) {
    if (index >= 0 && index < systemListenerNumber) {
        FMOD_3D_ATTRIBUTES attr = FmodSpatial::attributes_to_fmod_2d(transform);
        ERROR_CHECK_WITH_REASON(
            system->setListenerAttributes(index, &attr),
            vformat("Cannot set listener %d transform_2d", index)
        );
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
    }
}

void FmodServer::set_listener_lock(int index, bool isLocked) {
    if (index >= 0 && index < systemListenerNumber) {
        listeners[index].listenerLock = isLocked;
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
    }
}

bool FmodServer::get_listener_lock(int index) {
    if (index >= 0 && index < systemListenerNumber) {
        return listeners[index].listenerLock;
    } else {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
        return false;
    }
}

Object* FmodServer::get_object_attached_to_listener(const int index) {
    if (index < 0 || index >= systemListenerNumber) {
        GODOT_LOG_ERROR("index of listeners must be set between 0 and the number of listeners set")
        return nullptr;
    }
    Object* node = listeners[index].wrapper.get_node();
    return node;
}

Ref<FmodBank> FmodServer::load_bank(const String& pathToBank, BitField<FmodBank::StudioLoadBankFlags> flags) {
    if (cache->has_bank(pathToBank)) { return cache->get_bank(pathToBank); }// bank is already loaded

#ifdef DEBUG_ENABLED
    if (!FileAccess::file_exists(pathToBank)) {
        GODOT_LOG_ERROR(vformat("Cannot load bank at %s", pathToBank))
        return {};
    }
#endif

    return cache->add_bank(pathToBank, fmod_enum_cast<FMOD_STUDIO_LOAD_BANK_FLAGS>(flags));
}

void FmodServer::unload_bank(const String& pathToBank) {
#ifdef DEBUG_ENABLED
    if (!FileAccess::file_exists(pathToBank)) {
        GODOT_LOG_ERROR(vformat("Cannot unload bank at %s", pathToBank))
        return;
    }
#endif

    cache->remove_bank(pathToBank);
}

bool FmodServer::banks_still_loading() {
    return cache->is_loading();
}

#ifdef IOS_ENABLED
uint32_t register_ios_dsp(FMOD_SYSTEM_PTR system, FMOD_DSP_DESCRIPTION* description, uint32_t* handle) {
    return reinterpret_cast<FMOD::System*>(system)->registerDSP(description, handle);
}

uint32_t register_ios_codec(FMOD_SYSTEM_PTR system, FMOD_CODEC_DESCRIPTION* description, uint32_t* handle) {
    return reinterpret_cast<FMOD::System*>(system)->registerCodec(description, handle);
}

uint32_t register_ios_output(FMOD_SYSTEM_PTR system, FMOD_OUTPUT_DESCRIPTION* description, uint32_t* handle) {
    return reinterpret_cast<FMOD::System*>(system)->registerOutput(description, handle);
}
#endif

void FmodServer::load_all_plugins(const Ref<FmodPluginsSettings>& p_settings) {
#ifndef IOS_ENABLED
    Vector<String> plugin_paths = get_fmod_plugins_libraries_paths(p_settings);
    for (const String& path : plugin_paths) {
#ifdef DEBUG_ENABLED
        GODOT_LOG_INFO(vformat("Will load %s", path));
#endif
        load_plugin(path);
    }
#else
    FMOD_IOS_INTERFACE interface {
      .system = coreSystem,
      .register_dsp_method = &register_ios_dsp,
      .register_codec_method = &register_ios_codec,
      .register_output_method = &register_ios_output
    };

    uint32_t plugin_count;
    uint32_t* plugin_handles = load_all_fmod_plugins(&interface, &plugin_count);
    for (uint32_t i = 0; i < plugin_count; ++i) {
        cache->add_plugin(plugin_handles[i]);
    }
    std::free(plugin_handles);
#endif
}

uint32_t FmodServer::load_plugin(const String& p_plugin_path, uint32_t p_priority) {
#ifndef IOS_ENABLED
    return cache->add_plugin(p_plugin_path, p_priority);
#endif
    return 0xFFFFFFFF;
}

void FmodServer::unload_plugin(uint32_t p_plugin_handle) {
    cache->remove_plugin(p_plugin_handle);
}

bool FmodServer::is_plugin_loaded(uint32_t p_plugin_handle) {
    return cache->has_plugin(p_plugin_handle);
}

bool FmodServer::check_vca_guid(const String& guid) {
    return cache->has_vca_guid(string_to_fmod_guid(guid.utf8().get_data()));
}

bool FmodServer::check_vca_path(const String& vcaPath) {
    return cache->has_vca_path(vcaPath);
}

bool FmodServer::check_bus_guid(const String& guid) {
    return cache->has_bus_guid(string_to_fmod_guid(guid.utf8().get_data()));
}

bool FmodServer::check_bus_path(const String& busPath) {
    return cache->has_bus_path(busPath);
}

bool FmodServer::check_event_guid(const String& guid) {
    return cache->has_event_guid(string_to_fmod_guid(guid.utf8().get_data()));
}

bool FmodServer::check_event_guid_internal(const FMOD_GUID& guid) {
    return cache->has_event_guid(guid);
}

bool FmodServer::check_event_path(const String& eventPath) {
    return cache->has_event_path(eventPath);
}

Ref<FmodVCA> FmodServer::get_vca_from_guid(const String& guid) {
    return cache->get_vca(string_to_fmod_guid(guid.utf8().get_data()));
}

Ref<FmodVCA> FmodServer::get_vca(const String& vcaPath) {
    return cache->get_vca(vcaPath);
}

Ref<FmodBus> FmodServer::get_bus_from_guid(const String& guid) {
    return cache->get_bus(string_to_fmod_guid(guid.utf8().get_data()));
}

Ref<FmodBus> FmodServer::get_bus(const String& busPath) {
    return cache->get_bus(busPath);
}

Ref<FmodEventDescription> FmodServer::get_event_from_guid(const String& guid) {
    return cache->get_event(string_to_fmod_guid(guid.utf8().get_data()));
}

Ref<FmodEventDescription> FmodServer::get_event_from_guid_internal(const FMOD_GUID& guid) {
    return cache->get_event(guid);
}

Ref<FmodEventDescription> FmodServer::get_event(const String& eventPath) {
    return cache->get_event(eventPath);
}

FMOD_GUID FmodServer::get_event_guid_internal(const String& event_path) {
    return cache->get_event_guid(event_path);
}

String FmodServer::get_event_guid(const String& event_path) {
    return fmod_guid_to_string(get_event_guid_internal(event_path));
}

String FmodServer::get_event_path_internal(const FMOD_GUID& guid) {
    return cache->get_event_path(guid);
}

String FmodServer::get_event_path(const String& guid) {
    return cache->get_event_path(string_to_fmod_guid(guid.utf8().get_data()));
}

Array FmodServer::get_all_vca() {
    Array array;
    for (KeyValue<FMOD_GUID, Ref<FmodVCA>>& entry : cache->vcas) {
        array.append(entry.value);
    }
    return array;
}

Array FmodServer::get_all_buses() {
    Array array;
    for (KeyValue<FMOD_GUID, Ref<FmodBus>>& entry : cache->buses) {
        array.append(entry.value);
    }
    return array;
}

Array FmodServer::get_all_event_descriptions() {
    Array array;
    for (KeyValue<FMOD_GUID, Ref<FmodEventDescription>>& entry : cache->event_descriptions) {
        array.append(entry.value);
    }
    return array;
}

Array FmodServer::get_all_banks() {
    Array array;
    for (KeyValue<String, FmodBank*>& entry : cache->banks) {
        array.append(Ref<FmodBank>(entry.value));
    }
    return array;
}

Ref<FmodEvent> FmodServer::create_event_instance_with_guid(const String& guid) {
    return create_event_instance_with_guid_internal(string_to_fmod_guid(guid.utf8().get_data()));
}

Ref<FmodEvent> FmodServer::create_event_instance_with_guid_internal(const FMOD_GUID& guid) {
    EventIdentifier parameters {};
    parameters.guid = guid;
    return _create_event_instance<EventIdentifierType::GUID>(parameters);
}

Ref<FmodEvent> FmodServer::create_event_instance(const String& eventPath) {
    return _create_event_instance<EventIdentifierType::PATH>({eventPath.utf8().get_data()});
}

Ref<FmodEvent> FmodServer::create_event_instance_from_description(const Ref<FmodEventDescription>& event_description) {
    EventIdentifier parameter {};
    parameter.event_description = event_description.ptr();
    return _create_event_instance<EventIdentifierType::EVENT_DESCRIPTION>(parameter);
}

Ref<FmodEventDescription> FmodServer::_get_event_description(const String& event_name) {
    bool found = cache->has_event_path(event_name);
    if (!found) {
        GODOT_LOG_WARNING("Event " + event_name + " can't be found. Check if the path is correct or the bank properly loaded.")
        return {};
    }

    return cache->get_event(event_name);
}

Ref<FmodEventDescription> FmodServer::_get_event_description(const FMOD_GUID& guid) {
    bool found = cache->has_event_guid(guid);
    if (!found) {
        String fmod_guid_string {fmod_guid_to_string(guid)};
        GODOT_LOG_WARNING("Event " + fmod_guid_string + " can't be found. Check if the path is correct or the bank properly loaded.")
        return {};
    }

    return cache->get_event(guid);
}

bool FmodServer::_is_usable(const Ref<FmodEventDescription>& desc) {
    if (desc.is_valid() && desc->is_valid()) { return true; }
    GODOT_LOG_ERROR("Cannot use the event: its description is missing or its bank is unloaded.")
    return false;
}

void FmodServer::play_one_shot_using_guid(const String& guid) {
    EventIdentifier parameter {};
    parameter.guid = string_to_fmod_guid(guid.utf8().get_data());
    return _play_one_shot<EventIdentifierType::GUID>(parameter, nullptr);
}

void FmodServer::play_one_shot(const String& event_name) {
    return _play_one_shot<EventIdentifierType::PATH>({event_name.utf8().get_data()}, nullptr);
}

void FmodServer::play_one_shot_using_event_description(const Ref<FmodEventDescription>& event_description) {
    EventIdentifier parameter {};
    parameter.event_description = event_description.ptr();
    return _play_one_shot<EventIdentifierType::EVENT_DESCRIPTION>(parameter, nullptr);
}

void FmodServer::play_one_shot_using_guid_with_params(const String& guid, const Dictionary& parameters) {
    EventIdentifier parameter {};
    parameter.guid = string_to_fmod_guid(guid.utf8().get_data());

    return _play_one_shot<EventIdentifierType::GUID>(parameter, nullptr, parameters);
}

void FmodServer::play_one_shot_with_params(const String& event_name, const Dictionary& parameters) {
    return _play_one_shot<EventIdentifierType::PATH>({event_name.utf8().get_data()}, nullptr, parameters);
}

void FmodServer::play_one_shot_using_event_description_with_params(const Ref<FmodEventDescription>& event_description, const Dictionary& parameters) {
    EventIdentifier parameter {};
    parameter.event_description = event_description.ptr();

    return _play_one_shot<EventIdentifierType::EVENT_DESCRIPTION>(parameter, nullptr, parameters);
}

void FmodServer::play_one_shot_using_guid_attached(const String& guid, Node* game_obj) {
    EventIdentifier parameter {};
    parameter.guid = string_to_fmod_guid(guid.utf8().get_data());
    return _play_one_shot<EventIdentifierType::GUID>(parameter, game_obj);
}

void FmodServer::play_one_shot_attached(const String& event_name, Node* game_obj) {
    return _play_one_shot<EventIdentifierType::PATH>({event_name.utf8().get_data()}, game_obj);
}

void FmodServer::play_one_shot_using_event_description_attached(const Ref<FmodEventDescription>& event_description, Node* game_obj) {
    EventIdentifier parameter {};
    parameter.event_description = event_description.ptr();
    return _play_one_shot<EventIdentifierType::EVENT_DESCRIPTION>(parameter, game_obj);
}

void FmodServer::play_one_shot_using_guid_attached_with_params(const String& guid, Node* game_obj, const Dictionary& parameters) {
    EventIdentifier parameter {};
    parameter.guid = string_to_fmod_guid(guid.utf8().get_data());
    return _play_one_shot<EventIdentifierType::GUID>(parameter, game_obj, parameters);
}

void FmodServer::play_one_shot_attached_with_params(const String& event_name, Node* game_obj, const Dictionary& parameters) {
    return _play_one_shot<EventIdentifierType::PATH>({event_name.utf8().get_data()}, game_obj, parameters);
}

void FmodServer::play_one_shot_using_event_description_attached_with_params(
  const Ref<FmodEventDescription>& event_description,
  Node* game_obj,
  const Dictionary& parameters
) {
    EventIdentifier parameter {};
    parameter.event_description = event_description.ptr();

    return _play_one_shot<EventIdentifierType::EVENT_DESCRIPTION>(parameter, game_obj, parameters);
}

unsigned int FmodServer::get_system_dsp_buffer_length() {
    unsigned int bufferLength;
    int numBuffers;
    ERROR_CHECK(coreSystem->getDSPBufferSize(&bufferLength, &numBuffers));
    return bufferLength;
}

int FmodServer::get_system_dsp_num_buffers() {
    unsigned int bufferLength;
    int numBuffers;
    ERROR_CHECK(coreSystem->getDSPBufferSize(&bufferLength, &numBuffers));
    return numBuffers;
}

void FmodServer::pause_all_events() {
    for (const Ref<FmodEvent>& eventInstance : runningEvents) {
        eventInstance->set_paused(true);
    }
}

void FmodServer::unpause_all_events() {
    for (const Ref<FmodEvent>& eventInstance : runningEvents) {
        eventInstance->set_paused(false);
    }
}

void FmodServer::mute_all_events() {
    if (cache->is_master_loaded()) {
        FMOD::Studio::Bus* masterBus = nullptr;
        if (ERROR_CHECK(system->getBus("bus:/", &masterBus))) { masterBus->setMute(true); }
    }
}

void FmodServer::unmute_all_events() {
    if (cache->is_master_loaded()) {
        FMOD::Studio::Bus* masterBus = nullptr;
        if (ERROR_CHECK(system->getBus("bus:/", &masterBus))) { masterBus->setMute(false); }
    }
}

void FmodServer::mixer_suspend() {
    ERROR_CHECK(coreSystem->mixerSuspend());
}

void FmodServer::mixer_resume() {
    ERROR_CHECK(coreSystem->mixerResume());
}

Ref<FmodFile> FmodServer::_load_file(const String& path, FMOD_MODE mode) {
    FMOD::Sound* sound = nullptr;
    ERROR_CHECK_WITH_REASON(coreSystem->createSound(path.utf8().get_data(), mode, nullptr, &sound), vformat("Cannot create sound %s", path));
    return FmodFile::create_ref(sound);
}

Ref<FmodFile> FmodServer::load_file_as_sound(const String& path) {
    return _load_file(path, FMOD_CREATESAMPLE);
}

Ref<FmodFile> FmodServer::load_file_as_music(const String& path) {
    return _load_file(path, FMOD_CREATESTREAM | FMOD_LOOP_NORMAL);
}

FMOD_STUDIO_SOUND_INFO FmodServer::get_sound_info(const String& sound_key) const {
    FMOD_STUDIO_SOUND_INFO sound_info;
    ERROR_CHECK_WITH_REASON(system->getSoundInfo(sound_key.utf8().get_data(), &sound_info), vformat("Cannot get sound info for %s", sound_key));
    return sound_info;
}

FMOD::Sound* FmodServer::create_sound(FMOD_STUDIO_SOUND_INFO& sound_info, FMOD_MODE mode) const {
    FMOD::Sound* sound {nullptr};
    ERROR_CHECK_WITH_REASON(
      coreSystem->createSound(sound_info.name_or_data, mode | sound_info.mode, &sound_info.exinfo, &sound),
      vformat("Cannot create sound %s with mode %s", sound_info.name_or_data, mode)
    );
    return sound;
}

// FMOD's own distance factor stays at 1: positions reach it already in meters, converted with the 2D or 3D factor.
void FmodServer::set_spatialization(float p_doppler_scale, float p_rolloff_scale) {
    if (ERROR_CHECK(coreSystem->set3DSettings(p_doppler_scale, 1.0f, p_rolloff_scale))) {
        GODOT_LOG_VERBOSE("FMOD Sound System: Successfully set spatialization settings")
    } else {
        GODOT_LOG_ERROR("FMOD Sound System: Failed to set spatialization settings")
    }
}

void FmodServer::set_distance_factors(float p_factor_2d, float p_factor_3d) {
    if (p_factor_2d <= 0 || p_factor_3d <= 0) {
        GODOT_LOG_ERROR("FMOD Sound System: Failed to set distance factors - they must be greater than 0!")
        return;
    }
    FmodSpatial::distance_factor_2d = p_factor_2d;
    FmodSpatial::distance_factor_3d = p_factor_3d;
}

void FmodServer::wait_for_all_loads() {
    ERROR_CHECK(system->flushSampleLoading());
    cache->update_pending();
}

Array FmodServer::get_available_drivers() {
    Array driverList;
    int numDrivers = 0;

    ERROR_CHECK(coreSystem->getNumDrivers(&numDrivers));

    for (int i = 0; i < numDrivers; ++i) {
        char name[MAX_DRIVER_NAME_SIZE];
        int sampleRate;
        FMOD_SPEAKERMODE speakerMode;
        int speakerModeChannels;
        ERROR_CHECK(coreSystem->getDriverInfo(i, name, MAX_DRIVER_NAME_SIZE, nullptr, &sampleRate, &speakerMode, &speakerModeChannels));
        String nameStr(name);

        Dictionary driverInfo;
        driverInfo["id"] = i;
        driverInfo["name"] = nameStr;
        driverInfo["sample_rate"] = sampleRate;
        driverInfo["speaker_mode"] = (int) speakerMode;
        driverInfo["number_of_channels"] = speakerModeChannels;
        driverList.push_back(driverInfo);
    }

    return driverList;
}

int FmodServer::get_driver() {
    int driverId = -1;
    ERROR_CHECK(coreSystem->getDriver(&driverId));
    return driverId;
}

void FmodServer::set_driver(const int id) {
    ERROR_CHECK(coreSystem->setDriver(id));
}

void FmodServer::_update_performance_data() {
    // get the CPU usage
    FMOD_STUDIO_CPU_USAGE studioCpuUsage;
    FMOD_CPU_USAGE cpuUsage;
    ERROR_CHECK(system->getCPUUsage(&studioCpuUsage, &cpuUsage));
    performanceData->dsp = cpuUsage.dsp;
    performanceData->geometry = cpuUsage.geometry;
    performanceData->stream = cpuUsage.stream;
    performanceData->update = cpuUsage.update;
    performanceData->convolution1 = cpuUsage.convolution1;
    performanceData->convolution2 = cpuUsage.convolution2;
    performanceData->studio = studioCpuUsage.update;

    // get the memory usage
    ERROR_CHECK(FMOD::Memory_GetStats(&performanceData->currently_allocated, &performanceData->max_allocated));

    // get the file usage
    long long sampleBytesRead = 0;
    long long streamBytesRead = 0;
    long long otherBytesRead = 0;
    ERROR_CHECK(coreSystem->getFileUsage(&sampleBytesRead, &streamBytesRead, &otherBytesRead));
    performanceData->sample_bytes_read = static_cast<int>(sampleBytesRead);
    performanceData->stream_bytes_read = static_cast<int>(streamBytesRead);
    performanceData->other_bytes_read = static_cast<int>(otherBytesRead);
}

Ref<FmodPerformanceData> FmodServer::get_performance_data() {
    return performanceData;
}

bool FmodServer::ensure_master_meter() {
    if (masterMeterDsp != nullptr) { return true; }
    if (!isInitialized || coreSystem == nullptr) { return false; }
    FMOD::ChannelGroup* master = nullptr;
    if (!ERROR_CHECK_WITH_REASON(coreSystem->getMasterChannelGroup(&master), "Cannot get the master channel group")
        || master == nullptr) {
        return false;
    }
    FMOD::DSP* dsp = nullptr;
    if (!ERROR_CHECK_WITH_REASON(master->getDSP(0, &dsp), "Cannot get the DSP of the master channel group")
        || dsp == nullptr) {
        return false;
    }
    if (!ERROR_CHECK_WITH_REASON(
            dsp->setMeteringEnabled(true, true),
            "Cannot enable metering on the master channel group"
        )) {
        return false;
    }
    masterMeterDsp = dsp;
    return true;
}

float FmodServer::master_level_db(bool rms) {
    if (!ensure_master_meter()) { return -std::numeric_limits<float>::infinity(); }
    FMOD_DSP_METERING_INFO info = {};
    if (!ERROR_CHECK_WITH_REASON(
            masterMeterDsp->getMeteringInfo(nullptr, &info),
            "Cannot read the master channel group metering"
        )
        || info.numsamples <= 0) {
        return -std::numeric_limits<float>::infinity();
    }
    int channels = info.numchannels;
    if (channels < 1) {
        channels = 1;
    } else if (channels > 32) {
        channels = 32;
    }
    float level = 0.0f;
    for (int i = 0; i < channels; i++) {
        float channel_level = rms ? info.rmslevel[i] : info.peaklevel[i];
        if (channel_level > level) { level = channel_level; }
    }
    return level > 1e-9f ? 20.0f * std::log10(level) : -std::numeric_limits<float>::infinity();
}

float FmodServer::get_master_peak_db() {
    return master_level_db(false);
}

float FmodServer::get_master_rms_db() {
    return master_level_db(true);
}

void FmodServer::set_global_parameter_by_name(const String& parameter_name, float value) {
    ERROR_CHECK_WITH_REASON(
      system->setParameterByName(parameter_name.utf8().get_data(), value),
      vformat("Cannot set global parameter %s to value %f", parameter_name, value)
    );
}

void FmodServer::set_global_parameter_by_name_with_label(const String& parameter_name, const String& label) {
    ERROR_CHECK_WITH_REASON(
      system->setParameterByNameWithLabel(parameter_name.utf8().get_data(), label.utf8().get_data()),
      vformat("Cannot set global parameter %s to value %s", parameter_name, label)
    );
}

float FmodServer::get_global_parameter_by_name(const String& parameter_name) {
    float value = 0.f;
    ERROR_CHECK_WITH_REASON(
      system->getParameterByName(parameter_name.utf8().get_data(), nullptr, &value),
      vformat("Cannot get global parameter %s", parameter_name)
    );
    return value;
}

void FmodServer::set_global_parameter_by_id(uint64_t parameter_id, const float value) {
    ERROR_CHECK_WITH_REASON(
      system->setParameterByID(ulong_to_fmod_parameter_id(parameter_id), value),
      vformat("Cannot set global parameter %d to value %f", parameter_id, value)
    );
}

void FmodServer::set_global_parameter_by_id_with_label(uint64_t parameter_id, const String& label) {
    ERROR_CHECK_WITH_REASON(
      system->setParameterByIDWithLabel(ulong_to_fmod_parameter_id(parameter_id), label.utf8().get_data()),
      vformat("Cannot set global parameter %d to value %s", parameter_id, label)
    );
}

float FmodServer::get_global_parameter_by_id(uint64_t parameter_id) {
    float value = -1.f;
    ERROR_CHECK_WITH_REASON(
      system->getParameterByID(ulong_to_fmod_parameter_id(parameter_id), nullptr, &value),
      vformat("Cannot get global parameter %d", parameter_id)
    );
    return value;
}

float FmodServer::get_global_parameter_user_value_by_name(const String& parameter_name) {
    float user_value = 0.f;
    ERROR_CHECK_WITH_REASON(
      system->getParameterByName(parameter_name.utf8().get_data(), &user_value),
      vformat("Cannot get user value of global parameter %s", parameter_name)
    );
    return user_value;
}

float FmodServer::get_global_parameter_user_value_by_id(uint64_t parameter_id) {
    float user_value = -1.f;
    ERROR_CHECK_WITH_REASON(
      system->getParameterByID(ulong_to_fmod_parameter_id(parameter_id), &user_value),
      vformat("Cannot get user value of global parameter %d", parameter_id)
    );
    return user_value;
}

Dictionary FmodServer::get_global_parameter_desc_by_name(const String& parameter_name) {
    Dictionary paramDesc;
    FMOD_STUDIO_PARAMETER_DESCRIPTION
    pDesc;
    if (ERROR_CHECK_WITH_REASON(
          system->getParameterDescriptionByName(parameter_name.utf8().get_data(), &pDesc),
          vformat("Cannot get global parameter %s", parameter_name)
        )) {
        paramDesc["name"] = String(pDesc.name);
        paramDesc["id_first"] = pDesc.id.data1;
        paramDesc["id_second"] = pDesc.id.data2;
        paramDesc["minimum"] = pDesc.minimum;
        paramDesc["maximum"] = pDesc.maximum;
        paramDesc["default_value"] = pDesc.defaultvalue;
    }

    return paramDesc;
}

Dictionary FmodServer::get_global_parameter_desc_by_id(uint64_t parameter_id) {
    Dictionary paramDesc;
    FMOD_STUDIO_PARAMETER_DESCRIPTION pDesc;
    if (ERROR_CHECK_WITH_REASON(
          system->getParameterDescriptionByID(ulong_to_fmod_parameter_id(parameter_id), &pDesc),
          vformat("Cannot get global parameter %d", parameter_id)
        )) {
        paramDesc["name"] = String(pDesc.name);
        paramDesc["id_first"] = pDesc.id.data1;
        paramDesc["id_second"] = pDesc.id.data2;
        paramDesc["minimum"] = pDesc.minimum;
        paramDesc["maximum"] = pDesc.maximum;
        paramDesc["default_value"] = pDesc.defaultvalue;
    }

    return paramDesc;
}

int FmodServer::get_global_parameter_desc_count() {
    int count = 0;
    ERROR_CHECK(system->getParameterDescriptionCount(&count));
    return count;
}

Array FmodServer::get_global_parameter_desc_list() {
    Array a;
    FMOD_STUDIO_PARAMETER_DESCRIPTION
    descList[256];
    int count = 0;
    ERROR_CHECK(system->getParameterDescriptionList(descList, 256, &count));
    for (int i = 0; i < count; ++i) {
        auto pDesc = descList[i];
        Dictionary paramDesc;
        paramDesc["name"] = String(pDesc.name);
        paramDesc["id_first"] = pDesc.id.data1;
        paramDesc["id_second"] = pDesc.id.data2;
        paramDesc["minimum"] = pDesc.minimum;
        paramDesc["maximum"] = pDesc.maximum;
        paramDesc["default_value"] = pDesc.defaultvalue;
        a.append(paramDesc);
    }
    return a;
}

void FmodServer::add_callback(const Callback& callback) {
    MutexLock lock(callback_mutex);
    callbacks_to_process.push_back(callback);
}

void FmodServer::_apply_parameter_dict_to_event(const Ref<FmodEvent>& p_event, const Dictionary& parameters) {
    Array keys = parameters.keys();
    for (int i = 0; i < keys.size(); ++i) {
        Variant& key = keys[i];
        const Variant& value = parameters[keys[i]];

        if (key.get_type() == Variant::Type::INT) {
            if (value.get_type() == Variant::Type::STRING) {
                p_event->set_parameter_by_id_with_label(key, value);
                continue;
            }
            p_event->set_parameter_by_id(key, value);
            continue;
        }

        if (value.get_type() == Variant::Type::STRING) {
            p_event->set_parameter_by_name_with_label(key, value);
            continue;
        }
        p_event->set_parameter_by_name(key, value);
    }
}
