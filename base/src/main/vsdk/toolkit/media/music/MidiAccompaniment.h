#ifndef __VSDK_MIDI_ACCOMPANIMENT__
#define __VSDK_MIDI_ACCOMPANIMENT__

class MidiPlayer;

/**
A music that goes with something that has its own time, such as the recording of
a game: it starts where the other one is, is paused with it, and starts again
each time it ends.

C++ port of Java's `vsdk.toolkit.media.music.MidiAccompaniment`.
C++ port note: it owns its player.
*/
class MidiAccompaniment
{
  private:
    MidiPlayer *player;
    /// Whether it goes with the other one, though nothing could play it
    bool going;

    MidiAccompaniment(const MidiAccompaniment &other);
    MidiAccompaniment &operator=(const MidiAccompaniment &other);

  public:
    /**
    The player is of this accompaniment, which disposes it
    */
    explicit MidiAccompaniment(MidiPlayer *inPlayer);
    ~MidiAccompaniment();

    /**
    Goes with what it accompanies: to be called in each frame of what shows it.
    While both play, the music keeps its own pace.
    @param seconds the time of the other one when it starts or goes on
    */
    void follow(double seconds);

    /**
    Silence until it follows again
    */
    void pause();

    void dispose();
};

#endif
