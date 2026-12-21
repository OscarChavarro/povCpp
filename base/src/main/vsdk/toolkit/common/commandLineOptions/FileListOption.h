#ifndef __FILE_LIST_OPTION__
#define __FILE_LIST_OPTION__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOption.h"

/**
An option that names a file and can be given several times: each one adds a
file (`--overlay a.png --overlay b.png`), in the order given. The default is
the empty list. `--print-configuration` writes the option once per file.
With `takeFilesUntilNextOption`, each time takes also the files that follow
(`--overlay a.png b.png`), and they are written after one option.
*/
class FileListOption : public CommandLineOption {
  private:
    java::ArrayList<java::String> files;
    bool openEnded;

  protected:
    bool parseValues(const java::String *values, CommandLineDiagnostics &diagnostics) override;

  public:
    FileListOption(const char *name, const char *description);

    void takeFilesUntilNextOption();

    int getValueListSize() const;
    const java::String &getValueAt(int index) const;

    bool isOpenEnded() const override;
    bool hasValue() const override;
    void appendDefaultValue(java::StringBuilder &out) const override;
    void appendCurrentValue(java::StringBuilder &out) const override;
    int getOccurrenceCount() const override;
    void appendOccurrence(int index, java::StringBuilder &out) const override;
    void appendHelpDetails(java::StringBuilder &out, const java::String &indent, bool markdown) const override;
};

#endif
