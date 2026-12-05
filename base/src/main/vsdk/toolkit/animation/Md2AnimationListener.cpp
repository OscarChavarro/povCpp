#include "vsdk/toolkit/animation/Md2AnimationListener.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"

Md2AnimationListener::Md2AnimationListener(Md2Mesh* md2Mesh)
    : md2Mesh(md2Mesh)
{
}

void Md2AnimationListener::tick(const AnimationEvent& e)
{
    if ( md2Mesh != nullptr ) {
        md2Mesh->setElapsedTimeSeg((float)e.getTime());
    }
}
