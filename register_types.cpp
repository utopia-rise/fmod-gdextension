#include "src/callback/audio_callbacks.h"
#include "src/callback/file_callbacks_async.h"
#include "src/constants.h"
#include "src/core/fmod_file.h"
#include "src/core/fmod_sound.h"
#include "src/data/performance_data.h"
#include "src/fmod_server.h"
#include "src/fmod_string_names.h"
#include "src/nodes/fmod_bank_loader.h"
#include "src/nodes/fmod_event_emitter_2d.h"
#include "src/nodes/fmod_event_emitter_3d.h"
#include "src/nodes/fmod_listener_2d.h"
#include "src/nodes/fmod_listener_3d.h"
#include "src/nodes/fmod_runtime.h"
#include "src/resources/fmod_plugins_settings.h"
#include "src/resources/fmod_settings.h"
#include "src/studio/fmod_bank.h"
#include "src/studio/fmod_bus.h"
#include "src/studio/fmod_event.h"
#include "src/studio/fmod_event_description.h"
#include "src/studio/fmod_vca.h"

#ifdef TOOLS_ENABLED
#include <tools//fmod_editor_export_plugin.h>
#endif

#include "register_types.h"
#include "src/studio/fmod_parameter_description.h"
#include "src/tools/fmod_editor_plugin.h"

#ifdef GDEXTENSION
#include <classes/engine.hpp>
#include <classes/project_settings.hpp>

using namespace godot;

#else
#include "core/config/engine.h"
#include "core/config/project_settings.h"
#endif

static FmodServer* fmod_singleton;

void initialize_fmod() {
#ifdef TOOLS_ENABLED
    if (Engine::get_singleton()->is_editor_hint()) {
        FmodServer::get_singleton()->init();
        return;
    }
#endif

    bool auto_initialize = ProjectSettings::get_singleton()->get_setting(
        vformat("%s/%s", FMOD_SETTINGS_BASE_PATH, FMOD_SETTING_AUTO_INITIALIZE),
        DEFAULT_AUTO_INITIALIZE
    );

    if (auto_initialize) { FmodServer::get_singleton()->init(); }
}

void initialize_fmod_module(ModuleInitializationLevel p_level) {
    if (p_level == MODULE_INITIALIZATION_LEVEL_CORE) {
        // initialise filerunner singleton by calling it.
        FmodStringNames::create();
#ifndef WEB_ENABLED
        Callbacks::GodotFileRunner::get_singleton();
#endif
    }
    if (p_level == MODULE_INITIALIZATION_LEVEL_SCENE) {
        // Data
        ClassDB::register_abstract_class<FmodPerformanceData>();

        // Core
        ClassDB::register_abstract_class<FmodSound>();
        ClassDB::register_abstract_class<FmodFile>();
        ClassDB::register_abstract_class<FmodChannelGroup>();

        // Studio
        ClassDB::register_abstract_class<FmodBank>();
        ClassDB::register_abstract_class<FmodEventDescription>();
        ClassDB::register_abstract_class<FmodParameterDescription>();

        ClassDB::register_abstract_class<FmodEvent>();
        ClassDB::register_abstract_class<FmodBus>();
        ClassDB::register_abstract_class<FmodVCA>();

        // Nodes
        ClassDB::register_class<FmodListener3D>();
        ClassDB::register_class<FmodListener2D>();
        ClassDB::register_class<FmodEventEmitter2D>();
        ClassDB::register_class<FmodEventEmitter3D>();
        ClassDB::register_class<FmodBankLoader>();
        ClassDB::register_internal_class<FmodRuntime>();

        // Resources
        ClassDB::register_class<FmodSettings>();
        ClassDB::register_class<FmodStaticPluginMethod>();
        ClassDB::register_class<FmodPluginsSettings>();
        ClassDB::register_internal_class<FmodAudioStream>();
        ClassDB::register_internal_class<FmodAudioStreamPlayback>();

        // Server
        ClassDB::register_abstract_class<FmodServer>();
        fmod_singleton = memnew(FmodServer);
        #ifdef GDEXTENSION
        Engine::get_singleton()->register_singleton("FmodServer", FmodServer::get_singleton());
        #else
        Engine::get_singleton()->add_singleton(Engine::Singleton("FmodServer", FmodServer::get_singleton()));
        #endif
        initialize_fmod();
    }
#ifdef TOOLS_ENABLED
    if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
        ClassDB::register_class<FmodEditorExportPlugin>();
        ClassDB::register_class<FmodEditorPlugin>();
        EditorPlugins::add_by_type<FmodEditorPlugin>();
    }
#endif
}

void uninitialize_fmod_module(ModuleInitializationLevel p_level) {
    if (p_level == MODULE_INITIALIZATION_LEVEL_CORE) {
#ifndef WEB_ENABLED
        Callbacks::GodotFileRunner::get_singleton()->finish();
#endif
        FmodStringNames::free();
    }
    if (p_level == MODULE_INITIALIZATION_LEVEL_SCENE) {
        fmod_singleton->shutdown();
        FmodSettings::free_project_settings();

        #ifdef GDEXTENSION
        Engine::get_singleton()->unregister_singleton("FmodServer");
        #else
        Engine::get_singleton()->remove_singleton("FmodServer");
        #endif
        memdelete(fmod_singleton);
    }
}

#ifdef GDEXTENSION
extern "C" {

// Initialization.

GDExtensionBool GDE_EXPORT
fmod_library_init(GDExtensionInterfaceGetProcAddress p_get_proc_address, GDExtensionClassLibraryPtr p_library, GDExtensionInitialization *r_initialization) {
    GDExtensionBinding::InitObject init_obj(p_get_proc_address, p_library, r_initialization);

    init_obj.register_initializer(initialize_fmod_module);
    init_obj.register_terminator(uninitialize_fmod_module);
    init_obj.set_minimum_library_initialization_level(MODULE_INITIALIZATION_LEVEL_CORE);

    return init_obj.init();
}

}
#endif
