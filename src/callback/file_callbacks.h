#ifndef GODOTFMOD_FILE_CALLBACKS_H
#define GODOTFMOD_FILE_CALLBACKS_H

#include <fmod_common.h>

#ifdef GDEXTENSION
#include <classes/file_access.hpp>
#include <classes/ref.hpp>
#else
#include "core/io/file_access.h"
#include "core/object/ref_counted.h"
#endif

// FMOD reads files through Godot's FileAccess, so banks load from res:// and from exported packs alike. Opening and
// closing are shared; reading is synchronous on the web (file_callbacks_sync) and asynchronous elsewhere
// (file_callbacks_async).
namespace Callbacks {
    struct GodotFileHandle {
        #ifdef GDEXTENSION
        godot::Ref<godot::FileAccess> file;
        #else
        Ref<FileAccess> file;
        #endif
    };

    FMOD_RESULT F_CALL godotFileOpen(const char* name, unsigned int* filesize, void** handle, void* userdata);
    FMOD_RESULT F_CALL godotFileClose(void* handle, void* userdata);
}// namespace Callbacks

#endif// GODOTFMOD_FILE_CALLBACKS_H
