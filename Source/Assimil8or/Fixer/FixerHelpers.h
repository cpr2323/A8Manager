#pragma once

#include <JuceHeader.h>

namespace FixerHelpers
{
    // the name the validator's 'rename' fix gives a file whose name is too long, or has characters the Assimil8or does
    // not accept: those characters are removed, then lower case vowels, then the name is shortened, and a number added
    // if another file already has the name. maxNameLength includes the extension. the file is not renamed
    juce::File getAutoRenamedFile (juce::File fileToRename, int maxNameLength);
}
