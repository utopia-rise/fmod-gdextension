#include "fmod_plugins_settings.h"

#include "constants.h"

#include <helpers/common.h>

#ifdef GDEXTENSION
#include <classes/project_settings.hpp>
#include <classes/resource_loader.hpp>

using namespace godot;
#else
#include "core/config/project_settings.h"
#include "core/io/resource_loader.h"
#include "core/object/class_db.h"
#endif

void FmodPluginsSettings::set_plugins_base_path(const String& p_base_path) {
    _plugins_base_path = p_base_path;
}

const String& FmodPluginsSettings::get_plugins_base_path() const {
    return _plugins_base_path;
}

void FmodPluginsSettings::set_dynamic_plugin_list(const PackedStringArray& p_dynamic_plugin_list) {
    _dynamic_plugin_list = p_dynamic_plugin_list;
}

const PackedStringArray& FmodPluginsSettings::get_dynamic_plugin_list() const {
    return _dynamic_plugin_list;
}

Ref<FmodPluginsSettings> FmodPluginsSettings::get_from_project_settings() {
    ProjectSettings* project_settings = ProjectSettings::get_singleton();

    String resource_path = project_settings->get_setting(
        vformat("%s/%s", FMOD_SETTINGS_BASE_PATH, RESOURCE_OPTION),
        FmodPluginsSettings::DEFAULT_RESOURCE_OPTION
    );
    if (resource_path.is_empty()) {
        Ref<FmodPluginsSettings> settings;
        settings.instantiate();
        return settings;
    }

    #ifdef GDEXTENSION
    if (!ResourceLoader::get_singleton()->exists(resource_path)) {
    #else
    if (!ResourceLoader::exists(resource_path)) {
    #endif

        GODOT_LOG_WARNING(vformat("Cannot find FmodPluginsSettings at %s", resource_path));

        Ref<FmodPluginsSettings> settings;
        settings.instantiate();
        return settings;
    }

    #ifdef GDEXTENSION
    Ref<FmodPluginsSettings> settings = ResourceLoader::get_singleton()->load(resource_path);
    #else
    Ref<FmodPluginsSettings> settings = ResourceLoader::load(resource_path);
    #endif

    return settings;
}

void FmodPluginsSettings::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_plugins_base_path", "base_path"), &FmodPluginsSettings::set_plugins_base_path);
    ClassDB::bind_method(D_METHOD("get_fmod_plugins_base_path"), &FmodPluginsSettings::get_plugins_base_path);

    ClassDB::bind_method(D_METHOD("set_dynamic_plugin_list", "dynamic_plugin_list"), &FmodPluginsSettings::set_dynamic_plugin_list);
    ClassDB::bind_method(D_METHOD("get_dynamic_plugin_list"), &FmodPluginsSettings::get_dynamic_plugin_list);

    ClassDB::bind_method(D_METHOD("set_static_plugins_methods", "static_plugins_methods"), &FmodPluginsSettings::set_static_plugins_methods);
    ClassDB::bind_method(D_METHOD("get_static_plugins_methods"), &FmodPluginsSettings::get_static_plugins_methods);

    ADD_PROPERTY(
            PropertyInfo(
                    Variant::STRING,
                    "plugins_base_path",
                    PROPERTY_HINT_DIR,
                    "",
                    PROPERTY_USAGE_DEFAULT
            ),
            "set_plugins_base_path",
            "get_fmod_plugins_base_path"
    );

    ADD_PROPERTY(
            PropertyInfo(
                    Variant::PACKED_STRING_ARRAY,
                    "dynamic_plugin_list",
                    PROPERTY_HINT_NONE,
                    "",
                    PROPERTY_USAGE_DEFAULT
            ),
            "set_dynamic_plugin_list",
            "get_dynamic_plugin_list"
    );

    ADD_PROPERTY(
            PropertyInfo(
                    Variant::ARRAY,
                    "static_plugins_methods",
                    PROPERTY_HINT_ARRAY_TYPE,
                    "FmodStaticPluginMethod",
                    PROPERTY_USAGE_DEFAULT
            ),
            "set_static_plugins_methods",
            "get_static_plugins_methods"
    );
}

void FmodPluginsSettings::set_static_plugins_methods(const TypedArray<FmodStaticPluginMethod>& p_static_plugins_settings) {
    _static_plugins_methods = p_static_plugins_settings;
}

TypedArray<FmodStaticPluginMethod> FmodPluginsSettings::get_static_plugins_methods() const {
    return _static_plugins_methods;
}

void FmodStaticPluginMethod::set_type(FmodStaticPluginMethod::Type p_type) {
    _type = p_type;
}

FmodStaticPluginMethod::Type FmodStaticPluginMethod::get_type() const {
    return _type;
}

void FmodStaticPluginMethod::set_function_name(const String& p_function_name) {
    _function_name = p_function_name;
}

const String& FmodStaticPluginMethod::get_function_name() const {
    return _function_name;
}

void FmodStaticPluginMethod::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_type", "type"), &FmodStaticPluginMethod::set_type);
    ClassDB::bind_method(D_METHOD("get_type"), &FmodStaticPluginMethod::get_type);

    ClassDB::bind_method(D_METHOD("set_function_name", "function_name"), &FmodStaticPluginMethod::set_function_name);
    ClassDB::bind_method(D_METHOD("get_function_name"), &FmodStaticPluginMethod::get_function_name);

    ADD_PROPERTY(
            PropertyInfo(
                    Variant::INT,
                    "type",
                    PROPERTY_HINT_ENUM,
                    "CODEC,DSP,OUTPUT",
                    PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_CLASS_IS_ENUM,
                    "FmodStaticPluginMethod.Type"
            ),
            "set_type",
            "get_type"
    );

    ADD_PROPERTY(
            PropertyInfo(
                    Variant::STRING,
                    "function_name",
                    PROPERTY_HINT_NONE,
                    "",
                    PROPERTY_USAGE_DEFAULT
            ),
            "set_function_name",
            "get_function_name"
    );

    BIND_ENUM_CONSTANT(CODEC);
    BIND_ENUM_CONSTANT(DSP);
    BIND_ENUM_CONSTANT(OUTPUT);
}