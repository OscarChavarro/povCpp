#ifndef __DIALOG_TREE_ROWS__
#define __DIALOG_TREE_ROWS__

#include "java/util/ArrayList.h"
#include "java/util/TreeSet.h"

class DialogTreeNode;

/**
Rows shown by a tree view of `DialogTreeNode`: the children of the root
(which is not shown), each followed by its own rows if it is expanded.
Shared by the tree views of the toolkits that draw their rows themselves
(Xt, GTK 4).

C++ counterpart of Java's `vsdk.toolkit.gui.dialog.components.DialogTreeRows`.
C++ port note: Java's `Set<DialogTreeNode>` is the set of the addresses of
the nodes, as the C++ tree views keep them.
*/
class DialogTreeRows {
public:
    /**
    A shown node and its depth (0 for the children of the root).
    */
    class Row {
    public:
        /// Empty row, only for `java::ArrayList` storage
        // Only used by ArrayList
        Row();
        Row(const DialogTreeNode* node, int depth);

        const DialogTreeNode* getNode() const;
        int getDepth() const;

    private:
        const DialogTreeNode* node;
        int depth;
    };

    /**
    @param root root of the tree (not shown), or null
    @param expanded the expanded nodes, or null
    @return the shown rows, in order
    */
    static java::ArrayList<Row> flatten(
        const DialogTreeNode* root,
        const java::TreeSet<const DialogTreeNode*>* expanded);

private:
    DialogTreeRows();

    static void addRows(const DialogTreeNode* node, int depth,
                        const java::TreeSet<const DialogTreeNode*>* expanded,
                        java::ArrayList<Row>& rows);
};

#endif
