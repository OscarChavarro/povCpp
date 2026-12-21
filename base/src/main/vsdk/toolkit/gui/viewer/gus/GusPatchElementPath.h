#ifndef __VSDK_GUS_PATCH_ELEMENT_PATH__
#define __VSDK_GUS_PATCH_ELEMENT_PATH__

#include "java/lang/String.h"
#include "vsdk/toolkit/media/music/synthesis/SampledInstrumentPart.h"

/**
The element paths of a patch of the Gravis UltraSound that its viewer understands (see `GuiViewerController`), with the
names that `GusPatchPersistence` gives to what it reads:

| Path (prefix) | Part |
|---|---|
| `gusPatch.patch` | the instrument |
| `gusPatch.patch.layers.layer[0].regions.region[k]` | the region k |
| `...region[k].rootFrequency`, `samples`, `sampleRate`, `balance`, `envelope`, `tremolo`, `vibrato` | what it says |
| `...region[k].loopStart`, `loopEnd`, `loopFractions` | its loop |
| `...region[k].lowFrequency`, `highFrequency` | the keys that play it |
| `...region[k].scale`, `scaleKey` | its scale |

A path that goes deeper, or to another field, is the one of the nearest part. The regions of the layers after the first
one, which the patches do not use, are the instrument.

C++ port of Java's `vsdk.toolkit.gui.viewer.gus.GusPatchElementPath`.
*/
class GusPatchElementPath
{
  public:
    static constexpr const char *INSTRUMENT = "gusPatch.patch";

  private:
    GusPatchElementPath();

  public:
    /**
    The part that a path names
    */
    static SampledInstrumentPart partOf(const java::String &elementName);

    /**
    The converse of `partOf`, for a viewer that asks its host to select what the user picked
    */
    static java::String pathOf(const SampledInstrumentPart &part);
};

#endif
