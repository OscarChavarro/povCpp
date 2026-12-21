#ifndef __VSDK_FM_INSTRUMENT_VIEW__
#define __VSDK_FM_INSTRUMENT_VIEW__

#include "java/lang/String.h"
#include "vsdk/toolkit/gui/music/InstrumentView.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoiceMonitor.h"

class FmInstrument;
class FmInstrumentBank;
class FmVoice;

/**
The `InstrumentView` of an `FmInstrumentBank`, which shows how an instrument of FM synthesis works: the diagram of a
voice of the one chosen has its modulator and its carrier, each one with its wave, its envelope and its registers, how
the first one moves its own phase and the one of the second one, and the wave that they make. While a note plays, the
waves are the ones of that moment of their envelopes. The tabs choose the voice, and the elements of the diagram are the
numbers of `FmInstrumentPart`. `FmInstrumentViewPainter` gives what to draw.

C++ port of Java's `vsdk.toolkit.gui.music.fmsynthesis.FmInstrumentView`.
C++ port note: the bank is not owned.
*/
class FmInstrumentView : public InstrumentView
{
  public:
    /// The seconds that the envelopes are drawn with the key pressed, and after it is released
    static constexpr double PRESSED_SECONDS = 1.0;
    static constexpr double RELEASED_SECONDS = 0.6;

  private:
    const FmInstrumentBank &bank;
    int tab;
    FmInstrumentPart selected;
    FmVoiceMonitor monitor;

    double getArrowWidth() const;

    int findField(FmInstrumentSection section, double x, double y) const;

    /**
    The value of a register of an operator of the voice shown
    */
    int registerOf(FmInstrumentSection section, int field) const;

  protected:
    void showInstrument() override;

    void showElement(int element) override;

    int findElement(double x, double y) const override;

    java::String describeElement(int number) const override;

    void startMonitor(int key) override;

    void releaseMonitor() override;

  public:
    FmInstrumentView(const FmInstrumentBank &inBank, const java::String &inTitle);

    //= The instruments ========================================================
    int getProgramCount() const override;

    int getPercussionCount() const override;

    int getFirstPercussionKey() const override;

    bool hasPercussion(int key) const override;

    java::String getInstrumentName(int index) const override;

    const FmInstrument &getInstrument() const;

    /**
    Shows an instrument, and the voice of the part selected in it
    */
    void select(int instrument, const FmInstrumentPart &part);

    /**
    The part of the instrument shown as selected
    */
    const FmInstrumentPart &getSelected() const;

    //= The voices =============================================================
    int getTabCount() const override;

    java::String getTabText(int index) const override;

    /**
    The voice shown: 0 for the first one and 1 for the second one
    */
    int getTab() const override;

    void setTab(int inTab) override;

    bool isTabPlayed(int index) const override;

    const FmVoice &getVoice() const;

    /**
    Whether the voice shown is heard in the notes of the instrument
    */
    bool isVoicePlayed() const;

    //= The notes ==============================================================
    void advanceMonitor(double seconds) override;

    bool isMonitorActive() const override;

    FmVoiceMonitor &getMonitor();

    const FmVoiceMonitor &getMonitor() const;

    /**
    The pitch of the voice shown in the key shown, in semitones from the key 0
    */
    double getPitch() const;

    //= Where the diagram is ===================================================
    /**
    The box of a column of the diagram: MODULATOR, CARRIER or, for the sound that both make, VOICE
    */
    PianoRollBox getColumnBox(FmInstrumentSection section) const;

    /**
    Where the feedback is written, over the modulator
    */
    PianoRollBox getFeedbackBox() const;

    /**
    The plot of the wave of a column, under its title
    */
    PianoRollBox getWaveBox(FmInstrumentSection section) const;

    /**
    The plot of the envelope of an operator, under its wave
    */
    PianoRollBox getEnvelopeBox(FmInstrumentSection section) const;

    /**
    The line of a register of an operator, or of one of the texts of the sound, under the plots
    */
    PianoRollBox getFieldBox(FmInstrumentSection section, int field) const;

    /**
    The line of the sound that has the offset of the key
    */
    PianoRollBox getKeyOffsetBox() const;

    //= Texts ==================================================================
    static java::String getFieldTitle(int field);

    /**
    What a register of an operator of the voice shown says
    */
    java::String getFieldText(FmInstrumentSection section, int field) const;

    /**
    The lines under the wave of the sound, up to the ones of an operator; the second one is the offset of the key
    */
    java::String getSoundText(int line) const;
};

inline const FmInstrumentPart &FmInstrumentView::getSelected() const
{
    return selected;
}

inline FmVoiceMonitor &FmInstrumentView::getMonitor()
{
    return monitor;
}

inline const FmVoiceMonitor &FmInstrumentView::getMonitor() const
{
    return monitor;
}

#endif
