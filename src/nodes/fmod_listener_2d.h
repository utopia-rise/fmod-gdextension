#ifndef GODOTFMOD_FMOD_LISTENER_2D_H
#define GODOTFMOD_FMOD_LISTENER_2D_H

#include "fmod_listener.h"

#ifdef GDEXTENSION
#include "classes/node.hpp"
#include "classes/node2d.hpp"
#else
#include "scene/main/node.h"
#include "scene/2d/node_2d.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    class FmodListener2D : public FmodListener<FmodListener2D, Node2D> {
        GDCLASS(FmodListener2D, Node2D)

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

#endif// GODOTFMOD_FMOD_LISTENER_2D_H
