#pragma once

#include <JuceHeader.h>
#include "Preset/PresetProperties.h"
#include <stack>

using Action = std::function<void ()>;
using ActionMap = std::map<juce::String, Action>;

class Assimil8orPreset
{
public:
    Assimil8orPreset ();
    void write (juce::File presetFile);
    void write (juce::File presetFile, juce::ValueTree presetProperties);
    void parse (juce::StringArray presetLines);
    // sets the number in a preset file's first line ("Preset 3 :") to the one in its name (prst012.yml), ie. after the file
    // was renamed, and leaves the rest of the file as it is. false when the file has no preset number in its name, or does
    // not start with a preset line
    static bool renumber (juce::File presetFile);

    juce::ValueTree getPresetVT () { return presetProperties.getValueTree (); }
    juce::ValueTree getParseErrorsVT () { return parseErrorList; }

private:
    PresetProperties presetProperties;
    PresetProperties minPresetProperties;
    PresetProperties maxPresetProperties;

    juce::ValueTree parseErrorList { "ParseErrorList" };
    std::stack<Action> undoActionsStack;
    ActionMap globalActions;
    ActionMap presetActions;
    ActionMap channelActions;
    ActionMap zoneActions;
    ActionMap * curActions { nullptr };
    juce::ValueTree curPresetSection;
    ChannelProperties channelProperties;
    juce::ValueTree curChannelSection;
    ZoneProperties zoneProperties;
    juce::ValueTree curZoneSection;
    juce::String key;
    juce::String value;

    void checkCvInputAndAmountFormat (juce::String theKey, juce::String theValue);
    juce::String getSectionName ();
    void initParser ();
};
