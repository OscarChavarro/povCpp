#include "java/lang/String.h"
#include <gtest/gtest.h>

#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/common/EntityEvent.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/gui/editor/ControlSpecification.h"
#include "vsdk/toolkit/gui/editor/GenericEditor.h"
#include "vsdk/toolkit/gui/editor/GenericEditorListener.h"

namespace {

/** Records the presentation hooks instead of creating widgets. */
class RecordingEditor : public GenericEditor {
public:
    java::ArrayList<java::String> controls;
    bool hasMessage = false;
    java::String message;
    java::String clearedMessage;

    const ControlSpecification *at(long int i) const
    {
        return specifications.get(i);
    }

protected:
    void beginBuild(const java::String &) override
    {
        controls.clear();
    }

    void addControl(const ControlSpecification *specification,
                    const java::String &value) override
    {
        controls.add(java::String(specification->getLabel().c_str()) +
            "=" + value.c_str());
    }

    void endBuild() override {}

    void showValidationMessage(const char *text) override
    {
        hasMessage = text != nullptr;
        message = text != nullptr ? text : "";
    }

    void setControlValue(const ControlSpecification *specification,
                         const java::String &value) override
    {
        java::String prefix =
            java::String(specification->getLabel().c_str()) + "=";
        for ( size_t i = 0; i < static_cast<size_t>(controls.size()); i++ ) {
            if ( controls.get(i).startsWith(prefix.c_str()) ) {
                controls.get(i) = prefix + value.c_str();
            }
        }
    }

    void clearControls(const java::String &text) override
    {
        controls.clear();
        clearedMessage = text.c_str();
    }
};

class CountingListener : public GenericEditorListener {
public:
    java::ArrayList<Entity *> changed;
    void notifyEntityChanged(Entity *entity) override
    {
        changed.add(entity);
    }
};

/** Entity with accessors of every supported type, one of them non-const */
class Counters : public Entity {
private:
    int count;
    long long total;
    float ratio;
    double weight;

public:
    Counters() : count(1), total(10), ratio(0.1f), weight(0.0)
    {
        addControlSpecification("int;count;[1, 10]",
            &Counters::getCount, &Counters::setCount);
        addControlSpecification("long;total",
            &Counters::getTotal, &Counters::setTotal);
        addControlSpecification("float;ratio;[0, 1]",
            &Counters::getRatio, &Counters::setRatio);
        // Type mismatch with the accessors: skipped by the editor
        addControlSpecification("int;weight",
            &Counters::getWeight, &Counters::setWeight);
        // No accessors registered: skipped by the editor
        getControlSpecifications().add("double;missing");
        // Unsupported type and malformed specification: skipped too
        getControlSpecifications().add("string;label");
        getControlSpecifications().add("double");
    }

    int getCount() const { return count; }
    void setCount(int value) { count = value; }
    long long getTotal() { return total; }
    void setTotal(long long value) { total = value; }
    float getRatio() const { return ratio; }
    void setRatio(float value) { ratio = value; }
    double getWeight() const { return weight; }
    void setWeight(double value) { weight = value; }
};

template <typename... Items>
java::ArrayList<java::String> list(Items... items)
{
    const char *values[] = { items... };
    java::ArrayList<java::String> result;
    for ( const char *value : values ) {
        result.add(value);
    }
    return result;
}

}

TEST(GenericEditorTest, ParsesOpenAndClosedIntervals) {
    // Action
    ControlSpecification *open = ControlSpecification::parse(
        "double;radius;(0, INFINITE)");
    ControlSpecification *closed = ControlSpecification::parse(
        "int;count;[1, 10]");
    ControlSpecification *unbounded = ControlSpecification::parse(
        "double;offset");

    // Assert
    ASSERT_NE(nullptr, open);
    EXPECT_TRUE(open->getType().equals("double"));
    EXPECT_TRUE(open->getName().equals("radius"));
    EXPECT_TRUE(open->getLabel().equals("Radius"));
    EXPECT_FALSE(open->contains(0.0));
    EXPECT_FALSE(open->contains(-1.0));
    EXPECT_TRUE(open->contains(1e-9));
    EXPECT_TRUE(open->contains(1e300));
    delete open;
    ASSERT_NE(nullptr, closed);
    EXPECT_TRUE(closed->contains(1));
    EXPECT_TRUE(closed->contains(10));
    EXPECT_FALSE(closed->contains(0));
    EXPECT_FALSE(closed->contains(11));
    delete closed;
    ASSERT_NE(nullptr, unbounded);
    EXPECT_TRUE(unbounded->contains(-1e300));
    delete unbounded;
}

