#ifndef __MEDIA_PLAYER_BAR__
#define __MEDIA_PLAYER_BAR__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/media/sound/PcmSoundPlayer.h"

class Camera;
class PointLight;
class PolyhedralBoundedSolid;
class SimpleBody;
class SimpleMaterial;
class SimpleScene;

/**
The control bar of a media player, made in 3D: a small SimpleScene with a base plate and, from left to right, the
button that plays and pauses, a timeline (a track, the part of it already played and a knob at the position) and
the button that stops, each one a PolyhedralBoundedSolid made with the Euler operators of VITRAL (`mvfs`, `smev`,
`smef`, [MANT1988] 12.2) and a translational sweep of its face ([MANT1988] 12.3.1). The scene lies on the plane
z = 0, the bar along +X. The button that plays shows a triangle while the player does not play, and two bars, the
button that pauses, while it plays.

It is seen from its front with an orthogonal camera a little over it (VIEW_ELEVATION), so that the fronts of its
blocks show that it is made in 3D; the view does not turn. It is drawn over the surface, without a background of
its own, in a view at the bottom of the surface, with its texts at its right (`MediaPlayerBarPainter`).

The parts under the pointer are found with the ray of the pointer against the bodies of the scene that are shown
(`SimpleBody::doIntersectionFirstHit`), the nearest one winning; out of the bodies there is no part, so that the
pointer there belongs to what the surface shows under the bar. While the knob or the track is dragged, the position
follows the point where the ray of the pointer meets the plane of the top of the track (`InfinitePlane`), also out
of the track. The pressed button sinks, the part under the pointer is lighter, and the triangle is amber while the
player is paused.

This class is the model of the bar: it shows the state of a player, but plays nothing. `MediaPlayerBarController`
joins it with a `PcmSoundPlayer` and with the mouse events of the toolkit. The backends that draw it are the
`MediaPlayerBarRenderer`s of each adapter (`OpenGL4MediaPlayerBarRenderer`, `OpenGL1MediaPlayerBarRenderer`...),
with the texts of `MediaPlayerBarPainter`.

C++ port of Java's `vsdk.toolkit.gui.media.MediaPlayerBar`.
C++ port note: the scene owns the bodies, the camera and the light, and each body its solid and its material; the
bar owns the scene, so it is not copied.
*/
class MediaPlayerBar {
public:
    static constexpr int STOPPED = PcmSoundPlayer::STOPPED;
    static constexpr int PLAYING = PcmSoundPlayer::PLAYING;
    static constexpr int PAUSED = PcmSoundPlayer::PAUSED;

    static constexpr int NONE = 0;
    /// The button that plays, or pauses while the player plays
    static constexpr int PLAY_PAUSE = 1;
    static constexpr int STOP = 2;
    static constexpr int TRACK = 3;
    static constexpr int KNOB = 4;
    static constexpr int BASE = 5;

    /// The angle of the view over the bar, in degrees, seen from its front
    static constexpr double VIEW_ELEVATION = 70.0;

    /// The view of the scene: its height in the surface, at most a part of the height of the surface, and the
    /// space at its right for the texts, centered with them at the bottom of the surface
    static constexpr int PANEL_HEIGHT = 96;
    static constexpr double PANEL_HEIGHT_PART = 0.2;
    static constexpr int TEXT_SPACE = 280;
    static constexpr int MARGIN = 12;
    /// The part of the view of the scene that the scene takes
    static constexpr double FILL = 0.95;

    /// The scene, in its units: the plate, the buttons, the track and the knob, from left to right
    static constexpr double PLATE_LENGTH = 18.7;
    static constexpr double PLATE_DEPTH = 2.4;
    static constexpr double PLATE_THICKNESS = 0.4;
    static constexpr double BUTTON_HEIGHT = 0.5;
    static constexpr double PRESSED_DEPTH = 0.3;
    static constexpr double PLAY_PAUSE_CENTER = 1.5;
    /// Half the width of the part of the plate that a button takes, around its middle
    static constexpr double BUTTON_HALF_WIDTH = 0.8;
    static constexpr double TRACK_START = 3.5;
    static constexpr double TRACK_END = 15.5;
    static constexpr double TRACK_WIDTH = 0.5;
    static constexpr double TRACK_HEIGHT = 0.2;
    static constexpr double PLAYED_HEIGHT = 0.25;
    static constexpr double KNOB_RADIUS = 0.45;
    static constexpr double KNOB_HEIGHT = 0.6;
    static constexpr double STOP_CENTER = 17.2;

private:
    static constexpr int KNOB_SIDES = 12;
    static constexpr double CAMERA_DISTANCE = 50.0;

