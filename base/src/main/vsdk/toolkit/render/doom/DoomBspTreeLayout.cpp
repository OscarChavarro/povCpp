#include "vsdk/toolkit/render/doom/DoomBspTreeLayout.h"

#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/PastelColors.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspNode.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"

constexpr double DoomBspTreeLayout::NODE_WIDTH;
constexpr double DoomBspTreeLayout::NODE_HEIGHT;
constexpr double DoomBspTreeLayout::LEAF_WIDTH;
constexpr double DoomBspTreeLayout::LEAF_HEIGHT;
constexpr double DoomBspTreeLayout::LEVEL_HEIGHT;
constexpr double DoomBspTreeLayout::GAP;
constexpr int DoomBspTreeLayout::NO_BOX;

DoomBspTreeLayout::DoomBspTreeLayout(const DoomBspTree& tree)
    : elements(), leaves(), parents(), depths(), boxOfNode(), centers(),
      rightBoxes(), leftBoxes(), colors()
{
    for ( int i = 0; i < tree.getNumberOfNodes(); i++ ) {
        boxOfNode.add(NO_BOX);
    }
    if ( tree.getRoot() == DoomBspTree::NO_NODE ) {
        return;
    }
    addBoxes(tree);
    java::ArrayList<double> offsets;
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        offsets.add(0.0);
    }
    java::ArrayList<double> lefts;
    java::ArrayList<double> rights;
    contourOf(0, &offsets, &lefts, &rights);
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        centers.add(box == 0 ? 0.0 :
            centers.get(parents.get(box)) + offsets.get(box));
        colors.add(colorOf(box));
    }
}

void DoomBspTreeLayout::addBoxes(const DoomBspTree& tree)
{
    add(tree.getRoot(), false, NO_BOX, 0);
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        rightBoxes.add(NO_BOX);
        leftBoxes.add(NO_BOX);
        if ( leaves.get(box) ) {
            continue;
        }
        const DoomBspNode& node = tree.getNode(elements.get(box));
        for ( int side = 1; side >= 0; side-- ) {
            const int child = node.getChild(side);
            const bool leaf = DoomBspNode::isLeaf(child);
            const int index = DoomBspNode::indexOf(child);
            if ( !leaf && (index >= tree.getNumberOfNodes() ||
                           boxOfNode.get(index) != NO_BOX) ) {
                continue;
            }
            if ( side == 0 ) {
                rightBoxes.set(box, static_cast<int>(elements.size()));
            }
            else {
                leftBoxes.set(box, static_cast<int>(elements.size()));
            }
            add(index, leaf, box, depths.get(box) + 1);
        }
    }
}

void DoomBspTreeLayout::add(int index, bool leaf, int parent, int depth)
{
    if ( !leaf ) {
        boxOfNode.set(index, static_cast<int>(elements.size()));
    }
    elements.add(index);
    leaves.add(leaf);
    parents.add(parent);
    depths.add(depth);
}

void DoomBspTreeLayout::contourOf(int box, java::ArrayList<double>* offsets,
                                  java::ArrayList<double>* outLefts,
                                  java::ArrayList<double>* outRights) const
{
    const double half = getWidth(box) / 2.0;
    const int left = leftBoxes.get(box);
    const int right = rightBoxes.get(box);
    if ( left == NO_BOX && right == NO_BOX ) {
        outLefts->clear();
        outRights->clear();
        outLefts->add(-half);
        outRights->add(half);
        return;
    }
    if ( left == NO_BOX || right == NO_BOX ) {
        const int only = left == NO_BOX ? right : left;
        offsets->set(only, 0.0);
        java::ArrayList<double> lefts;
        java::ArrayList<double> rights;
        contourOf(only, offsets, &lefts, &rights);
        withTop(lefts, rights, half, outLefts, outRights);
        return;
    }
    java::ArrayList<double> leftLefts;
    java::ArrayList<double> leftRights;
    java::ArrayList<double> rightLefts;
    java::ArrayList<double> rightRights;
    contourOf(left, offsets, &leftLefts, &leftRights);
    contourOf(right, offsets, &rightLefts, &rightRights);
    const int leftLevels = static_cast<int>(leftLefts.size());
    const int rightLevels = static_cast<int>(rightLefts.size());
    double distance = 0.0;
    const int common = java::Math::min(leftLevels, rightLevels);
    for ( int level = 0; level < common; level++ ) {
        distance = java::Math::max(distance,
            leftRights.get(level) - rightLefts.get(level) + GAP);
    }
    offsets->set(left, -distance / 2.0);
    offsets->set(right, distance / 2.0);

    const int levels = java::Math::max(leftLevels, rightLevels);
    java::ArrayList<double> mergedLefts;
    java::ArrayList<double> mergedRights;
    for ( int level = 0; level < levels; level++ ) {
        const bool hasLeft = level < leftLevels;
        const bool hasRight = level < rightLevels;
        mergedLefts.add(hasLeft ? leftLefts.get(level) - distance / 2.0 :
            rightLefts.get(level) + distance / 2.0);
        mergedRights.add(hasRight ? rightRights.get(level) + distance / 2.0 :
            leftRights.get(level) - distance / 2.0);
    }
    withTop(mergedLefts, mergedRights, half, outLefts, outRights);
}

