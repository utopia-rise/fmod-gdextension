#ifdef TOOLS_ENABLED

#ifndef GODOTFMOD_FMOD_EDITOR_EXPORT_PLUGIN_H
#define GODOTFMOD_FMOD_EDITOR_EXPORT_PLUGIN_H

#include <resources/fmod_plugins_settings.h>

#ifdef GDEXTENSION
#include <godot_cpp/classes/editor_export_platform.hpp>
#include <classes/editor_export_plugin.hpp>
#else
#include "editor/export/editor_export_platform.h"
#include "editor/export/editor_export_plugin.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    class FmodEditorExportPlugin : public EditorExportPlugin {
        GDCLASS(FmodEditorExportPlugin, EditorExportPlugin)

    public:
        #ifdef GDEXTENSION
        void _export_begin(const PackedStringArray &features, bool is_debug, const String &path, uint32_t flags) override;
        String _get_name() const override;
        bool _supports_platform(const Ref<EditorExportPlatform>& platform) const override;
        virtual TypedArray<Dictionary> _get_export_options(const Ref<EditorExportPlatform>& platform) const override;
        #else
        void _export_begin(const HashSet<String> &p_features, bool p_debug, const String &p_path, int p_flags) override;
        String get_name() const override;
        bool supports_platform(const Ref<EditorExportPlatform> &p_export_platform) const override;
        void _get_export_options(const Ref<EditorExportPlatform> &p_export_platform, List<EditorExportPlatform::ExportOption> *r_options) const override;
        #endif

        String _get_export_option_warning(const Ref<EditorExportPlatform>& platform, const String& option) const override;

        static void _bind_methods();

        FmodEditorExportPlugin() = default;
        ~FmodEditorExportPlugin() = default;

    private:
        static PackedStringArray _get_libraries_to_export(const Ref<FmodPluginsSettings>& settings, const String& p_os_name, const String& p_extension, const String& p_arch = "");
    };

#ifdef GDEXTENSION
}
#endif

#endif// GODOTFMOD_FMOD_EDITOR_EXPORT_PLUGIN_H

#endif