TEST(GenericEditorTest, RejectsMalformedSpecifications) {
    // Action
    ControlSpecification* parsed1 = ControlSpecification::parse("double");
    ControlSpecification* parsed2 = ControlSpecification::parse("double;radius;0, 1");
    ControlSpecification* parsed3 = ControlSpecification::parse("double;radius;(1, 0)");
    ControlSpecification* parsed4 = ControlSpecification::parse("double;radius;(a, 1)");

    // Assert
    EXPECT_EQ(nullptr, parsed1);
    EXPECT_EQ(nullptr, parsed2);
    EXPECT_EQ(nullptr, parsed3);
    EXPECT_EQ(nullptr, parsed4);
}

TEST(GenericEditorTest, EditsSphereRadiusThroughAccessors) {
    // 1. Arrange
    Sphere sphere(1.0);
    RecordingEditor editor;
    CountingListener listener;
    editor.setListener(&listener);

    editor.build(&sphere);

    // Action
    const java::ArrayList<java::String> actualList = list("Radius=1.0");

    // Assert
    EXPECT_TRUE(actualList.equals(editor.controls));

    // Action
    const bool updated1 = editor.updateValue(editor.at(0), "2.5");

    // Assert
    EXPECT_TRUE(updated1);
    EXPECT_DOUBLE_EQ(2.5, sphere.getRadius());
    EXPECT_DOUBLE_EQ(6.25, sphere.getRadiusSquared());
    EXPECT_EQ(1u, listener.changed.size());
    EXPECT_FALSE(editor.hasMessage);

    // Action
    const bool updated2 = editor.updateValue(editor.at(0), "0");
    const bool updated3 = editor.updateValue(editor.at(0), "-3");
    const bool updated4 = editor.updateValue(editor.at(0), "abc");

    // Assert
    EXPECT_FALSE(updated2);
    EXPECT_FALSE(updated3);
    EXPECT_FALSE(updated4);
    EXPECT_DOUBLE_EQ(2.5, sphere.getRadius());
    EXPECT_EQ(1u, listener.changed.size());
    EXPECT_TRUE(editor.hasMessage);
}

TEST(GenericEditorTest, EditsConeAttributesThroughAccessors) {
    // 1. Arrange
    Cone cone(1.0, 0.0, 2.0);
    RecordingEditor editor;

    editor.build(&cone);
    const ControlSpecification *bottom = editor.at(0);
    const ControlSpecification *top = editor.at(1);
    const ControlSpecification *height = editor.at(2);

    // Action
    const java::ArrayList<java::String> actualList =
        list("BottomRadius=1.0", "TopRadius=0.0", "Height=2.0");

    // Assert
    EXPECT_TRUE(actualList.equals(editor.controls));

    // Action
    const bool updated1 = editor.updateValue(bottom, "0");
    const bool updated2 = editor.updateValue(top, "0");
    const bool updated3 = editor.updateValue(top, "0.5");
    const bool updated4 = editor.updateValue(height, "0");
    const bool updated5 = editor.updateValue(height, "3");

    // Assert
    EXPECT_FALSE(updated1);
    EXPECT_TRUE(updated2);
    EXPECT_TRUE(updated3);
    EXPECT_FALSE(updated4);
    EXPECT_TRUE(updated5);
    EXPECT_DOUBLE_EQ(1.0, cone.getBottomRadius());
    EXPECT_DOUBLE_EQ(0.5, cone.getTopRadius());
    EXPECT_DOUBLE_EQ(3.0, cone.getHeight());
}

