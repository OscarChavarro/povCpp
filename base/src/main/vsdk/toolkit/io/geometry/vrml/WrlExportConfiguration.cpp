#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/WrlExportConfiguration.h"

WrlExportConfiguration::WrlExportConfiguration():
    significantDigits(0),
    zUpToYUp(true),
    omittingDefaults(true),
    title(),
    info(),
    navigationTypes(),
    headlight(true)
{
}

int
WrlExportConfiguration::getSignificantDigits() const
{
    return significantDigits;
}

void
WrlExportConfiguration::setSignificantDigits(int digits)
{
    significantDigits = digits;
}

bool
WrlExportConfiguration::isZUpToYUp() const
{
    return zUpToYUp;
}

void
WrlExportConfiguration::setZUpToYUp(bool convert)
{
    zUpToYUp = convert;
}

bool
WrlExportConfiguration::isOmittingDefaults() const
{
    return omittingDefaults;
}

void
WrlExportConfiguration::setOmittingDefaults(bool omitting)
{
    omittingDefaults = omitting;
}

const java::String &
WrlExportConfiguration::getTitle() const
{
    return title;
}

void
WrlExportConfiguration::setTitle(const java::String &text)
{
    title = text;
}

const java::ArrayList<java::String> &
WrlExportConfiguration::getInfo() const
{
    return info;
}

void
WrlExportConfiguration::setInfo(const java::ArrayList<java::String> &lines)
{
    info = lines;
}

const java::ArrayList<java::String> &
WrlExportConfiguration::getNavigationTypes() const
{
    return navigationTypes;
}

void
WrlExportConfiguration::setNavigationTypes(const java::ArrayList<java::String> &types)
{
    navigationTypes = types;
}

bool
WrlExportConfiguration::isHeadlight() const
{
    return headlight;
}

void
WrlExportConfiguration::setHeadlight(bool on)
{
    headlight = on;
}