void DoomBspTreeLayout::withTop(const java::ArrayList<double>& lefts,
                                const java::ArrayList<double>& rights,
                                double half, java::ArrayList<double>* outLefts,
                                java::ArrayList<double>* outRights)
{
    outLefts->clear();
    outRights->clear();
    outLefts->add(-half);
    outRights->add(half);
    for ( int level = 0; level < static_cast<int>(lefts.size()); level++ ) {
        outLefts->add(lefts.get(level));
        outRights->add(rights.get(level));
    }
}

int DoomBspTreeLayout::getNumberOfBoxes() const
{
    return static_cast<int>(elements.size());
}

int DoomBspTreeLayout::getElement(int box) const
{
    return elements.get(box);
}

bool DoomBspTreeLayout::isLeaf(int box) const
{
    return leaves.get(box);
}

int DoomBspTreeLayout::getParent(int box) const
{
    return parents.get(box);
}

int DoomBspTreeLayout::getDepth(int box) const
{
    return depths.get(box);
}

int DoomBspTreeLayout::getBoxOfNode(int node) const
{
    return node >= 0 && node < static_cast<int>(boxOfNode.size()) ?
        boxOfNode.get(node) : NO_BOX;
}

int DoomBspTreeLayout::getBoxOfLeaf(int leaf) const
{
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        if ( leaves.get(box) && elements.get(box) == leaf ) {
            return box;
        }
    }
    return NO_BOX;
}

int DoomBspTreeLayout::getChildBox(int box, int side) const
{
    return side == 0 ? rightBoxes.get(box) : leftBoxes.get(box);
}

double DoomBspTreeLayout::getX(int box) const
{
    return centers.get(box);
}

double DoomBspTreeLayout::getY(int box) const
{
    return depths.get(box) * LEVEL_HEIGHT;
}

double DoomBspTreeLayout::getWidth(int box) const
{
    return leaves.get(box) ? LEAF_WIDTH : NODE_WIDTH;
}

double DoomBspTreeLayout::getHeight(int box) const
{
    return leaves.get(box) ? LEAF_HEIGHT : NODE_HEIGHT;
}

const ColorRgb& DoomBspTreeLayout::getColor(int box) const
{
    return colors.get(box);
}

const ColorRgb* DoomBspTreeLayout::getChildColor(int node, int side) const
{
    const int box = getBoxOfNode(node);
    if ( box == NO_BOX || getChildBox(box, side) == NO_BOX ) {
        return nullptr;
    }
    return &getColor(getChildBox(box, side));
}

int DoomBspTreeLayout::pickNode(double x, double y) const
{
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        if ( !leaves.get(box) &&
             java::Math::abs(x - getX(box)) <= NODE_WIDTH / 2.0 &&
             java::Math::abs(y - getY(box)) <= NODE_HEIGHT / 2.0 ) {
            return elements.get(box);
        }
    }
    return -1;
}

int DoomBspTreeLayout::pickBox(double x, double y) const
{
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        if ( java::Math::abs(x - getX(box)) <= getWidth(box) / 2.0 &&
             java::Math::abs(y - getY(box)) <= getHeight(box) / 2.0 ) {
            return box;
        }
    }
    return NO_BOX;
}

void DoomBspTreeLayout::calculateBounds(double outBounds[4]) const
{
    if ( elements.isEmpty() ) {
        for ( int i = 0; i < 4; i++ ) {
            outBounds[i] = 0.0;
        }
        return;
    }
    outBounds[0] = java::Double::MAX_VALUE;
    outBounds[1] = java::Double::MAX_VALUE;
    outBounds[2] = -java::Double::MAX_VALUE;
    outBounds[3] = -java::Double::MAX_VALUE;
    for ( int box = 0; box < static_cast<int>(elements.size()); box++ ) {
        outBounds[0] = java::Math::min(outBounds[0],
            getX(box) - getWidth(box) / 2.0);
        outBounds[1] = java::Math::min(outBounds[1],
            getY(box) - getHeight(box) / 2.0);
        outBounds[2] = java::Math::max(outBounds[2],
            getX(box) + getWidth(box) / 2.0);
        outBounds[3] = java::Math::max(outBounds[3],
            getY(box) + getHeight(box) / 2.0);
    }
}

ColorRgb DoomBspTreeLayout::colorOf(int order)
{
    return PastelColors::colorOf(0.0, order);
}