TEST(GenericEditorTest, EditsEveryAccessorType) {
    // 1. Arrange
    Counters counters;
    RecordingEditor editor;

    editor.build(&counters);

    // Action
    const java::ArrayList<java::String> actualList1 = list("Count=1", "Total=10", "Ratio=0.1");
    const java::ArrayList<java::String> actualList2 =
        list("Count=7", "Total=-9000000000", "Ratio=0.25");

    // Assert
    EXPECT_TRUE(actualList1.equals(editor.controls));

    // Action
    const bool updated1 = editor.updateValue(editor.at(0), " 7 ");
    const bool updated2 = editor.updateValue(editor.at(0), "11");
    const java::String outOfInterval = editor.message;
    const bool updated3 = editor.updateValue(editor.at(0), "2.5");
    const java::String notAnInt = editor.message;
    const bool updated4 = editor.updateValue(editor.at(1), "-9000000000");
    const bool updated5 = editor.updateValue(editor.at(2), "0.25");
    const bool updated6 = editor.updateValue(editor.at(2), "2");

    // Assert
    EXPECT_TRUE(updated1);
    EXPECT_FALSE(updated2);
    EXPECT_STREQ("Count must be in [1, 10].", outOfInterval.c_str());
    EXPECT_FALSE(updated3);
    EXPECT_STREQ("Count: \"2.5\" is not a valid int.", notAnInt.c_str());
    EXPECT_TRUE(updated4);
    EXPECT_TRUE(updated5);
    EXPECT_FALSE(updated6);
    EXPECT_EQ(7, counters.getCount());
    EXPECT_EQ(-9000000000LL, counters.getTotal());
    EXPECT_FLOAT_EQ(0.25f, counters.getRatio());
    EXPECT_TRUE(actualList2.equals(editor.controls));
}

TEST(GenericEditorTest, CopiedEntitiesKeepTheirAccessors) {
    // 1. Arrange
    Sphere original(1.0);
    Sphere copy(original);
    copy.setRadius(3.0);
    RecordingEditor editor;

    editor.build(&copy);

    // Action
    const java::ArrayList<java::String> actualList = list("Radius=3.0");

    // Assert
    EXPECT_TRUE(actualList.equals(editor.controls));

    // Action
    const bool updated = editor.updateValue(editor.at(0), "4");

    // Assert
    EXPECT_TRUE(updated);
    EXPECT_DOUBLE_EQ(4.0, copy.getRadius());
    EXPECT_DOUBLE_EQ(1.0, original.getRadius());
}

TEST(GenericEditorTest, RefreshesControlsWhenEntityIsUpdated) {
    // 1. Arrange
    Sphere sphere(1.0);
    RecordingEditor editor;
    editor.build(&sphere);

    // A change made by another tool, announced with update()
    sphere.setRadius(4.0);
    sphere.update();

    // Action
    const java::ArrayList<java::String> actualList = list("Radius=4.0");

    // Assert
    EXPECT_TRUE(actualList.equals(editor.controls));
}

TEST(GenericEditorTest, ClearsControlsWhenEntityIsDisposed) {
    // 1. Arrange
    Sphere sphere(1.0);
    RecordingEditor editor;
    editor.build(&sphere);

    sphere.dispose();

    // Action
    ControlSpecification *radius = ControlSpecification::parse(
        "double;radius;(0, INFINITE)");

    // Assert
    EXPECT_TRUE(editor.isEntityDeleted());
    EXPECT_EQ(nullptr, editor.getEntity());
    EXPECT_TRUE(editor.controls.isEmpty());
    EXPECT_STREQ("Entity deleted (Sphere).", editor.clearedMessage.c_str());

    // Action
    const bool updated = editor.updateValue(radius, "2");

    // Assert
    EXPECT_FALSE(updated);
    delete radius;
}

TEST(GenericEditorTest, ClearsControlsWhenEntityIsDestroyed) {
    // 1. Arrange
    RecordingEditor editor;

    // Action
    {
        Cone cone(1.0, 0.0, 2.0);
        editor.build(&cone);
    }

    // Assert
    EXPECT_TRUE(editor.isEntityDeleted());
    EXPECT_STREQ("Entity deleted (Cone).", editor.clearedMessage.c_str());
}

TEST(GenericEditorTest, StopsListeningToPreviousEntity) {
    // 1. Arrange
    Sphere first(1.0);
    Sphere second(2.0);
    RecordingEditor editor;
    editor.build(&first);
    editor.build(&second);

    first.dispose();

    // Action
    const java::ArrayList<java::String> actualList = list("Radius=2.0");

    // Assert
    EXPECT_FALSE(editor.isEntityDeleted());
    EXPECT_TRUE(actualList.equals(editor.controls));
}

