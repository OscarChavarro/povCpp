#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeNode.h"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeRows.h"

DialogTreeRows::Row::Row() : node(nullptr), depth(0)
{
}

DialogTreeRows::Row::Row(const DialogTreeNode* node, int depth) :
    node(node), depth(depth)
{
}

const DialogTreeNode* DialogTreeRows::Row::getNode() const
{
    return node;
}

int DialogTreeRows::Row::getDepth() const
{
    return depth;
}

java::ArrayList<DialogTreeRows::Row> DialogTreeRows::flatten(
    const DialogTreeNode* root,
    const java::TreeSet<const DialogTreeNode*>* expanded)
{
    java::ArrayList<Row> rows;

    if ( root != nullptr ) {
        addRows(root, 0, expanded, rows);
    }
    return rows;
}

void DialogTreeRows::addRows(
    const DialogTreeNode* node, int depth,
    const java::TreeSet<const DialogTreeNode*>* expanded,
    java::ArrayList<Row>& rows)
{
    const java::ArrayList<DialogTreeNode>& children = node->getChildren();
    for ( long i = 0; i < children.size(); i++ ) {
        const DialogTreeNode* child = &children.get(i);
        rows.add(Row(child, depth));
        if ( expanded != nullptr && expanded->contains(child) ) {
            addRows(child, depth + 1, expanded, rows);
        }
    }
}
