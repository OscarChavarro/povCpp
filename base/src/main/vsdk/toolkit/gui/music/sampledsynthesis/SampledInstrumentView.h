#ifndef __VSDK_SAMPLED_INSTRUMENT_VIEW__
#define __VSDK_SAMPLED_INSTRUMENT_VIEW__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/music/InstrumentView.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentBank.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/SampledVoiceMonitor.h"

class SampledEnvelope;
class SampledInstrument;
class SampledInstrumentMap;
class SampledRegion;

/**
The `InstrumentView` of a `SampledInstrumentMap`, such as the one of the patches of the Gravis UltraSound, which shows
how an instrument of recorded sounds works. Over the diagram are its regions, each one in the keys that play it, and the
diagram has three columns of the region chosen:
- what was recorded: all of its samples, with the loop marked, and the loop on its own.
- how it changes along a note: its envelope, with the key pressed and after it is released, its tremolo and its vibrato.
- what is heard with the key shown: some milliseconds of it, at their pitch and their loudness.

While a note plays, marks go over the samples and the envelope. The elements are the numbers of `SampledInstrumentPart`.
`SampledInstrumentViewPainter` gives what to draw.

The instruments come one by one (`addInstrument`), since each one is a file: who has the files asks for the ones of
`getMissingFiles` each time that the instrument shown changes, and tells the ones that can not be read (`refuseFile`).

C++ port of Java's `vsdk.toolkit.gui.music.sampledsynthesis.SampledInstrumentView`.
C++ port note: it owns the instruments.
*/
class SampledInstrumentView : public InstrumentView
{
  public:
    /// The columns of the diagram
    static constexpr int RECORDING = 0;
    static constexpr int ENVELOPE = 1;
    static constexpr int SOUND = 2;
    static constexpr int COLUMNS = 3;
    /// The lines of text of a column
    static constexpr int LINES = 5;

    /// The seconds that the envelope is drawn with the key pressed, and after it is released
    static constexpr double PRESSED_SECONDS = 1.5;
    static constexpr double RELEASED_SECONDS = 1.0;
    /// The seconds of the plots of the tremolo and the vibrato, of the start of a region without a loop, and of what is
    /// heard
    static constexpr double OSCILLATION_SECONDS = 2.0;
    static constexpr double START_SECONDS = 0.02;
    static constexpr double HEARD_SECONDS = 0.02;

  private:
    SampledInstrumentBank bank;
    java::ArrayList<java::String> refusedFiles;
    java::String extension;
    int firstPercussionKey;
    int percussionCount;
    int regionIndex;
    SampledInstrumentPart selected;
    SampledVoiceMonitor monitor;

    static bool hasFile(const java::ArrayList<java::String> &files, const java::String &file);

    void addMissing(java::ArrayList<java::String> &files, const java::String &file) const;

    /**
    The plots of a column, under its title: all of them in one box
    */
    PianoRollBox getPlotsBox(int column) const;

    PianoRollBox getPlotBox(int column, int row) const;

    PianoRollBox getHalfBox(int half) const;

    SampledInstrumentSection findSection(int column, double x, double y) const;

    static java::String getRecordingText(const SampledRegion &region, int line);

    java::String getEnvelopeText(const SampledRegion &region, int line) const;

    /**
    The seconds of the way through some levels, until one that is silence
    @param loss the one where it starts
    */
    static double timeTo(const SampledEnvelope &envelope, double loss, int firstLevel, int lastLevel);

    java::String getSoundText(const SampledRegion &region, int line) const;

  protected:
    void showInstrument() override;

    void showElement(int element) override;

    int findElement(double x, double y) const override;

    java::String describeElement(int number) const override;

    void startMonitor(int key) override;

    void releaseMonitor() override;

  public:
    /**
    @param map the instruments, without any of them yet
    @param inExtension the one of the files of the map, with its dot
    */
    SampledInstrumentView(const SampledInstrumentMap &map, const java::String &inExtension,
                          const java::String &inTitle);

    //= The files ==============================================================
    const SampledInstrumentBank &getBank() const;

    /**
    The file of an instrument, without its extension, or an empty text
    */
    const java::String &getFile(int index) const;

    /**
    The index of the first instrument that a file plays, or -1
    */
    int findInstrument(const java::String &file) const;

    /**
    The files that are needed and are not there: the one of the program shown, or the ones of the whole percussion,
    whose keys play all of them, with the one of the instrument shown first
    */
    java::ArrayList<java::String> getMissingFiles() const;

    /**
    The instrument of a file that was missing, which is owned by the view
    */
    void addInstrument(const java::String &file, SampledInstrument *instrument);

    /**
    A file that can not be read: its instruments do not sound
    */
    void refuseFile(const java::String &file);

    //= The instruments ========================================================
    int getProgramCount() const override;

    int getPercussionCount() const override;

    int getFirstPercussionKey() const override;

    bool hasPercussion(int key) const override;

    /**
    The name that General MIDI gives to it, or the one of its file
    */
    java::String getInstrumentName(int index) const override;

    java::String getInstrumentTitle() const override;

    /**
    The instrument shown, or null when its file is not there
    */
    const SampledInstrument *getInstrument() const;

    /**
    Why there is no instrument to show
    */
    java::String getMissingText() const;

    bool hasSound(int key) const override;

    /**
    Shows an instrument, and the region of the part selected in it
    */
    void select(int instrument, const SampledInstrumentPart &part);

    /**
    The part of the instrument shown as selected
    */
    const SampledInstrumentPart &getSelected() const;

    int getRegionIndex() const;

    /**
    The region shown, or null when its file is not there
    */
    const SampledRegion *getRegion() const;

    int getTabCount() const override;

    java::String getTabText(int tab) const override;

    int getTab() const override;

    void setTab(int tab) override;

    bool isTabPlayed(int tab) const override;

    //= The notes ==============================================================
    void advanceMonitor(double seconds) override;

    bool isMonitorActive() const override;

    const SampledVoiceMonitor &getMonitor() const;

    //= Where the diagram is ===================================================
    /**
    The place of the regions, with some keys at their sides
    */
    PianoRollBox getRegionsBox() const;

    /**
    Where a pitch is over the place of the regions
    */
    double getPitchX(double pitch) const;

    /**
    The place of a region of the instrument shown: from its lowest key to its highest one
    */
    PianoRollBox getRegionBox(int index) const;

    /**
    @param column RECORDING, ENVELOPE or SOUND
    */
    PianoRollBox getColumnBox(int column) const;

    PianoRollBox getSamplesBox() const;

    PianoRollBox getLoopBox() const;

    PianoRollBox getEnvelopeBox() const;

    PianoRollBox getTremoloBox() const;

    PianoRollBox getVibratoBox() const;

    /**
    The plot of what is heard of the region with the key shown
    */
    PianoRollBox getHeardBox() const;

    PianoRollBox getLineBox(int column, int line) const;

    //= Texts ==================================================================
    static java::String getColumnTitle(int column);

    static java::String getLineTitle(int column, int line);

    static SampledInstrumentSection getLineSection(int column, int line);

    /**
    A line of a column, for a region that is there
    */
    java::String getLineText(int column, int line) const;
};

inline const SampledInstrumentBank &SampledInstrumentView::getBank() const
{
    return bank;
}

inline const SampledInstrumentPart &SampledInstrumentView::getSelected() const
{
    return selected;
}

inline int SampledInstrumentView::getRegionIndex() const
{
    return regionIndex;
}

inline const SampledVoiceMonitor &SampledInstrumentView::getMonitor() const
{
    return monitor;
}

#endif
