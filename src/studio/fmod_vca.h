#ifndef GODOTFMOD_FMOD_VCA_H
#define GODOTFMOD_FMOD_VCA_H

#include "fmod_studio.hpp"
#include "helpers/common.h"

#ifdef GDEXTENSION
#include "classes/ref_counted.hpp"
#else
#include "core/object/class_db.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    class FmodVCA  : public RefCounted {
        FMODCLASSWITHPATH(FmodVCA, RefCounted, FMOD::Studio::VCA);

    public:
        FmodVCA() = default;
        ~FmodVCA() override = default;

        float get_volume();
        void set_volume(float volume);

        protected:
            static void _bind_methods();
    };

#ifdef GDEXTENSION
}// namespace godot
#endif

#endif// GODOTFMOD_FMOD_VCA_H