    SimpleScene* scene;
    Camera* camera;
    PointLight* light;
    RendererConfiguration quality;
    java::ArrayList<SimpleBody*> bodies;
    java::ArrayList<int> parts;
    SimpleBody* playBody;
    java::ArrayList<SimpleBody*> pauseBodies;
    SimpleBody* playedBody;
    SimpleBody* knobBody;

    java::String title;
    double duration;
    double position;
    int state;
    int hoveredPart;
    int pressedPart;
    bool scrubbing;

    int surfaceWidth;
    int surfaceHeight;
    int panelX;
    int panelY;
    int panelWidth;
    int panelHeight;

    MediaPlayerBar(const MediaPlayerBar& other);
    MediaPlayerBar& operator=(const MediaPlayerBar& other);

    SimpleBody* addBody(PolyhedralBoundedSolid* solid, int part);

    /**
    Puts the camera in front of the bar and a little over it, looking at the middle of the plate
    */
    void placeCamera();

    /**
    The half width and the half height of the box of the plate and the knob, seen by the camera, in the units of
    the scene
    */
    void sceneExtent(double* halfWidth, double* halfHeight) const;

    bool scrub(double x, double y);

    static SimpleMaterial* materialOf(const ColorRgb& color);

    /**
    Moves the knob and the played part of the track to the position, sinks the pressed button and colors the parts
    */
    void updateScene();

public:
    MediaPlayerBar();
    ~MediaPlayerBar();

    /**
    A box from a corner, as the block of a rectangle, owned by the caller
    */
    static PolyhedralBoundedSolid* box(double x, double y, double z, double length, double depth, double height);

    /**
    A regular polygon of some sides around the origin, counterclockwise on the plane z = 0
    */
    static java::ArrayList<Vector3Dd> circle(double radius, int sides);

    SimpleScene* getScene() const;
    Camera* getCamera() const;
    PointLight* getLight() const;

    /**
    Flat faces, each with one color, so that the top and the sides of a block look different
    */
    const RendererConfiguration& getQuality() const;

    int getBodyCount() const;
    SimpleBody* getBody(int index) const;

    /**
    The bodies to draw now, each one a PolyhedralBoundedSolid with its material and its placement
    */
    java::ArrayList<SimpleBody*> getVisibleBodies() const;

    /**
    The part that a body of the scene is (PLAY_PAUSE, STOP, TRACK, KNOB or BASE)
    */
    int getPartOf(int index) const;

    /**
    Whether a body of the scene is shown: the triangle of the button that plays while the player does not play, and
    its two bars while it plays; the other bodies always
    */
    bool isBodyVisible(int index) const;

    const java::String& getTitle() const;
    void setTitle(const java::String& inTitle);
    double getDuration() const;

    /**
    The length of what is played, in seconds; the position is kept inside it
    */
    void setDuration(double inDuration);
    double getPosition() const;

    /**
    The position shown by the knob, in seconds from the start, kept between 0 and the duration
    */
    void setPosition(double inPosition);
    int getState() const;

    /**
    STOPPED, PLAYING or PAUSED
    */
    void setState(int inState);
    int getHoveredPart() const;
    int getPressedPart() const;

    /**
    Whether the knob is being dragged
    */
    bool isScrubbing() const;

    /**
    Places the view of the scene at the bottom of a surface, centered with the space of its texts at its right, as
    wide as the scene needs at its height, and frames the scene in it
    */
    void reshape(int inSurfaceWidth, int inSurfaceHeight);

