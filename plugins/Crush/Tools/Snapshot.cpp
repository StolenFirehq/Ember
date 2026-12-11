// Dev tool: renders the crush editor offscreen to PNGs for visual checks against reference.png.
// Usage: CrushSnapshot <output-dir>
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI gui;

    const juce::File outDir = argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1])
                                       : juce::File::getCurrentWorkingDirectory();
    outDir.createDirectory();

    auto render = [&] (const juce::String& name, float level, float drive, bool bypass, float scale, int width)
    {
        CrushAudioProcessor proc;
        proc.apvts.getParameter (ParamIDs::drive)->setValueNotifyingHost (drive);
        proc.apvts.getParameter (ParamIDs::bypass)->setValueNotifyingHost (bypass ? 1.0f : 0.0f);
        proc.outputLevel.store (level);

        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (width, width * 3 / 4);
        if (auto* crush = dynamic_cast<CrushAudioProcessorEditor*> (ed.get()))
            for (int i = 0; i < 90; ++i)
                crush->getVisualizer().advance (1.0 / 60.0);

        const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale);
        const auto file = outDir.getChildFile (name + ".png");
        file.deleteFile();
        juce::FileOutputStream out (file);
        juce::PNGImageFormat png;
        const bool ok = out.openedOk() && png.writeImageToStream (img, out);
        std::printf ("%s %s (%dx%d)\n", ok ? "wrote" : "FAILED", file.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
        return ok;
    };

    bool ok = true;
    ok &= render ("crush_default", 0.0f, 0.35f, false, 1.0f, 560);
    ok &= render ("crush_default@2x", 0.0f, 0.35f, false, 2.0f, 560);
    ok &= render ("crush_hot", 0.3f, 0.9f, false, 2.0f, 560);
    ok &= render ("crush_bypassed", 0.0f, 0.35f, true, 1.0f, 560);
    ok &= render ("crush_1.5x", 0.1f, 0.35f, false, 1.0f, 840);
    return ok ? 0 : 1;
}