TEST(GenericEditorTest, ReportsEntitiesWithoutSpecifications) {
    // 1. Arrange
    RecordingEditor editor;
    Entity entity;

    // Action
    editor.build(&entity);

    // Assert
    EXPECT_TRUE(editor.controls.isEmpty());
    EXPECT_TRUE(editor.hasMessage);
}

TEST(GenericEditorTest, RejectsMoreMalformedSpecifications) {
    // Action
    // C++ port note: a string is a value, so the null specification of Java
    // is not parsed here
    ControlSpecification* fourParts = ControlSpecification::parse("double;radius;[0, 1];x");
    ControlSpecification* emptyType = ControlSpecification::parse(" ;radius");
    ControlSpecification* emptyName = ControlSpecification::parse("double; ;[0, 1]");
    ControlSpecification* oneLimit = ControlSpecification::parse("double;radius;(0)");
    ControlSpecification* threeLimits = ControlSpecification::parse("double;radius;[0, 1, 2]");

    // Assert
    EXPECT_EQ(nullptr, fourParts);
    EXPECT_EQ(nullptr, emptyType);
    EXPECT_EQ(nullptr, emptyName);
    EXPECT_EQ(nullptr, oneLimit);
    EXPECT_EQ(nullptr, threeLimits);
}

TEST(GenericEditorTest, AcceptsNegativeInfinityAndRejectsNotANumber) {
    // Action
    ControlSpecification *below = ControlSpecification::parse(
        "double;offset;[-INFINITE, 0]");
    ControlSpecification *above = ControlSpecification::parse(
        "double;offset;(0, +INFINITE)");
    ControlSpecification *unbounded = ControlSpecification::parse(
        "double;offset;");

    // Assert
    ASSERT_NE(nullptr, below);
    EXPECT_STREQ("[-INFINITE, 0]", below->getIntervalText().c_str());
    EXPECT_TRUE(below->contains(-1e300));
    EXPECT_TRUE(below->contains(0));
    EXPECT_FALSE(below->contains(1));
    EXPECT_FALSE(below->contains(std::nan("")));
    delete below;
    ASSERT_NE(nullptr, above);
    EXPECT_TRUE(above->contains(1e300));
    delete above;
    ASSERT_NE(nullptr, unbounded);
    EXPECT_STREQ("", unbounded->getIntervalText().c_str());
    EXPECT_FALSE(unbounded->contains(std::nan("")));
    delete unbounded;
}

TEST(GenericEditorTest, BuildsAnEmptyEditorForANullEntity) {
    // 1. Arrange
    RecordingEditor editor;

    // Action
    editor.build(nullptr);

    // Assert
    EXPECT_TRUE(editor.controls.isEmpty());
    EXPECT_STREQ("No object to edit.", editor.message.c_str());
    EXPECT_EQ(nullptr, editor.getEntity());
}

TEST(GenericEditorTest, ReportsAttributesThatCannotBeChanged) {
    // 1. Arrange
    Sphere sphere(1.0);
    RecordingEditor editor;
    editor.build(&sphere);
    ControlSpecification *mass = ControlSpecification::parse("double;mass;[0, 10]");

    // Action
    // C++ port note: the text is a value, so the null text of Java is not
    // tried here
    const bool withoutSetter = editor.updateValue(mass, "1");
    const java::String message = editor.message;
    const bool withoutSpecification = editor.updateValue(nullptr, "1");

    // Assert
    EXPECT_FALSE(withoutSetter);
    EXPECT_STREQ("Mass cannot be changed.", message.c_str());
    EXPECT_FALSE(withoutSpecification);
    EXPECT_DOUBLE_EQ(1.0, sphere.getRadius());
    delete mass;
}

TEST(GenericEditorTest, IgnoresEventsOfOtherEntities) {
    // 1. Arrange
    Sphere sphere(1.0);
    Sphere other(2.0);
    RecordingEditor editor;
    editor.build(&sphere);

    // Action
    // C++ port note: events are passed by reference, so the null event of
    // Java is not sent here
    editor.notifyEntityEvent(EntityEvent(&other, EntityEvent::DELETED));

    // Assert
    EXPECT_FALSE(editor.isEntityDeleted());
    EXPECT_EQ(&sphere, editor.getEntity());
    EXPECT_TRUE(list("Radius=1.0").equals(editor.controls));
}
