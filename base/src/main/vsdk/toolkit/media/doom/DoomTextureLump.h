#ifndef __VSDK_DOOM_TEXTURE_LUMP__
#define __VSDK_DOOM_TEXTURE_LUMP__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/doom/DoomPicture.h"

/**
A texture of a WAD file of the Doom engine seen as its lump: a flat (a lump between F_START and F_END) or a patch of the
walls (a lump between P_START and P_END, a piece of the wall textures that TEXTURE1 and TEXTURE2 put together), with
its name, its size in bytes and its picture. When it takes part in an animation of the engine
(DoomPictureAnimationRange), it also has the pictures of all the frames of the animation, in their order, and the place
of its own among them: a flat is a frame of the animations of the flats, and a patch is the patch at the same place of
each wall texture of an animation of the walls (WALL57_2 of SLADRIP1, WALL57_3 of SLADRIP2, WALL57_4 of SLADRIP3).

A sprite (a lump between S_START and S_END) is named by its sprite, its frame and its angle (TROOA2: the sprite TROO,
frame A, seen from the angle 2; angle 0 for every angle), and maybe by a second frame and angle that the engine draws
with the same picture mirrored (TROOA2A8: the frame A from the angle 8). Its frames are those of its sprite seen from
its angle (the angle 1, from the front, for a lump of angle 0), in the order of their letters, each one the lump that
the engine draws from that angle (the one of angle 0, or the one of that angle, mirrored when it is the second of its
name), so that they go through all the poses of the thing as it would be seen from there.

A picture of the HUD (a lump whose name starts with ST: the status bar, its digits, keys and faces), a picture of the
GUI (M_ for the menus, WI for the screens between two maps, END for the ones of the end of the game, AMMNUM for the
small digits, BRDR for the border of the view, and the title and the other screens, as DoomLumpKinds names them) and a
character of the font of the messages (STCFN and its code in ASCII) have only themselves: which one is shown, and when,
is in the code of the game.

C++ port of Java's `vsdk.toolkit.media.doom.DoomTextureLump`.
C++ port note: getPicture gives an empty picture of its own (`none`) where Java makes a new one.
*/
class DoomTextureLump
{
  public:
    static constexpr int FLAT = 0;
    static constexpr int WALL_PATCH = 1;
    static constexpr int SPRITE = 2;
    static constexpr int HUD = 3;
    static constexpr int GUI = 4;
    static constexpr int FONT = 5;

  private:
    java::String name;
    int kind;
    int byteSize;
    java::String animationName;
    java::ArrayList<java::String> frameNames;
    java::ArrayList<java::String> frameTextures;
    java::ArrayList<DoomPicture> frames;
    int ownFrame;
    int angle;
    java::ArrayList<bool> frameMirrored;
    DoomPicture none;

  public:
    /**
    @param inName the name of the lump
    @param inKind FLAT, WALL_PATCH, HUD, GUI or FONT
    @param inByteSize the size of the lump, in bytes
    @param inAnimationName the name of the animation (DoomPictureAnimationRangeUtil::name), or "" for none
    @param inFrameNames the name of the lump of each frame; its own name alone without an animation
    @param inFrameTextures the wall texture of each frame, for a patch of an animation of the walls; empty otherwise
    @param inFrames the picture of each frame, as many as inFrameNames
    @param inOwnFrame the frame of the lump itself
    */
    DoomTextureLump(const java::String &inName, int inKind, int inByteSize, const java::String &inAnimationName,
                    const java::ArrayList<java::String> &inFrameNames,
                    const java::ArrayList<java::String> &inFrameTextures,
                    const java::ArrayList<DoomPicture> &inFrames, int inOwnFrame);

    /**
    @param inName the name of the lump
    @param inKind FLAT, WALL_PATCH, SPRITE, HUD, GUI or FONT
    @param inByteSize the size of the lump, in bytes
    @param inAnimationName the name of the animation (DoomPictureAnimationRangeUtil::name), the name of the sprite
    (TROO) for a sprite, or "" for none
    @param inFrameNames the name of the lump of each frame; its own name alone without an animation
    @param inFrameTextures the wall texture of each frame, for a patch of an animation of the walls; empty otherwise
    @param inFrames the picture of each frame, as many as inFrameNames, already mirrored where inFrameMirrored says so
    @param inOwnFrame the frame of the lump itself
    @param inAngle the angle a sprite is seen from in its frames, from 1 to 8; 0 for a flat or a patch
    @param inFrameMirrored whether the picture of each frame of a sprite is its lump mirrored; empty otherwise
    */
    DoomTextureLump(const java::String &inName, int inKind, int inByteSize, const java::String &inAnimationName,
                    const java::ArrayList<java::String> &inFrameNames,
                    const java::ArrayList<java::String> &inFrameTextures,
                    const java::ArrayList<DoomPicture> &inFrames, int inOwnFrame, int inAngle,
                    const java::ArrayList<bool> &inFrameMirrored);

    const java::String &getName() const;
    int getKind() const;

    /**
    The kind as the HUD tells it: "FLAT", "WALL PATCH", "SPRITE", "HUD", "GUI" or "FONT"
    */
    java::String getKindName() const;

    int getByteSize() const;

    /**
    The picture of the lump itself
    */
    const DoomPicture &getPicture() const;

    int getWidth() const;
    int getHeight() const;

    /**
    Whether it takes part in an animation of more than one frame
    */
    bool isAnimated() const;

    const java::String &getAnimationName() const;
    int getFrameCount() const;
    int getOwnFrame() const;
    const DoomPicture &getFrame(int frame) const;
    const java::String &getFrameName(int frame) const;

    /**
    The wall texture of a frame, for a patch of an animation of the walls, or ""
    */
    java::String getFrameTexture(int frame) const;

    /**
    The angle a sprite is seen from in its frames, from 1 to 8; 0 for a flat or a patch
    */
    int getAngle() const;

    /**
    Whether the picture of a frame of a sprite is its lump mirrored (TROOA2A8 seen from the angle 8)
    */
    bool isFrameMirrored(int frame) const;

    /**
    The letter of the frame of a sprite (A for TROOA2A8, or for TROOA2A8 mirrored), or "" for a flat, a patch or a
    lump whose name does not tell it
    */
    java::String getFrameLetter(int frame) const;

    /**
    The frame shown at a tic of the animation, from 0: the animation starts at the lump itself and goes to the next
    frame every DoomPictureAnimationRangeUtil::TICS_PER_FRAME tics, as the engine does in each place that shows the
    lump
    */
    int getFrameAt(long long tic) const;
};

#endif
