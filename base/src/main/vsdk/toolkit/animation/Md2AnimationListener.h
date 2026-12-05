#ifndef __MD2_ANIMATION_LISTENER__
#define __MD2_ANIMATION_LISTENER__

#include "vsdk/toolkit/animation/AnimationListener.h"

class Md2Mesh;

/**
C++ port of Java's `vsdk.toolkit.animation.Md2AnimationListener`: on each
tick, gives the time of the event to an `Md2Mesh` as its elapsed time, which
selects the pose `Md2FrameBuilder` builds. The mesh is not owned.
*/
class Md2AnimationListener : public AnimationListener {
private:
    Md2Mesh* md2Mesh;

public:
    explicit Md2AnimationListener(Md2Mesh* md2Mesh);
    virtual ~Md2AnimationListener() {}

    virtual void tick(const AnimationEvent& e) override;
};

#endif
