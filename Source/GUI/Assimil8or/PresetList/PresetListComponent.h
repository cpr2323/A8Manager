#pragma once

#include <JuceHeader.h>
#include "../../Theme/UiComponents.h"
#include "../../../AppProperties.h"
#include "../../../Assimil8or/Preset/PresetProperties.h"
#include "oolib/Directory/DirectoryDataProperties.h"
#include "oolib/Directory/DirectoryValueTree.h"
#include "oolib/Core/LambdaThread.h"

const auto kMaxPresets { 199 };
class PresetListComponent : public juce::Component,
                            private juce::ListBoxModel,
                            private juce::Timer
{
public:
    PresetListComponent ();
    ~PresetListComponent () override = default;
    void init (juce::ValueTree rootPropertiesVT);

    // narrow enough that the header still fits its title, tool and count
    int getMinimumWidth () const;

    std::function<void (std::function<void ()>, std::function<void ()>)> overwritePresetOrCancel;

private:
    using PresetInfo = std::tuple<int, bool, juce::String>;
    using PresetInfoList = std::array<PresetInfo, kMaxPresets>;

    AppProperties appProperties;
    DirectoryDataProperties directoryDataProperties;
    // resolved in init (), once DirectoryValueTree has published the types Main registered
    int presetFileTypeId { DirectoryValueTree::unknownTypeId };
    PresetProperties presetProperties;
    PresetProperties unEditedPresetProperties;
    PresetProperties copyBufferPresetProperties;

    PaneHeader paneHeader { "PRESETS" };
    ChromeButton showAllPresets { "ALL" };
    juce::ListBox presetListBox { {}, this };
    ListRowHover rowHover { presetListBox };
    PresetInfoList presetInfoList {};
    int numPresets { kMaxPresets };
    juce::File currentFolder;
    juce::File previousFolder;
    int lastSelectedPresetIndex { -1 };
    std::atomic<bool> requestedShowAllPresets { true };
    LambdaThread checkPresetsThread { "CheckPresetsThread", 100 };

    void copyPreset (int presetNumber);
    void checkPresets (bool showAll);
    void deletePreset (int presetNumber);
    juce::File getPresetFile (int presetNumber);
    void forEachPresetFile (std::function<bool (juce::File presetFile, int index)> presetFileCallback);
    void loadPresetFile (juce::File presetFile, juce::ValueTree vt);
    void loadDefault (int row);
    void loadFirstPreset ();
    void loadPreset (juce::File presetFile);
    void movePresetUp (int row);
    void movePresetDown (int row);
    void requestPresetCheck ();
    void swapPresets (int fromRow, int toRow);
    // the preset being edited moved to presetFile: the editor, the list's selection, and saving follow it there
    void followMovedPreset (juce::File presetFile, int presetNumber, int row);
    void pastePreset (int presetNumber);

    void resized () override;
    void paint (juce::Graphics& g) override;
    int getNumRows () override;
    juce::String getTooltipForRow (int row) override;
    void listBoxItemClicked (int row, const juce::MouseEvent& me) override;
    void paintListBoxItem (int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override;
    void timerCallback () override;
};
