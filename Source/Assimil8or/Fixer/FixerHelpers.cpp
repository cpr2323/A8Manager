#include "FixerHelpers.h"
#include "../Assimil8orPreset.h"
#include "../FileTypeHelpers.h"
#include "../Preset/PresetProperties.h"

const auto kValidFileSystemCharacters { juce::String (" !#$%&'()+,-.0123456789;=@ABCDEFGHIJKLMNOPQRSTUVWXYZ[]_`{}~abcdefghijklmnopqrstuvwxyz") };

namespace FixerHelpers
{
    juce::Array<juce::File> findPresetFiles (juce::File folder)
    {
        juce::Array<juce::File> presetFiles;
        for (const auto& entry : juce::RangedDirectoryIterator (folder, false, "*", juce::File::findFiles))
            if (FileTypeHelpers::isPresetFile (entry.getFile ()))
                presetFiles.add (entry.getFile ());

        std::sort (presetFiles.begin (), presetFiles.end (), [] (const juce::File& first, const juce::File& second)
        {
            const auto firstNumber { FileTypeHelpers::getPresetNumberFromName (first) };
            const auto secondNumber { FileTypeHelpers::getPresetNumberFromName (second) };
            if (firstNumber != secondNumber)
                return firstNumber < secondNumber;
            return first.getFileName () < second.getFileName ();
        });
        return presetFiles;
    }

    std::vector<SampleReference> findSampleReferences (juce::File folder, const juce::String& sampleName)
    {
        std::vector<SampleReference> references;
        for (const auto& presetFile : findPresetFiles (folder))
        {
            juce::StringArray fileContents;
            presetFile.readLines (fileContents);
            Assimil8orPreset assimil8orPreset;
            assimil8orPreset.parse (fileContents);

            SampleReference reference;
            reference.presetFile = presetFile;
            reference.presetVT = assimil8orPreset.getPresetVT ().createCopy ();
            reference.hasParseErrors = assimil8orPreset.getParseErrorsVT ().getNumChildren () > 0;
            PresetProperties presetProperties (reference.presetVT, PresetProperties::WrapperType::client, PresetProperties::EnableCallbacks::no);
            presetProperties.forEachChannel ([&reference, &sampleName] (juce::ValueTree channelVT, int channelIndex)
            {
                ChannelProperties channelProperties (channelVT, ChannelProperties::WrapperType::client, ChannelProperties::EnableCallbacks::no);
                channelProperties.forEachZone ([&reference, &sampleName, channelIndex] (juce::ValueTree zoneVT, int zoneIndex)
                {
                    if (ZoneProperties (zoneVT, ZoneProperties::WrapperType::client, ZoneProperties::EnableCallbacks::no).getSample () == sampleName)
                        reference.zones.emplace_back (channelIndex, zoneIndex);
                    return true;
                });
                return true;
            });
            if (! reference.zones.empty ())
                references.push_back (reference);
        }
        return references;
    }

    juce::String renameSample (juce::File sampleFile, juce::File newFile)
    {
        // check the presets can be saved before anything is renamed
        const auto references { findSampleReferences (sampleFile.getParentDirectory (), sampleFile.getFileName ()) };
        for (const auto& reference : references)
            if (reference.hasParseErrors)
                return "'" + reference.presetFile.getFileName () + "' uses '" + sampleFile.getFileName () + "', but has lines that could not be read, which saving it would lose";

        if (! sampleFile.moveFileTo (newFile))
            return "Unable to rename '" + sampleFile.getFileName () + "' to '" + newFile.getFileName () + "'";

        for (const auto& reference : references)
        {
            PresetProperties presetProperties (reference.presetVT, PresetProperties::WrapperType::client, PresetProperties::EnableCallbacks::no);
            for (const auto& [channelIndex, zoneIndex] : reference.zones)
            {
                ChannelProperties channelProperties (presetProperties.getChannelVT (channelIndex), ChannelProperties::WrapperType::client, ChannelProperties::EnableCallbacks::no);
                ZoneProperties (channelProperties.getZoneVT (zoneIndex), ZoneProperties::WrapperType::client, ZoneProperties::EnableCallbacks::no).setSample (newFile.getFileName (), false);
            }
            Assimil8orPreset assimil8orPreset;
            assimil8orPreset.write (reference.presetFile, reference.presetVT);
        }
        return {};
    }

