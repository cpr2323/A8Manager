#include "FileTypeHelpers.h"

namespace FileTypeHelpers
{
    juce::String getPresetFileName (int presetIndex)
    {
        jassert (presetIndex > 0 && presetIndex <= kMaxPresets);
        const auto rawPresetIndexString { juce::String (presetIndex) };
        const auto presetIndexString { juce::String ("000").substring (0, 3 - rawPresetIndexString.length ()) + rawPresetIndexString };
        return kPresetFileNamePrefix + presetIndexString;
    }

    int getPresetNumberFromName (juce::File file)
    {
        if (! isPresetFile (file))
            return kBadPresetNumber;
        return file.getFileNameWithoutExtension ().substring (kPresetFileNumberOffset).getIntValue ();
    }

    bool isFolderPrefsFile (juce::File file)
    {
        return file.getFileName ().toLowerCase () == kFolderPrefsFileName;
    }
    bool isLastFolderFile (juce::File file)
    {
        return file.getFileName ().toLowerCase () == kLastFolderFileName;
    }

    bool isLastPresetFile (juce::File file)
    {
        return file.getFileName ().toLowerCase () == kLastPresetFileName;
    }

    bool isPreferencesFile (juce::File file)
    {
        return file.getFileName ().toLowerCase () == kPreferencesFileName;
    }

    bool isSoftwareFile (juce::File file)
    {
        return file.getFileName ().toLowerCase () == kSoftwareFileName;
    }

    bool isFirmwareExtensionFile (juce::File file)
    {
        return file.getFileExtension ().toLowerCase () == kFirmwareExtensionFileExtension &&
               file.getFileNameWithoutExtension ().toLowerCase ().startsWith (kFirmwareExtensionFileNamePrefix);
    }

    bool isSystemFile (juce::File file)
    {
        return isFolderPrefsFile (file) || isLastFolderFile (file) || isLastPresetFile (file) || isMidiSetupFile (file);
    }

    bool isPresetFile (juce::File file)
    {
        return file.getFileExtension ().toLowerCase () == kYmlFileExtension &&
               file.getFileNameWithoutExtension ().length () == kPresetFileNameLen &&
               file.getFileNameWithoutExtension ().toLowerCase ().startsWith (kPresetFileNamePrefix) &&
               file.getFileNameWithoutExtension ().substring (kPresetFileNumberOffset).containsOnly ("0123456789");
    }

    bool isAudioFile (juce::File file)
    {
        return file.getFileExtension ().toLowerCase () == kWaveFileExtension;
    }

    bool isMidiSetupFile (juce::File file)
    {
        return file.getFileExtension ().toLowerCase () == kYmlFileExtension &&
               file.getFileNameWithoutExtension ().length () == kMidiSetupFileNameLen &&
               file.getFileNameWithoutExtension ().toLowerCase ().startsWith (kMidiSetupFileNamePrefix) &&
               file.getFileNameWithoutExtension ().substring (kMidiSetupNumberOffset, kMidiSetupNumberOffset + 1).containsOnly ("123456789");
    }
}
