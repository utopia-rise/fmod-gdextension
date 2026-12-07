#ifndef GODOTFMOD_FMOD_LISTENER_3D_H
#define GODOTFMOD_FMOD_LISTENER_3D_H

#include "fmod_listener.h"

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

    class FmodListener3D : public FmodListener<FmodListener3D, Node3D> {
        GDCLASS(FmodListener3D, Node3D)

    public:
        #ifdef GDEXTENSION
        virtual void _ready() override;
        virtual void _exit_tree() override;
        #endif

    protected:
        #ifndef GDEXTENSION
        void _notification(int p_what);
        #endif
        static void _bind_methods();
    };

#ifdef GDEXTENSION
} // namespace godot
#endif

#endif// GODOTFMOD_FMOD_LISTENER_3D_H
