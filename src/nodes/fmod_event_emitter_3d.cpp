#include <nodes/fmod_event_emitter_3d.h>

#ifdef GDEXTENSION
using namespace godot;
#endif

void FmodEventEmitter3D::set_space_attribute_impl(const Ref<FmodEvent>& p_event) const {
    p_event->set_transform_3d(get_global_transform());
}

void FmodEventEmitter3D::_ready() {
    FmodEventEmitter<FmodEventEmitter3D, Node3D>::_ready();
}

void FmodEventEmitter3D::_process(double delta) {
    FmodEventEmitter<FmodEventEmitter3D, Node3D>::_process(delta);
}

void FmodEventEmitter3D::_notification(int p_what) {
    FmodEventEmitter<FmodEventEmitter3D, Node3D>::_notification(p_what);
}

void FmodEventEmitter3D::_exit_tree() {
    FmodEventEmitter<FmodEventEmitter3D, Node3D>::_exit_tree();
}

void FmodEventEmitter3D::_bind_methods() {
    FmodEventEmitter<FmodEventEmitter3D, Node3D>::_bind_methods();
}

void FmodEventEmitter3D::free_impl() {
    queue_free();
}