    juce::String autoRename (juce::File fileToRename)
    {
        const auto kMaxFileNameLength { 47 };
        const auto kMaxFolderNameLength { 31 };
        if (! fileToRename.isDirectory ())
            return renameSample (fileToRename, getAutoRenamedFile (fileToRename, kMaxFileNameLength));

        const auto newFolder { getAutoRenamedFile (fileToRename, kMaxFolderNameLength) };
        if (! fileToRename.moveFileTo (newFolder))
            return "Unable to rename '" + fileToRename.getFileName () + "' to '" + newFolder.getFileName () + "'";
        return {};
    }

    juce::StringArray autoRename (std::vector<juce::File> filesToRename)
    {
        std::stable_sort (filesToRename.begin (), filesToRename.end (), isRenamedBefore);
        juce::StringArray errors;
        for (const auto& file : filesToRename)
            if (const auto error { autoRename (file) }; error.isNotEmpty ())
                errors.add (error);
        return errors;
    }

    bool isRenamedBefore (const juce::File& first, const juce::File& second)
    {
        if (first.isDirectory () != second.isDirectory ())
            return ! first.isDirectory ();
        return first.getFullPathName ().length () > second.getFullPathName ().length ();
    }

    juce::File getAutoRenamedFile (juce::File fileToRename, int maxNameLength)
    {
        auto getNewFile = [&fileToRename] (juce::String newName)
        {
            return fileToRename.getParentDirectory ().getChildFile (newName).withFileExtension (fileToRename.getFileExtension ());
        };
        const auto kMaxFileNameLength { maxNameLength };
        const auto kMaxFileNameWithoutExtension { kMaxFileNameLength - 4 };

        // remove illegal characters
        auto fileName { fileToRename.getFileNameWithoutExtension ().retainCharacters (kValidFileSystemCharacters) };

        // if name is still too long, try the 'remove vowels' algorithm
        if (fileName.length () > kMaxFileNameWithoutExtension)
        {
            auto removeVowels = [] (juce::String longString)
            {
                const auto lowerCaseVowels { juce::String ("aeiou") };
                const auto capitolLetter { juce::String ("ABCDEFGHIJKLMNOPQRSTUVWXYZ") };
                juce::String shortString { longString.substring (0,1) };
                for (auto stringIndex { 1 }; stringIndex < longString.length () - 2; ++stringIndex)
                {
                    if (lowerCaseVowels.containsChar (longString [stringIndex]) && ! capitolLetter.containsChar (longString [stringIndex - 1]))
                        continue;
                    shortString += longString [stringIndex];
                }
                shortString += longString.substring (longString.length () - 1, 1);
                return shortString;
            };
            if (const auto noVowelsFileName { removeVowels (fileName) }; noVowelsFileName.length () != 0)
                fileName = noVowelsFileName;
        }

        // if name is still too long truncate to max length
        if (fileName.length () > kMaxFileNameWithoutExtension)
            fileName = fileName.substring (0, kMaxFileNameWithoutExtension);

        // if name is still too long, or new file name already exists, truncate to max length and start appending an integer value to the name
        auto suffixValue { 1 };
        if (fileName.length () > kMaxFileNameWithoutExtension || getNewFile (fileName).exists ())
        {
            const auto prefix { fileName.substring (0, kMaxFileNameWithoutExtension) };
            while (getNewFile (fileName).exists ())
            {
                const auto suffixString { juce::String (suffixValue) };
                const auto trimAmount { juce::jmax (0, prefix.length () + suffixString.length () - kMaxFileNameWithoutExtension) };
                fileName = prefix.substring (0, prefix.length () - trimAmount) + suffixString;
                ++suffixValue;
            }
        }

        jassert (fileName != fileToRename.getFileNameWithoutExtension ());
        return getNewFile (fileName);
    }
}
