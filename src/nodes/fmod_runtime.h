#ifndef GODOTFMOD_FMOD_RUNTIME_H
#define GODOTFMOD_FMOD_RUNTIME_H

#ifdef GDEXTENSION
#include <classes/node.hpp>
#else
#include "scene/main/node.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    // The node FmodServer adds at the root of the scene tree while FMOD runs: it updates FMOD every frame, before the
    // other nodes, and plays FMOD's output on the Godot audio bus.
    class FmodRuntime : public Node {
        GDCLASS(FmodRuntime, Node)

    public:
        FmodRuntime();

        #ifdef GDEXTENSION
        void _enter_tree() override;
        void _exit_tree() override;
        void _ready() override;
        void _process(double p_delta) override;
        #else
        void _enter_tree();
        void _exit_tree();
        void _ready();
        void _process(double p_delta);
        #endif
        void _notification(int p_what);

    private:
        Variant get_performance_value(const StringName& p_property) const;

    protected:
        static void _bind_methods();
    };

#ifdef GDEXTENSION
} // namespace godot
#endif

#endif // GODOTFMOD_FMOD_RUNTIME_H
