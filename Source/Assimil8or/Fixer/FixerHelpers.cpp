#include "FixerHelpers.h"

const auto kValidFileSystemCharacters { juce::String (" !#$%&'()+,-.0123456789;=@ABCDEFGHIJKLMNOPQRSTUVWXYZ[]_`{}~abcdefghijklmnopqrstuvwxyz") };

namespace FixerHelpers
{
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
