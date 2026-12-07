#ifndef GODOTFMOD_FMOD_SOUND_H
#define GODOTFMOD_FMOD_SOUND_H

#include "core/fmod_file.h"
#include "fmod.hpp"

#ifdef GDEXTENSION
#include "variant/vector2.hpp"
#include "variant/vector3.hpp"
#include "classes/ref.hpp"
#include "classes/ref_counted.hpp"
#else
#include "core/object/ref_counted.h"
#include "core/math/vector2.h"
#include "core/math/vector3.h"
#include "core/object/class_db.h"
#include "core/variant/binder_common.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    class FmodSound : public RefCounted {
        GDCLASS(FmodSound, RefCounted);

        FMOD::Channel* _wrapped = nullptr;
        Ref<FmodFile> file;

        FMOD_3D_ATTRIBUTES get_attributes() const;
        void set_attributes(FMOD_3D_ATTRIBUTES& attributes) const;

    public:
        inline static Ref<FmodSound> create_ref(FMOD::Channel* wrapped, const Ref<FmodFile>& file) {
            Ref<FmodSound> ref;
            if (wrapped) {
                ref.instantiate();
                ref->_wrapped = wrapped;
                ref->file = file;
                wrapped->setUserData(ref.ptr());
            }
            return ref;
        }

        void set_paused(bool paused) const;
        void stop() const;
        bool is_playing() const;
        void set_volume(float volume) const;
        float get_volume() const;
        float get_pitch() const;
        void set_pitch(float pitch);

        void set_position_3d(const Vector3& position) const;
        Vector3 get_position_3d() const;
        void set_velocity_3d(const Vector3& velocity) const;
        Vector3 get_velocity_3d() const;
        void set_position_2d(const Vector2& position) const;
        Vector2 get_position_2d() const;
        void set_velocity_2d(const Vector2& velocity) const;
        Vector2 get_velocity_2d() const;

        bool is_valid() const;
        void play() const;
        void release() const;

    protected:
        static void _bind_methods();
    };

#ifdef GDEXTENSION
} // namespace godot
#endif

#endif// GODOTFMOD_FMOD_SOUND_H
