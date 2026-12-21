#ifndef __WRL_EXPORT_CONFIGURATION__
#define __WRL_EXPORT_CONFIGURATION__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
Options of `WrlSceneExporter` and of the text it gives to `WriterWrl`.
*/
class WrlExportConfiguration {
  private:
    int significantDigits;
    bool zUpToYUp;
    bool omittingDefaults;
    java::String title;
    java::ArrayList<java::String> info;
    java::ArrayList<java::String> navigationTypes;
    bool headlight;

  public:
    /**
    Shortest numbers, Z up scenes written Y up, defaults omitted, no
    WorldInfo and no NavigationInfo
    */
    WrlExportConfiguration();

    /// 0 for the shortest text that reads back as the same number, else 1 to 17
    int getSignificantDigits() const;
    void setSignificantDigits(int digits);

    /**
    True to write a VITRAL scene (Z up) as VRML expects it (Y up): the
    inverse of the rotation that `WrlSceneImporter` applies
    */
    bool isZUpToYUp() const;
    void setZUpToYUp(bool convert);

    /// True to leave out the fields whose value is their default
    bool isOmittingDefaults() const;
    void setOmittingDefaults(bool omitting);

    /// WorldInfo is written when the title or the info is not empty
    const java::String &getTitle() const;
    void setTitle(const java::String &text);
    const java::ArrayList<java::String> &getInfo() const;
    void setInfo(const java::ArrayList<java::String> &lines);

    /// NavigationInfo is written when its types are not empty
    const java::ArrayList<java::String> &getNavigationTypes() const;
    void setNavigationTypes(const java::ArrayList<java::String> &types);
    bool isHeadlight() const;
    void setHeadlight(bool on);
};

#endif
