#ifndef __STEREO_CHANNEL__
#define __STEREO_CHANNEL__

#include "java/util/ArrayList.h"

/**
Channel arithmetic shared by the stereo strategies: which eye a channel
shows, and the region of the frame (half viewport or interlaced rows) that
each eye uses. The left channel shows the left eye unless the channels are
swapped.

C++ counterpart of Java's `vsdk.toolkit.render.stereo.StereoChannel`. C++
port note: Java's returned `int[]` viewport is an output array of 4.
*/
class StereoChannel {
public:
    /// Rows marked by the interlace pattern: 0, INTERLACE_ROW_STEP, ...
    static constexpr int INTERLACE_ROW_STEP = 2;

    /**
    @param leftChannel true for the left channel
    @param swapChannels true if the channels are swapped
    @return true if the channel shows the left eye
    */
    static bool isLeftEye(bool leftChannel, bool swapChannels);

    /**
    @param viewport x, y, width, height of the whole viewport
    @param leftEye true for the left eye
    @param outViewport receives x, y, width, height of the half of the
    viewport for the eye (the left half for the left eye), side by side
    */
    static void calculateSideBySideViewport(const int viewport[4],
                                            bool leftEye,
                                            int outViewport[4]);

    /**
    @param viewportHeight height of the viewport, in rows
    @return the rows marked by the interlace pattern (from the bottom): 0,
    2, 4... below the height
    */
    static java::ArrayList<int> calculateInterlaceMarkedRows(
        int viewportHeight);

    /**
    @param leftEye true for the left eye
    @return true if the eye is drawn on the marked rows of the interlace
    pattern (the right eye), false if on the other rows (the left eye)
    */
    static bool isDrawnOnMarkedRows(bool leftEye);

private:
    StereoChannel();
};

#endif
