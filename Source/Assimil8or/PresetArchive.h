#pragma once

#include <JuceHeader.h>

// a preset archive is a zip file holding a preset's settings (a .yml file) and the samples it uses
namespace PresetArchive
{
    // writes presetPropertiesVT, as '<archive name>.yml', and sampleFiles into archiveFile
    void exportArchive (juce::File archiveFile, juce::ValueTree presetPropertiesVT, const std::set<juce::File>& sampleFiles);

    // reads the entries of archiveFile in order. a .yml entry is parsed, and the preset is handed to onPreset. every other
    // entry is extracted into sampleFolder, replacing an existing file only when overwriteExistingFiles is set
    void importArchive (juce::File archiveFile, juce::File sampleFolder, bool overwriteExistingFiles, std::function<void (juce::ValueTree presetPropertiesVT)> onPreset);
}
