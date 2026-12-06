#ifndef GODOTFMOD_FMOD_SERVER_H
#define GODOTFMOD_FMOD_SERVER_H

#include "core/fmod_file.h"
#include "data/performance_data.h"
#include "fmod_cache.h"
#include "resources/fmod_plugins_settings.h"
#include "studio/fmod_bank.h"
#include "studio/fmod_bus.h"
#include "studio/fmod_event.h"
#include "studio/fmod_event_description.h"
#include "studio/fmod_vca.h"

#include <callback/event_callbacks.h>
#include <resources/fmod_settings.h>
#include <fmod.hpp>
#include <fmod_studio.hpp>

#ifdef GDEXTENSION
#include "core/object_id.hpp"
#include "core/binder_common.hpp"
#include "templates/hash_map.hpp"
#include "templates/local_vector.hpp"
#include "templates/mutex.hpp"
#include "templates/vector.hpp"
#include "variant/string.hpp"
#include <classes/canvas_item.hpp>
#include <classes/global_constants.hpp>
#include <classes/object.hpp>
#include <core/object.hpp>
#include <godot.hpp>
#include <variant/utility_functions.hpp>
#else
#include "core/object/object_id.h"
#include "core/variant/binder_common.h"
#include "core/templates/hash_map.h"
#include "core/templates/local_vector.h"
#include "core/os/mutex.h"
#include "core/templates/vector.h"
#include "core/string/ustring.h"
#include "scene/main/canvas_item.h"
#include "core/object/object.h"
#include "core/variant/variant.h"
#include "core/variant/variant_utility.h"
#include "core/object/class_db.h"
#include "core/variant/binder_common.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    struct OneShot {
        NodeWrapper wrapper;
        Ref<FmodEvent> instance;
    };

    struct Listener {
        NodeWrapper wrapper;
        bool listenerLock = false;
        float weight = 1.0;
    };

    struct Callback {
        FMOD_STUDIO_EVENT_CALLBACK_TYPE type;
        #ifdef GDEXTENSION
        godot::Callable callable;
        #else
        Callable callable;
        #endif
        Dictionary fmod_callback_properties;
    };

    class FmodServer : public Object {
        GDCLASS(FmodServer, Object);

        static FmodServer* singleton;

    public:
        // Not registered with Godot: no method or property takes it yet.
        enum InitFlags : uint32_t {
            INIT_3D_RIGHTHANDED = FMOD_INIT_3D_RIGHTHANDED,
            CHANNEL_DISTANCEFILTER = FMOD_INIT_CHANNEL_DISTANCEFILTER,
            CHANNEL_LOWPASS = FMOD_INIT_CHANNEL_LOWPASS,
            GEOMETRY_USECLOSEST = FMOD_INIT_GEOMETRY_USECLOSEST,
            INIT_NORMAL = FMOD_INIT_NORMAL,
            PREFER_DOLBY_DOWNMIX = FMOD_INIT_PREFER_DOLBY_DOWNMIX,
            PROFILE_ENABLE = FMOD_INIT_PROFILE_ENABLE,
            PROFILE_METER_ALL = FMOD_INIT_PROFILE_METER_ALL,
            STREAM_FROM_UPDATE = FMOD_INIT_STREAM_FROM_UPDATE,
            THREAD_UNSAFE = FMOD_INIT_THREAD_UNSAFE,
            VOL0_BECOMES_VIRTUAL = FMOD_INIT_VOL0_BECOMES_VIRTUAL,
        };

        // Not registered with Godot: no method or property takes it yet.
        enum StudioInitFlags : uint32_t {
            STUDIO_INIT_NORMAL = FMOD_STUDIO_INIT_NORMAL,
            LIVEUPDATE = FMOD_STUDIO_INIT_LIVEUPDATE,
            ALLOW_MISSING_PLUGINS = FMOD_STUDIO_INIT_ALLOW_MISSING_PLUGINS,
            SYNCHRONOUS_UPDATE = FMOD_STUDIO_INIT_SYNCHRONOUS_UPDATE,
            DEFERRED_CALLBACKS = FMOD_STUDIO_INIT_DEFERRED_CALLBACKS,
            LOAD_FROM_UPDATE = FMOD_STUDIO_INIT_LOAD_FROM_UPDATE,
        };

        // Not registered with Godot: no method or property takes it yet.
        enum StudioSystemCallbackType : uint32_t {
            PREUPDATE = FMOD_STUDIO_SYSTEM_CALLBACK_PREUPDATE,
            POSTUPDATE = FMOD_STUDIO_SYSTEM_CALLBACK_POSTUPDATE,
            BANK_UNLOAD = FMOD_STUDIO_SYSTEM_CALLBACK_BANK_UNLOAD,
            LIVEUPDATE_CONNECTED = FMOD_STUDIO_SYSTEM_CALLBACK_LIVEUPDATE_CONNECTED,
            LIVEUPDATE_DISCONNECTED = FMOD_STUDIO_SYSTEM_CALLBACK_LIVEUPDATE_DISCONNECTED,
            ALL = FMOD_STUDIO_SYSTEM_CALLBACK_ALL,
        };

        union EventIdentifier {
            const char* string_identifier;
            FMOD_GUID guid;
            FmodEventDescription* event_description;
        };

        enum EventIdentifierType {
            PATH,
            GUID,
            EVENT_DESCRIPTION
        };

        union ParameterIdentifier {
            String* name;
            uint64_t id;
        };

        struct ParameterValue {
            ParameterIdentifier identifier;
            Variant value;
            Variant::Type variant_type;
            bool should_load_by_id;
        };

    private:
        FMOD::Studio::System* system;
        FMOD::System* coreSystem;

        inline static bool isInitialized = false;
        bool isNotInitializedPrinted;

        String godotAudioBus;
        ObjectID runtime;
        void add_runtime_to_scene_tree();

        FmodCache* cache;

        int systemListenerNumber = 1;
        Listener listeners[FMOD_MAX_LISTENERS];

        Vector<OneShot*> oneShots;
        Vector<Ref<FmodEvent>> runningEvents;

        Ref<FmodPerformanceData> performanceData;

        // Direct call from fmod thread cannot be made as we cannot interact with scene tree from another thread (thread
        // guard).
        // call_deferred is not implemented in godot-cpp.
        // Would have prefered a SpinLock but does not seems to exist in godot-cpp.
        // TODO: Change when https://github.com/godotengine/godot-cpp/pull/1091 is merged.
        Mutex callback_mutex;
        List<Callback> callbacks_to_process;

        void _set_listener_attributes();

        Ref<FmodEventDescription> _get_event_description(const String& event_name);
        Ref<FmodEventDescription> _get_event_description(const FMOD_GUID& guid);
        static bool _is_usable(const Ref<FmodEventDescription>& desc);

        void _update_performance_data();

    public:
        FmodServer();

        ~FmodServer() override;

        static FmodServer* get_singleton();
        static bool is_initialized() { return isInitialized; }

        // LIFECYCLE
        void init(const Ref<FmodSettings>& p_settings = Ref<FmodSettings>());
        void update();
        void shutdown();
        String get_godot_audio_bus() const;

        // SETTINGS
        void set_spatialization(float p_doppler_scale, float p_rolloff_scale);
        void set_distance_factors(float p_factor_2d, float p_factor_3d);
        unsigned int get_system_dsp_buffer_length();
        int get_system_dsp_num_buffers();

        // OBJECTS
        bool check_vca_guid(const String& guid);
        bool check_vca_path(const String& vcaPath);
        bool check_bus_guid(const String& guid);
        bool check_bus_path(const String& busPath);
        bool check_event_guid(const String& guid);
        bool check_event_guid_internal(const FMOD_GUID& guid);
        bool check_event_path(const String& eventPath);
        Ref<FmodVCA> get_vca_from_guid(const String& guid);
        Ref<FmodVCA> get_vca(const String& vcaPath);
        Ref<FmodBus> get_bus_from_guid(const String& guid);
        Ref<FmodBus> get_bus(const String& busPath);
        Ref<FmodEventDescription> get_event_from_guid(const String& guid);
        Ref<FmodEventDescription> get_event_from_guid_internal(const FMOD_GUID& guid);
        Ref<FmodEventDescription> get_event(const String& eventPath);
        FMOD_GUID get_event_guid_internal(const String& event_path);
        String get_event_guid(const String& event_path);
        String get_event_path_internal(const FMOD_GUID& guid);
        String get_event_path(const String& guid);
        Array get_all_vca();
        Array get_all_buses();
        Array get_all_event_descriptions();
        Array get_all_banks();

        // DEBUGGING
        Array get_available_drivers();
        int get_driver();
        void set_driver(int id);
        Ref<FmodPerformanceData> get_performance_data();

        // GLOBAL PARAMETERS
        void set_global_parameter_by_name(const String& parameter_name, float value);
        void set_global_parameter_by_name_with_label(const String& parameter_name, const String& label);
        float get_global_parameter_by_name(const String& parameter_name);
        void set_global_parameter_by_id(uint64_t parameter_id, float value);
        void set_global_parameter_by_id_with_label(uint64_t parameter_id, const String& label);
        float get_global_parameter_by_id(uint64_t parameter_id);
        float get_global_parameter_user_value_by_name(const String& parameter_name);
        float get_global_parameter_user_value_by_id(uint64_t parameter_id);
        Dictionary get_global_parameter_desc_by_name(const String& parameter_name);
        Dictionary get_global_parameter_desc_by_id(uint64_t parameter_id);
        int get_global_parameter_desc_count();
        Array get_global_parameter_desc_list();

        // LISTENERS
        void add_listener(int index, Node* game_obj);
        void remove_listener(int index, Node* game_obj);
        void set_system_listener_number(int listenerNumber);
        int get_system_listener_number() const;
        float get_system_listener_weight(int index);
        void set_system_listener_weight(int index, float weight);
        Transform3D get_listener_transform_3d(int index);
        Transform2D get_listener_transform_2d(int index);
        Vector3 get_listener_velocity_3d(int index);
        Vector2 get_listener_velocity_2d(int index);
        void set_listener_transform_3d(int index, const Transform3D& transform);
        void set_listener_transform_2d(int index, const Transform2D& transform);
        void set_listener_lock(int index, bool isLocked);
        bool get_listener_lock(int index);
        Object* get_object_attached_to_listener(int index);

        // BANKS
        Ref<FmodBank> load_bank(const String& pathToBank, BitField<FmodBank::StudioLoadBankFlags> flags);
        void unload_bank(const String& pathToBank);
        bool banks_still_loading();

        // PLUGINS
        void load_all_plugins(const Ref<FmodPluginsSettings>& p_settings);
        uint32_t load_plugin(const String& p_plugin_path, uint32_t p_priority = 0);
        void unload_plugin(uint32_t p_plugin_handle);
        bool is_plugin_loaded(uint32_t p_plugin_handle);

        // EVENTS
    private:
        template<EventIdentifierType parameter_type>
        Ref<FmodEvent> _create_event_instance(const EventIdentifier& identifier);
    public:
        Ref<FmodEvent> create_event_instance_with_guid(const String& guid);
        Ref<FmodEvent> create_event_instance_with_guid_internal(const FMOD_GUID& guid);
        Ref<FmodEvent> create_event_instance(const String& eventPath);
        Ref<FmodEvent> create_event_instance_from_description(const Ref<FmodEventDescription>& event_description);

        // SOUNDS
    private:
        Ref<FmodFile> _load_file(const String& path, FMOD_MODE mode);
    public:
        Ref<FmodFile> load_file_as_sound(const String& path);
        Ref<FmodFile> load_file_as_music(const String& path);
        FMOD_STUDIO_SOUND_INFO get_sound_info(const String& sound_key) const;
        FMOD::Sound* create_sound(FMOD_STUDIO_SOUND_INFO& sound_info, FMOD_MODE mode) const;

        //CALLBACKS
        void add_callback(const Callback& callback);

        /* Helper methods */
    private:
        template<EventIdentifierType parameter_type>
        Ref<FmodEventDescription> fetch_event_description(const EventIdentifier& identifier);
        template<EventIdentifierType parameter_type>
        void _play_one_shot(const EventIdentifier& identifier, Node* game_obj, const Dictionary& parameters = Dictionary());
        static void _apply_parameter_dict_to_event(const Ref<FmodEvent>& p_event, const Dictionary& parameters);

    public:
        template<class TParameter>
        void apply_parameter_list_to_event(const Ref<FmodEvent>& p_event, const LocalVector<TParameter>& parameters);

        void play_one_shot(const String& event_name);
        void play_one_shot_with_params(const String& event_name, const Dictionary& parameters);
        void play_one_shot_attached(const String& event_name, Node* game_obj);
        void play_one_shot_attached_with_params(const String& event_name, Node* game_obj, const Dictionary& parameters);

        void play_one_shot_using_guid(const String& guid);
        void play_one_shot_using_guid_with_params(const String& guid, const Dictionary& parameters);
        void play_one_shot_using_guid_attached(const String& guid, Node* game_obj);
        void play_one_shot_using_guid_attached_with_params(const String& guid, Node* game_obj, const Dictionary& parameters);

        void play_one_shot_using_event_description(const Ref<FmodEventDescription>& event_description);
        void play_one_shot_using_event_description_with_params(const Ref<FmodEventDescription>& event_description, const Dictionary& parameters);
        void play_one_shot_using_event_description_attached(const Ref<FmodEventDescription>& event_description, Node* game_obj);
        void play_one_shot_using_event_description_attached_with_params(const Ref<FmodEventDescription>& event_description, Node* game_obj, const Dictionary& parameters);

        void pause_all_events();
        void unpause_all_events();
        void mute_all_events();
        void unmute_all_events();
        void mixer_suspend();
        void mixer_resume();
        void wait_for_all_loads();

    protected:
        static void _bind_methods();
    };

    template<FmodServer::EventIdentifierType parameter_type>
    Ref<FmodEventDescription> FmodServer::fetch_event_description(const FmodServer::EventIdentifier& identifier){
        Ref<FmodEventDescription> desc;
        switch (parameter_type) {
            case PATH:
                desc = _get_event_description(identifier.string_identifier);
                break;
            case GUID:
                desc = _get_event_description(identifier.guid);
                break;
            case EVENT_DESCRIPTION:
                desc = Ref<FmodEventDescription>(identifier.event_description);
                break;
        }
        return desc;
    }

    template<FmodServer::EventIdentifierType parameter_type>
    Ref<FmodEvent> FmodServer::_create_event_instance(const EventIdentifier& identifier) {
        Ref<FmodEventDescription> desc = fetch_event_description<parameter_type>(identifier);
        if (!_is_usable(desc)) { return {}; }

        FMOD::Studio::EventInstance* eventInstance = nullptr;
        ERROR_CHECK(desc->get_wrapped()->createInstance(&eventInstance));

        Ref<FmodEvent> ref = FmodEvent::create_ref(eventInstance);
        if (ref.is_null() || !ref->is_valid()) {
            GODOT_LOG_WARNING("Event Instance is invalid.")
            return {};
        }

        ref->get_wrapped()->setUserData(ref.ptr());
        runningEvents.push_back(ref);
        return ref;
    }

    template<FmodServer::EventIdentifierType parameter_type>
    void FmodServer::_play_one_shot(const FmodServer::EventIdentifier& identifier, Node* game_obj, const Dictionary& parameters) {
        Ref<FmodEventDescription> desc =  fetch_event_description<parameter_type>(identifier);
        if (!_is_usable(desc)) { return; }
        if (!desc->is_one_shot()){
            GODOT_LOG_WARNING(desc->get_path() + " is not a OneShot event.")
            return;
        }

        Ref<FmodEvent> ref = _create_event_instance<parameter_type>(identifier);

        if (ref.is_null()) { return; }

        if (!parameters.is_empty()) {
            // set the initial parameter values
            _apply_parameter_dict_to_event(ref, parameters);
        }

        if(game_obj){
            auto* oneShot = new OneShot {NodeWrapper {game_obj}, ref};
            ref->set_node_attributes(game_obj);
            oneShots.push_back(oneShot);
        }

        ref->start();
        ref->release();
    }

    template<class TParameter>
    void FmodServer::apply_parameter_list_to_event(const Ref<FmodEvent>& p_event, const LocalVector<TParameter>& parameters) {
        for (const TParameter& parameter : parameters) {
            if (parameter.should_load_by_id) {
                if (parameter.variant_type == Variant::Type::STRING) {
                    p_event->set_parameter_by_id_with_label(parameter.identifier.id, parameter.value);
                    continue;
                }
                p_event->set_parameter_by_id(parameter.identifier.id, parameter.value);
                continue;
            }

            if (parameter.variant_type == Variant::Type::STRING) {
                p_event->set_parameter_by_name_with_label(*parameter.identifier.name, parameter.value);
                continue;
            }
            p_event->set_parameter_by_name(*parameter.identifier.name, parameter.value);
        }
    }

#ifdef GDEXTENSION
}// namespace godot
#endif

#endif// GODOTFMOD_FMOD_SERVER_H
