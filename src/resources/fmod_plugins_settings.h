#ifndef GODOTFMOD_FMOD_PLUGINS_SETTINGS_H
#define GODOTFMOD_FMOD_PLUGINS_SETTINGS_H

#ifdef GDEXTENSION
#include <classes/resource.hpp>
#include <variant/typed_array.hpp>
#else
#include "core/io/resource.h"
#include "core/variant/typed_array.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    class FmodStaticPluginMethod : public Resource {
        GDCLASS(FmodStaticPluginMethod, Resource)

    public:
        enum Type {
            CODEC,
            DSP,
            OUTPUT,

            COUNT
        };

        void set_type(Type p_type);
        Type get_type() const;

        void set_function_name(const String& p_function_name);
        const String& get_function_name() const;

    private:
        Type _type = Type::CODEC;
        String _function_name;

    protected:
        static void _bind_methods();
    };

    class FmodPluginsSettings : public Resource {
        GDCLASS(FmodPluginsSettings, Resource)

    public:
        void set_plugins_base_path(const String& p_base_path);
        const String& get_plugins_base_path() const;

        void set_dynamic_plugin_list(const PackedStringArray& p_dynamic_plugin_list);
        const PackedStringArray& get_dynamic_plugin_list() const;

        void set_static_plugins_methods(const TypedArray<FmodStaticPluginMethod>& p_static_plugins_settings);
        TypedArray<FmodStaticPluginMethod> get_static_plugins_methods() const;

        static Ref<FmodPluginsSettings> get_from_project_settings();

        FmodPluginsSettings() = default;
        ~FmodPluginsSettings() = default;

        static constexpr const char* RESOURCE_OPTION = "Plugins/configuration";
        static constexpr const char* DEFAULT_RESOURCE_OPTION = "";

    private:
        String _plugins_base_path;
        PackedStringArray _dynamic_plugin_list;
        TypedArray<FmodStaticPluginMethod> _static_plugins_methods;

    protected:
        static void _bind_methods();
    };

#ifdef GDEXTENSION
}
#endif

#ifdef GDEXTENSION
VARIANT_ENUM_CAST(godot::FmodStaticPluginMethod::Type);
#else
VARIANT_ENUM_CAST(FmodStaticPluginMethod::Type);
#endif


#endif //GODOTFMOD_FMOD_PLUGINS_SETTINGS_H
