def can_build(env, platform):
    return True

def configure(env):
    pass

def get_doc_path():
    return "doc_classes"

def get_doc_classes():
    return [
        "FmodBank",
        "FmodBankLoader",
        "FmodBus",
        "FmodChannelGroup",
        "FmodEditorExportPlugin",
        "FmodEditorPlugin",
        "FmodEvent",
        "FmodEventDescription",
        "FmodEventEmitter2D",
        "FmodEventEmitter3D",
        "FmodFile",
        "FmodListener2D",
        "FmodListener3D",
        "FmodParameterDescription",
        "FmodPerformanceData",
        "FmodPluginsSettings",
        "FmodSound",
        "FmodStaticPluginMethod",
        "FmodVCA"
    ]
