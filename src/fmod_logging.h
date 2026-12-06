#ifndef GODOTFMOD_FMOD_LOGGING_H
#define GODOTFMOD_FMOD_LOGGING_H

#include "fmod_common.h"

#include <resources/fmod_settings.h>

#include <sstream>

#ifdef GDEXTENSION
#include <variant/string.hpp>
#else
#include "core/string/ustring.h"
#endif

#ifdef GDEXTENSION
namespace godot {
#endif

    // Log level enumeration
    enum FMODLogLevel {
        LOG_INFO,
        LOG_WARNING,
        LOG_ERROR,
        LOG_VERBOSE// Added for verbose logging
    };

    void logging_init(const Ref<FmodSettings>& p_settings);

    // Core logging function
    void log_fmod_message(FMODLogLevel level, const String& message);

    // FMOD debug callback function
    extern "C" {
    FMOD_RESULT fmod_debug_callback(FMOD_DEBUG_FLAGS flags, const char* file, int line, const char* func, const char* message);
    }

#ifdef GDEXTENSION
}// namespace godot
#endif

#endif
