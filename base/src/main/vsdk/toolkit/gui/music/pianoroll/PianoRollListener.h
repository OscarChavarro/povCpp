#ifndef __VSDK_PIANO_ROLL_LISTENER__
#define __VSDK_PIANO_ROLL_LISTENER__

/**
Who wants to know what the user does in a `PianoRoll`

C++ port of Java's `vsdk.toolkit.gui.music.pianoroll.PianoRollListener`.
*/
class PianoRollListener
{
  public:
    virtual ~PianoRollListener()
    {
    }

    /**
    The user chose a note or a marker
    @param event the index of its event in the music
    */
    virtual void eventPicked(int event) = 0;

    /**
    The user wants to hear the music in another output and the controller has
    no more: the answer, later or never, is `PianoRollController::setOutputs` or
    `refuseOutputs`
    */
    virtual void outputsRequested() = 0;
};

#endif