    /**
    The view of the scene, from the upper left corner of the surface, in pixels: its left side
    */
    int getPanelX() const;

    /**
    The view of the scene, from the upper left corner of the surface, in pixels: its top
    */
    int getPanelY() const;
    int getPanelWidth() const;
    int getPanelHeight() const;

    /**
    The bottom of the view of the scene, from the lower left corner of the surface (as the viewports of OpenGL), in
    pixels
    */
    int getViewportY() const;

    /**
    Whether a point of the surface, from its upper left corner, in pixels, is in the view of the scene
    */
    bool contains(double x, double y) const;

    /**
    The ray of the pointer at a point of the surface, from its upper left corner, in pixels
    */
    Ray rayAt(double x, double y) const;

    /**
    The part under a point of the surface, from its upper left corner, in pixels: the nearest body shown that the
    ray of the pointer hits, NONE out of the bodies. The plate under a control, its top and its front, is that
    control (`controlOfPlateAt`), so that the gap between the bars of pause, the corners of the triangle and the
    plate around the thin track act as the control does.
    */
    int pickPart(double x, double y) const;

    /**
    The control over a point of the plate, along the bar: the button that plays and pauses and the one that stops
    over BUTTON_HALF_WIDTH around their middles, the track over its length and the radius of the knob at its ends,
    BASE between them
    */
    static int controlOfPlateAt(double x);

    /**
    The position of the timeline under a point of the surface, from its upper left corner, in pixels: where the ray
    of the pointer meets the plane of the top of the track, along the track, in seconds; -1 when it does not meet it
    */
    double positionAt(double x, double y) const;

    /**
    The pointer is pressed at a point of the surface, from its upper left corner, in pixels. A button is pressed;
    on the track or the knob the knob goes there and is dragged; the plate takes the pointer and does nothing. Gives
    the part pressed, NONE out of the bodies, where the pointer is not for the bar.
    */
    int press(double x, double y);

    /**
    The pressed pointer moves to a point of the surface: the knob follows it. Gives whether the bar changed.
    */
    bool drag(double x, double y);

    /**
    The pointer is released at a point of the surface. Gives the button clicked (PLAY_PAUSE or STOP, when it is
    released on the button where it was pressed), TRACK or KNOB when the knob was dragged, or NONE.
    */
    int release(double x, double y);

    /**
    The pointer moves, not pressed, to a point of the surface. Gives whether the part under it changed.
    */
    bool hover(double x, double y);

    /**
    The color of a part, from the state of the player, the part under the pointer and the part pressed
    */
    ColorRgb getColor(int part) const;

    /**
    A time in seconds as minutes, seconds and hundredths: 0:01.25
    */
    static java::String formatTime(double seconds);
};

inline SimpleScene* MediaPlayerBar::getScene() const
{
    return scene;
}

inline Camera* MediaPlayerBar::getCamera() const
{
    return camera;
}

inline PointLight* MediaPlayerBar::getLight() const
{
    return light;
}

inline const RendererConfiguration& MediaPlayerBar::getQuality() const
{
    return quality;
}

inline const java::String& MediaPlayerBar::getTitle() const
{
    return title;
}

inline double MediaPlayerBar::getDuration() const
{
    return duration;
}

inline double MediaPlayerBar::getPosition() const
{
    return position;
}

inline int MediaPlayerBar::getState() const
{
    return state;
}

inline int MediaPlayerBar::getHoveredPart() const
{
    return hoveredPart;
}

inline int MediaPlayerBar::getPressedPart() const
{
    return pressedPart;
}

inline bool MediaPlayerBar::isScrubbing() const
{
    return scrubbing;
}

inline int MediaPlayerBar::getPanelX() const
{
    return panelX;
}

inline int MediaPlayerBar::getPanelY() const
{
    return panelY;
}

inline int MediaPlayerBar::getPanelWidth() const
{
    return panelWidth;
}

inline int MediaPlayerBar::getPanelHeight() const
{
    return panelHeight;
}

inline int MediaPlayerBar::getViewportY() const
{
    return surfaceHeight - panelY - panelHeight;
}

#endif
