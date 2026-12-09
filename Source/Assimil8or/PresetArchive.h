#pragma once

#include <JuceHeader.h>

// a preset archive is a zip file holding a preset's settings (a .yml file) and the samples it uses
namespace PresetArchive
{
    // writes presetPropertiesVT, as '<archive name>.yml', and sampleFiles into archiveFile, replacing it if it exists.
    // false if the archive could not be written, in which case an existing archiveFile is left as it was
    bool exportArchive (juce::File archiveFile, juce::ValueTree presetPropertiesVT, const std::set<juce::File>& sampleFiles);

    // reads the entries of archiveFile in order. a .yml entry is parsed, and the preset is handed to onPreset. every other
    // entry is extracted into sampleFolder. a file already there is never replaced: when one has other contents than the
    // archive's, nothing is imported. returns an empty string, or why nothing was imported
    juce::String importArchive (juce::File archiveFile, juce::File sampleFolder, std::function<void (juce::ValueTree presetPropertiesVT)> onPreset);

    // what importing archiveFile into sampleFolder would do, found before anything is extracted
    struct ImportCheck
    {
        int numPresets { 0 };
        juce::StringArray samplesToExtract;    // not in sampleFolder yet
        juce::StringArray samplesAlreadyThere; // in sampleFolder, with the same contents
        juce::StringArray samplesThatDiffer;   // in sampleFolder, with other contents
        juce::StringArray entriesNotFileNames; // entries in folders, or with names that are not file names
    };
    ImportCheck checkImport (juce::File archiveFile, juce::File sampleFolder);
}
