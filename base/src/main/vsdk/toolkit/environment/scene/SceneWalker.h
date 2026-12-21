#ifndef __VSDK_SCENE_WALKER__
#define __VSDK_SCENE_WALKER__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/scene/WalkCommand.h"

/**
The one who walks in a scene, one tic at a time: it moves with the commands of the tics (WalkCommand) by the rules
of its scene (the walls, the steps, the ground), and its eyes are where a camera looks from
(CameraControllerWalker). The z axis goes up.
*/
class SceneWalker
{
  public:
    /// It walks: the tics move it
    static constexpr int WALKING = 0;

    /// It walks no more (it left the map): no more tics, and the eyes stay
    static constexpr int STOPPED = 1;

    /// It has nothing to stand on: the one who walks does not move, and the camera flies
    static constexpr int NO_GROUND = 2;

    virtual ~SceneWalker();

    /**
    The tics of a second
    */
    virtual int getTicsPerSecond() const = 0;

    /**
    WALKING, STOPPED or NO_GROUND
    */
    virtual int getStatus() const = 0;

    /**
    Moves one tic with the command, while it is WALKING
    */
    virtual void tic(const WalkCommand &command) = 0;

    /**
    Where the eyes are
    */
    virtual Vector3Dd getEyePosition() const = 0;

    /**
    Where the eyes look: radians around +z, 0 along +x
    */
    virtual double getYaw() const = 0;
};

inline SceneWalker::~SceneWalker()
{
}

#endif
