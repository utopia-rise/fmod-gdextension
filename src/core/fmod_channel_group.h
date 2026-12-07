#ifndef GODOTFMOD_FMOD_CHANNEL_GROUP_H
#define GODOTFMOD_FMOD_CHANNEL_GROUP_H

#include "fmod.hpp"

#ifdef GDEXTENSION
#include "classes/ref.hpp"
#include "classes/ref_counted.hpp"
#else
#include "core/object/ref_counted.h"
#include "core/object/class_db.h"
#include "core/variant/binder_common.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    class FmodChannelGroup : public RefCounted {
        GDCLASS(FmodChannelGroup, RefCounted);

        FMOD::ChannelGroup* _wrapped = nullptr;

    public:
        inline static Ref<FmodChannelGroup> create_ref(FMOD::ChannelGroup* wrapped) {
            Ref<FmodChannelGroup> ref;
            if (wrapped) {
                ref.instantiate();
                ref->_wrapped = wrapped;
                wrapped->setUserData(ref.ptr());
            }
            return ref;
        }

        uint64_t get_dsp_clock() const;
        uint64_t get_parent_dsp_clock() const;

    protected:
        static void _bind_methods();
    };

#ifdef GDEXTENSION
} // namespace godot
#endif

#endif// GODOTFMOD_FMOD_CHANNEL_GROUP_H
