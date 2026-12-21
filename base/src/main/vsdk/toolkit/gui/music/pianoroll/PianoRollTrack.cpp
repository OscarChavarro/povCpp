#include "vsdk/toolkit/gui/music/pianoroll/PianoRollTrack.h"

constexpr int PianoRollTrack::OF_THE_MUSIC;

PianoRollTrack::PianoRollTrack()
    : number(0), name(), keyNames(), notes(), markers(), volumes(0), pans(0), color(1.0, 1.0, 1.0), visible(true),
      muted(false), soloed(false), volume(OF_THE_MUSIC), pan(OF_THE_MUSIC)
{
}

PianoRollTrack::PianoRollTrack(int inNumber, const java::String &inName,
                               const java::ArrayList<java::String> &inKeyNames,
                               const java::ArrayList<PianoRollNote> &inNotes,
                               const java::ArrayList<PianoRollMarker> &inMarkers, const PianoRollValues &inVolumes,
                               const PianoRollValues &inPans)
    : number(inNumber), name(inName), keyNames(inKeyNames), notes(inNotes), markers(inMarkers), volumes(inVolumes),
      pans(inPans), color(1.0, 1.0, 1.0), visible(true), muted(false), soloed(false), volume(OF_THE_MUSIC),
      pan(OF_THE_MUSIC)
{
}

bool PianoRollTrack::hasKeyNames() const
{
    return static_cast<int>(keyNames.size()) > 0;
}

java::String PianoRollTrack::getKeyName(int key) const
{
    return key >= 0 && key < static_cast<int>(keyNames.size()) ? keyNames.get(key) : "";
}

int PianoRollTrack::getNoteCount() const
{
    return static_cast<int>(notes.size());
}

const PianoRollNote &PianoRollTrack::getNote(int index) const
{
    return notes.get(index);
}

int PianoRollTrack::getMarkerCount() const
{
    return static_cast<int>(markers.size());
}

const PianoRollMarker &PianoRollTrack::getMarker(int index) const
{
    return markers.get(index);
}

bool PianoRollTrack::isEmpty() const
{
    return notes.isEmpty() && markers.isEmpty();
}

void PianoRollTrack::setColor(const ColorRgb &inColor)
{
    color = inColor;
}

void PianoRollTrack::setVisible(bool inVisible)
{
    visible = inVisible;
}

void PianoRollTrack::setMuted(bool inMuted)
{
    muted = inMuted;
}

void PianoRollTrack::setSoloed(bool inSoloed)
{
    soloed = inSoloed;
}

void PianoRollTrack::setVolume(int inVolume)
{
    volume = inVolume;
}

void PianoRollTrack::setPan(int inPan)
{
    pan = inPan;
}

int PianoRollTrack::getVolumeAt(double time) const
{
    return volume == OF_THE_MUSIC ? volumes.getValueAt(time) : volume;
}

int PianoRollTrack::getPanAt(double time) const
{
    return pan == OF_THE_MUSIC ? pans.getValueAt(time) : pan;
}
