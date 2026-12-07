#include "fmod_listener_2d.h"

#ifdef GDEXTENSION
using namespace godot;

void FmodListener2D::_ready() {
    FmodListener<FmodListener2D, Node2D>::_ready();
}

void FmodListener2D::_exit_tree() {
    FmodListener<FmodListener2D, Node2D>::_exit_tree();
}
#else
void FmodListener2D::_notification(int p_what) {
    FmodListener<FmodListener2D, Node2D>::_notification(p_what);
}
#endif

void FmodListener2D::_bind_methods() {
    FmodListener<FmodListener2D, Node2D>::_bind_methods();
}

