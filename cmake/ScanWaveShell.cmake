# JUCE 8.0.18 keeps VST3 hosting in juce_audio_processors_headless.
get_target_property(fga_juce_modules juce::juce_audio_processors_headless INTERFACE_JUCE_MODULE_PATH)
set(fga_vst3_dir "${fga_juce_modules}/juce_audio_processors_headless/format_types")

function(fga_patch_juce path old new what)
    file(READ "${path}" text)
    string(FIND "${text}" "${new}" applied)
    if(applied EQUAL -1)
        string(FIND "${text}" "${old}" found)
        if(found EQUAL -1)
            message(FATAL_ERROR "Review the JUCE ${what} adaptation for this JUCE version")
        endif()
        string(REPLACE "${old}" "${new}" text "${text}")
        file(WRITE "${path}" "${text}")
    endif()
endfunction()

# JUCE trusts moduleinfo.json before opening a factory. WaveShell's manifest can
# describe only the wrapper: enumerate its actual factory instead.
fga_patch_juce("${fga_vst3_dir}/juce_VST3PluginFormatHeadless.cpp"
    "if (const auto fast = DescriptionLister::findDescriptionsFast (File (fileOrIdentifier)); ! fast.empty())"
    "if (const auto fast = File (fileOrIdentifier).getFileName().startsWithIgnoreCase (\"WaveShell\") ? std::vector<PluginDescription>{} : DescriptionLister::findDescriptionsFast (File (fileOrIdentifier)); ! fast.empty())"
    "WaveShell scanner")

# Backport the ordering fix of JUCE upstream commit 3fa28d0a14f1: give the factory
# its host context before the classes are counted or described. 8.0.18 already
# hands the same host object to the component holder.
fga_patch_juce("${fga_vst3_dir}/juce_VST3PluginFormatHeadless.cpp"
    "        for (const auto& d : DescriptionLister::findDescriptionsSlow (*host, *pluginFactory, File (file)))"
    "        if (VSTComSmartPtr<IPluginFactory3> pf3; pf3.loadFrom (pluginFactory.get()))\n            pf3->setHostContext (host->getFUnknown());\n\n        for (const auto& d : DescriptionLister::findDescriptionsSlow (*host, *pluginFactory, File (file)))"
    "VST3 scan host-context")
fga_patch_juce("${fga_vst3_dir}/juce_VST3PluginFormatImpl.h"
    "static VST3ModuleHandle create (const File& pluginFile, const PluginDescription& desc)"
    "static VST3ModuleHandle create (const File& pluginFile, const PluginDescription& desc, VST3HostContextHeadless& hostContext)"
    "VST3 host-context")
fga_patch_juce("${fga_vst3_dir}/juce_VST3PluginFormatImpl.h"
    "        const auto numClasses = factory->countClasses();\n        result.classIndex"
    "        if (VSTComSmartPtr<IPluginFactory3> pf3; pf3.loadFrom (factory.get()))\n            pf3->setHostContext (hostContext.getFUnknown());\n\n        const auto numClasses = factory->countClasses();\n        result.classIndex"
    "VST3 host-context")
fga_patch_juce("${fga_vst3_dir}/juce_VST3PluginFormatImpl.h"
    "    const auto module = VST3ModuleHandle::create (file, description);"
    "    const auto module = VST3ModuleHandle::create (file, description, *host);"
    "VST3 host-context")
