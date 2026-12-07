#ifndef GODOTFMOD_FMOD_EVENT_EMITTER_3D_H
#define GODOTFMOD_FMOD_EVENT_EMITTER_3D_H

#include "fmod_event_emitter.h"

#ifdef GDEXTENSION
#include "classes/node.hpp"
#include "classes/node3d.hpp"
#else
#include "scene/main/node.h"
#include "scene/3d/node_3d.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    class FmodEventEmitter3D : public FmodEventEmitter<FmodEventEmitter3D, Node3D> {
        friend class FmodEventEmitter<FmodEventEmitter3D, Node3D>;
        GDCLASS(FmodEventEmitter3D, Node3D)

    private:
        void set_space_attribute_impl(const Ref<FmodEvent>& p_event) const;
        void free_impl();

    public:
        FmodEventEmitter3D() = default;
        ~FmodEventEmitter3D() override = default;

        void _notification(int p_what);

        #ifdef GDEXTENSION
        virtual void _ready() override;
        virtual  void _process(double delta) override;
        virtual void _exit_tree() override;
        #endif

        static void _bind_methods();
    };

#ifdef GDEXTENSION
} // namespace godot
#endif

#endif// GODOTFMOD_FMOD_EVENT_EMITTER_3D_H