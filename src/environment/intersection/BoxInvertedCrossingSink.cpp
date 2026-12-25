#include "environment/intersection/BoxInvertedCrossingSink.h"

BoxInvertedCrossingSink::BoxInvertedCrossingSink(RayCrossingSink& target) : destination(target) {}
void BoxInvertedCrossingSink::crossing(const RayCrossing& event)
{
    RayCrossing reversed(event);
    reversed.setNormalReversed(!reversed.isNormalReversed());
    if (reversed.getKind() == RayCrossing::Kind::Entering) reversed.setKind(RayCrossing::Kind::Leaving);
    else if (reversed.getKind() == RayCrossing::Kind::Leaving) reversed.setKind(RayCrossing::Kind::Entering);
    destination.crossing(reversed);
}
