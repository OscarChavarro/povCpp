#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/render/doom/DoomSectorMeshGroups.h"

DoomSectorMeshGroups::DoomSectorMeshGroups(const DoomMapDynamicState &state, const java::ArrayList<bool> &movable)
    : groupOf(), groupCount(1), versions()
{
    for (int i = 0; i < state.getSectorCount(); i++)
    {
        versions.add(state.getVersion(i));
        if (i < movable.size() && movable.get(i))
        {
            groupOf.add(groupCount);
            groupCount++;
        }
        else
        {
            groupOf.add(0);
        }
    }
}

bool DoomSectorMeshGroups::update(const DoomMapDynamicState &state, java::ArrayList<int> &changed)
{
    bool regrouped = false;
    for (int i = 0; i < state.getSectorCount(); i++)
    {
        if (state.getVersion(i) == versions.get(i))
        {
            continue;
        }
        versions.set(i, state.getVersion(i));
        changed.add(i);
        if (groupOf.get(i) == 0)
        {
            // A sector that was not expected to change
            groupOf.set(i, groupCount);
            groupCount++;
            regrouped = true;
        }
    }
    return regrouped;
}
