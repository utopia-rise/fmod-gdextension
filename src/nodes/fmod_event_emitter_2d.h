#ifndef FMOD_EVENT_EMITTER_2D_GODOT_FMOD_H
#define FMOD_EVENT_EMITTER_2D_GODOT_FMOD_H

#include "fmod_event_emitter.h"
#include "studio/fmod_event.h"

#ifdef GDEXTENSION
#include <classes/node2d.hpp>
#else
#include "scene/2d/node_2d.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    class FmodEventEmitter2D : public FmodEventEmitter<FmodEventEmitter2D, Node2D>  {
        friend class FmodEventEmitter<FmodEventEmitter2D, Node2D>;
        GDCLASS(FmodEventEmitter2D, Node2D)

    private:
        void set_space_attribute_impl(const Ref<FmodEvent>& p_event) const;
        void free_impl();

    public:
        FmodEventEmitter2D() = default;
        ~FmodEventEmitter2D() override = default;

        void _notification(int p_what);

        #ifdef GDEXTENSION
        virtual void _ready() override;
        virtual void _process(double delta) override;
        virtual void _exit_tree() override;
        #endif

    protected:
        static void _bind_methods();
    };

#ifdef GDEXTENSION
} // namespace godot
#endif

#endif// FMOD_EVENT_EMITTER_2D_GODOT_FMOD_H
