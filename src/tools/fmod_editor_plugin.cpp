#ifdef TOOLS_ENABLED

#include "fmod_editor_plugin.h"

#include "resources/fmod_plugins_settings.h"

#include <constants.h>
#include <resources/fmod_settings.h>

#ifdef GDEXTENSION
#include <classes/project_settings.hpp>
#include <core/object.hpp>
#include <variant/typed_array.hpp>

using namespace godot;
#else
#include "core/config/project_settings.h"
#include "core/object/object.h"
#include "core/variant/typed_array.h"
#include "core/object/callable_mp.h"
#endif

static String get_setting_path(const char* p_option) {
    return vformat("%s/%s", FMOD_SETTINGS_BASE_PATH, p_option);
}

static bool move_old_setting(const char* p_old_option, const char* p_option) {
    ProjectSettings* project_settings = ProjectSettings::get_singleton();
    if (!project_settings->has_setting(get_setting_path(p_old_option))) { return false; }
    project_settings->set_setting(
        get_setting_path(p_option),
        project_settings->get_setting(get_setting_path(p_old_option))
    );
    project_settings->set_setting(get_setting_path(p_old_option), Variant());
    return true;
}

static bool remove_old_setting(const char* p_old_option) {
    ProjectSettings* project_settings = ProjectSettings::get_singleton();
    if (!project_settings->has_setting(get_setting_path(p_old_option))) { return false; }
    project_settings->set_setting(get_setting_path(p_old_option), Variant());
    return true;
}

void FmodEditorPlugin::_ready() {
    ProjectSettings* project_settings = ProjectSettings::get_singleton();
    Ref<FmodSettings> defaults;
    defaults.instantiate();

    bool moved = false;
    for (const FmodProjectSetting& setting : FmodSettings::PROJECT_SETTINGS) {
        if (setting.old_path) { moved |= move_old_setting(setting.old_path, setting.path); }
    }
    moved |= move_old_setting("Plugins/path_to_plugin_configuration", FmodPluginsSettings::RESOURCE_OPTION);
    moved |= remove_old_setting("3D Settings/distance_factor");
    moved |= remove_old_setting("Spatialization/distance_factor");
    if (moved) { project_settings->save(); }

    String auto_initialize = get_setting_path(FMOD_SETTING_AUTO_INITIALIZE);
    add_setting(auto_initialize, DEFAULT_AUTO_INITIALIZE, Variant::BOOL);
    // Project Settings lists settings in creation order, which differs between new projects and projects that saved
    // some.
    int order = project_settings->get_order(auto_initialize);
    Dictionary properties;

    #ifdef GDEXTENSION
    TypedArray<Dictionary> property_list = defaults->get_property_list();

    for (int i = 0; i < property_list.size(); ++i) {
        Dictionary property = property_list[i];
        properties[property["name"]] = property;
    }
    #else
    List<PropertyInfo> property_list;
    defaults->get_property_list(&property_list);

    for (const PropertyInfo &E : property_list) {
        Dictionary property;
        property["name"] = E.name;
        property["type"] = E.type;
        property["hint"] = E.hint;
        property["hint_string"] = E.hint_string;
        properties[E.name] = property;
    }
    #endif

    for (const FmodProjectSetting& setting : FmodSettings::PROJECT_SETTINGS) {
        String path = get_setting_path(setting.path);
        Dictionary property = properties[setting.property];
        add_setting(
            path,
            defaults->get(setting.property),
            static_cast<Variant::Type>(static_cast<int>(property["type"])),
            static_cast<PropertyHint>(static_cast<int>(property["hint"])),
            property["hint_string"],
            setting.basic
        );
        project_settings->set_order(path, ++order);
    }
    String plugins = get_setting_path(FmodPluginsSettings::RESOURCE_OPTION);
    add_setting(plugins, FmodPluginsSettings::DEFAULT_RESOURCE_OPTION, Variant::STRING, PROPERTY_HINT_FILE);
    project_settings->set_order(plugins, ++order);

    update_godot_bus_settings_visibility();
    project_settings->connect(
        "settings_changed",
        callable_mp(this, &FmodEditorPlugin::update_godot_bus_settings_visibility)
    );
}

void FmodEditorPlugin::update_godot_bus_settings_visibility() {
    ProjectSettings* project_settings = ProjectSettings::get_singleton();
    int output_routing =
        project_settings->get_setting(get_setting_path(FmodSettings::OUTPUT_ROUTING_OPTION), FmodSettings::DEVICE);
    bool hidden = output_routing != FmodSettings::GODOT_BUS;
    if (hidden == godot_bus_settings_hidden) { return; }
    godot_bus_settings_hidden = hidden;

    for (const char* option :
         {FmodSettings::GODOT_AUDIO_BUS_OPTION,
          FmodSettings::GODOT_BUS_MIXING_OPTION,
          FmodSettings::SYNC_TO_GODOT_MIX_RATE_OPTION}) {
        project_settings->set_as_internal(get_setting_path(option), hidden);
    }

    // The Project Settings dialog rereads which settings it shows only when it rebuilds its sections.
    TypedArray<Node> inspectors =
        get_node_or_null(NodePath("/root"))->find_children("*", "SectionedInspector", true, false);
    for (int i = 0; i < inspectors.size(); ++i) {
        Object::cast_to<Node>(inspectors[i])->call("update_category_list");
    }
}

void FmodEditorPlugin::add_setting(
    const String& p_name,
    const Variant& p_default_value,
    Variant::Type p_type,
    PropertyHint p_hint,
    const String& p_hint_string,
    bool p_basic
) {
    if (!ProjectSettings::get_singleton()->has_setting(p_name))
    {
        ProjectSettings::get_singleton()->set_setting(p_name, p_default_value);
    }

    #ifdef GDEXTENSION
    Dictionary setting;
    setting["name"] = p_name;
    setting["type"] = p_type;
    setting["hint"] = p_hint;
    setting["hint_string"] = p_hint_string;

    ProjectSettings::get_singleton()->add_property_info(setting);
    #else
    PropertyInfo pinfo;
    pinfo.name = p_name;
    pinfo.type = p_type;
    pinfo.hint = p_hint;
    pinfo.hint_string = p_hint_string;

    ProjectSettings::get_singleton()->set_custom_property_info(pinfo);
    #endif

    ProjectSettings::get_singleton()->set_as_basic(p_name, p_basic);
    ProjectSettings::get_singleton()->set_initial_value(p_name, p_default_value);
}

void FmodEditorPlugin::_bind_methods() {}

#endif
