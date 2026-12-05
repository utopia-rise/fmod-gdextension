#ifndef FMOD_REGISTER_TYPES_H
#define FMOD_REGISTER_TYPES_H

#ifdef GDEXTENSION
#include <core/class_db.hpp>

using namespace godot;

#else
#include "core/object/class_db.h"
#endif

void initialize_fmod_module(ModuleInitializationLevel p_level);
void uninitialize_fmod_module(ModuleInitializationLevel p_level);

#endif// ! FMOD_REGISTER_TYPES_H