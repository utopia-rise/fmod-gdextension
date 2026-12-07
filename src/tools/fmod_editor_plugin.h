#ifdef TOOLS_ENABLED

#ifndef GODOTFMOD_FMOD_EDITOR_PLUGIN_H
#define GODOTFMOD_FMOD_EDITOR_PLUGIN_H

#include "fmod_editor_export_plugin.h"
#include "studio/fmod_bank.h"

#ifdef GDEXTENSION
#include <classes/editor_plugin.hpp>
#else
#include "editor/plugins/editor_plugin.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    class FmodEditorPlugin : public EditorPlugin {
        GDCLASS(FmodEditorPlugin, EditorPlugin)
    public:
        #ifdef GDEXTENSION
        void _ready() override;
        #else
        void _ready();
        #endif

        FmodEditorPlugin() = default;
        ~FmodEditorPlugin() = default;

    private:
        bool godot_bus_settings_hidden = false;

        static void add_setting(
            const String& p_name,
            const Variant& p_default_value,
            Variant::Type p_type,
            PropertyHint p_hint = PROPERTY_HINT_NONE,
            const String& p_hint_string = "",
            bool p_basic = true
        );
        void update_godot_bus_settings_visibility();

    protected:
        static void _bind_methods();
    };

#ifdef GDEXTENSION
}
#endif

#endif// GODOTFMOD_FMOD_EDITOR_PLUGIN_H

#endif
