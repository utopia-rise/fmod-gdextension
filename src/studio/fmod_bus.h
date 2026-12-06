#ifndef GODOTFMOD_FMOD_BUS_H
#define GODOTFMOD_FMOD_BUS_H

#include "fmod_event.h"
#include "fmod_studio.hpp"
#include "helpers/common.h"

#ifdef GDEXTENSION
#include "classes/ref_counted.hpp"
#else
#include "core/object/ref_counted.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif
    class FmodBus : public RefCounted {
        FMODCLASSWITHPATH(FmodBus, RefCounted, FMOD::Studio::Bus);

    public:
        FmodBus() = default;
        ~FmodBus() override = default;

        bool get_mute() const;
        bool get_paused() const;
        float get_volume() const;
        void set_mute(bool mute) const;
        void set_paused(bool paused) const;
        void set_volume(float volume) const;
        void stop_all_events(FmodEvent::StudioStopMode stop_mode);

        protected:
            static void _bind_methods();
    };

#ifdef GDEXTENSION
}// namespace godot
#endif

#endif// GODOTFMOD_FMOD_BUS_H
