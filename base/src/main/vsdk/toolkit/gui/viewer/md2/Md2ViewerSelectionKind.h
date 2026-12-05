#ifndef __MD2_VIEWER_SELECTION_KIND__
#define __MD2_VIEWER_SELECTION_KIND__

/**
What a selection of an MD2 viewer points at: a triangle of the list, or an
OpenGL command.

C++ port of Java's `vsdk.toolkit.gui.viewer.md2.Md2ViewerSelectionKind`.
*/
enum class Md2ViewerSelectionKind {
    TRIANGLE,
    GL_COMMAND
};

#endif
