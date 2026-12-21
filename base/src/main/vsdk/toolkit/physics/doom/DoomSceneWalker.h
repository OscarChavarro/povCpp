#ifndef __VSDK_DOOM_SCENE_WALKER__
#define __VSDK_DOOM_SCENE_WALKER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/scene/SceneWalker.h"
#include "vsdk/toolkit/physics/doom/DoomMapCollision.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"

class DoomMap;
class DoomMapThing;

/**
The one who walks on a map of the Doom engine (DoomPlayerMotion): it starts at the start of the first player, the
commands move it in the units of the engine, and its eyes are the view of the player (viewz, with the bob of the
walk). Only the walk: the map does not change (its doors, lifts and switches stay as they are) and it never leaves
the map, so it is always WALKING. As the doors do not open, only the one sided lines stop it: it goes through the
lines with a sector behind them (a closed door, a secret door, a step of any height, a window) and walks on the
floor of the sector where it is (DoomMapCollision, through the two sided walls). The map does not say which
sectors are doors or secrets: that is in the specials of its lines, which each game reads its own way.
*/
class DoomSceneWalker : public SceneWalker
{
  private:
    DoomMapDynamicState state;
    DoomMapCollision collision;
    DoomPlayerMotion motion;

    static DoomPlayerMotion startMotion(const DoomMapCollision &collision, const DoomMap &map,
                                        const java::ArrayList<DoomMapThing> &things);

  public:
    /**
    The one who walks on a map, at the start of the first player of its things
    */
    DoomSceneWalker(const DoomMap &map, const java::ArrayList<DoomMapThing> &things);
    DoomSceneWalker(const DoomSceneWalker &) = delete;
    DoomSceneWalker &operator=(const DoomSceneWalker &) = delete;

    int getTicsPerSecond() const override;
    int getStatus() const override;
    void tic(const WalkCommand &command) override;
    Vector3Dd getEyePosition() const override;
    double getYaw() const override;
    const DoomPlayerMotion &getMotion() const;
};

inline const DoomPlayerMotion &DoomSceneWalker::getMotion() const
{
    return motion;
}

#endif
