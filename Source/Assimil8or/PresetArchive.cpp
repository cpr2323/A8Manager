#include "PresetArchive.h"
#include "Assimil8orPreset.h"

namespace PresetArchive
{
    bool exportArchive (juce::File archiveFile, juce::ValueTree presetPropertiesVT, const std::set<juce::File>& sampleFiles)
    {
        // create temp folder to hold temp preset file
        auto tempFolder { archiveFile.getParentDirectory ().getChildFile ("temp_" + juce::String::toHexString (juce::Random::getSystemRandom ().nextInt ())) };
        tempFolder.createDirectory ();

        // write out temp preset file
        Assimil8orPreset assimil8orPreset;
        auto presetFile { tempFolder.getChildFile (archiveFile.getFileNameWithoutExtension () + (".yml")) };
        assimil8orPreset.write (presetFile, presetPropertiesVT);

        juce::ZipFile::Builder exportContainerBuilder;
        // add preset file to zip file
        exportContainerBuilder.addFile (presetFile, 9);
        // add samples to zip file
        for (auto& sampleFile : sampleFiles)
            exportContainerBuilder.addFile (sampleFile, 9);

        // write out zip file. a file's output stream appends to it, so the archive is written to a temporary file, which
        // then replaces archiveFile
        juce::TemporaryFile temporaryArchive (archiveFile);
        auto written { false };
        {
            auto outputStream { temporaryArchive.getFile ().createOutputStream () };
            written = outputStream != nullptr && exportContainerBuilder.writeToStream (*outputStream, nullptr);
        }
        written = written && temporaryArchive.overwriteTargetFileWithTemporary ();
        // clean up temp folder
        tempFolder.deleteRecursively ();
        return written;
    }

    juce::String importArchive (juce::File archiveFile, juce::File sampleFolder, std::function<void (juce::ValueTree presetPropertiesVT)> onPreset)
    {
        // a sample already in the folder may be used by other presets, so it is never replaced
        if (const auto importCheck { checkImport (archiveFile, sampleFolder) }; ! importCheck.samplesThatDiffer.isEmpty ())
            return "Nothing was imported. These files are already in '" + sampleFolder.getFileName () + "', with other contents than the archive's: " +
                   importCheck.samplesThatDiffer.joinIntoString (", ") + ". Rename them, or the archive's, first";

        juce::ZipFile importContainerReader (archiveFile);

        for (auto curEntryIndex { 0 }; curEntryIndex < importContainerReader.getNumEntries (); ++curEntryIndex)
        {
            auto entry { importContainerReader.getEntry (curEntryIndex) };
            if (entry->filename.endsWithIgnoreCase (".yml"))
            {
                auto tempFolder { sampleFolder.getChildFile ("temp_" + juce::String::toHexString (juce::Random::getSystemRandom ().nextInt ())) };
                tempFolder.createDirectory ();

                // extract the preset file into the temp folder and read it
                importContainerReader.uncompressEntry (curEntryIndex, tempFolder, true);
                auto tempPresetFile { tempFolder.getChildFile (entry->filename) };
                juce::StringArray fileContents;
                tempPresetFile.readLines (fileContents);
                // TODO - check for import errors and handle accordingly
                Assimil8orPreset assimil8orPreset;
                assimil8orPreset.parse (fileContents);
                onPreset (assimil8orPreset.getPresetVT ());

                tempFolder.deleteRecursively ();
            }
            else
            {
                // extract this file into the sample folder
                importContainerReader.uncompressEntry (curEntryIndex, sampleFolder, false);
            }
        }
        return {};
    }

    ImportCheck checkImport (juce::File archiveFile, juce::File sampleFolder)
    {
        ImportCheck importCheck;
        juce::ZipFile archive (archiveFile);
        for (auto entryIndex { 0 }; entryIndex < archive.getNumEntries (); ++entryIndex)
        {
            const auto entryName { archive.getEntry (entryIndex)->filename };
            if (entryName.endsWithIgnoreCase (".yml"))
            {
                ++importCheck.numPresets;
                continue;
            }
            if (entryName.containsAnyOf ("/\\") || entryName.contains ("..") || entryName.isEmpty ())
            {
                importCheck.entriesNotFileNames.add (entryName);
                continue;
            }
            const auto destinationFile { sampleFolder.getChildFile (entryName) };
            if (! destinationFile.exists ())
            {
                importCheck.samplesToExtract.add (entryName);
                continue;
            }
            std::unique_ptr<juce::InputStream> entryStream { archive.createStreamForEntry (entryIndex) };
            juce::FileInputStream existingStream (destinationFile);
            juce::MemoryBlock entryData;
            juce::MemoryBlock existingData;
            if (entryStream != nullptr)
                entryStream->readIntoMemoryBlock (entryData);
            if (existingStream.openedOk ())
                existingStream.readIntoMemoryBlock (existingData);
            if (entryStream == nullptr || entryData != existingData)
                importCheck.samplesThatDiffer.add (entryName);
            else
                importCheck.samplesAlreadyThere.add (entryName);
        }
        return importCheck;
    }
}
