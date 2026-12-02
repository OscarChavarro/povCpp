#ifndef __SYSTEM_PROPERTIES__
#define __SYSTEM_PROPERTIES__

/**
Java system properties given on the command line of a C++ program, as the
`java -Dkey=value` options of the Java launcher.
*/
class SystemProperties {
  public:
    /**
    Sets (with `java::System::setProperty`) the system properties given as
    `-Dkey=value` (or `-Dkey`, which means `true`) command line arguments;
    the others are ignored.
    @param argc number of arguments
    @param argv arguments
    */
    static void setFromArguments(int argc, char* argv[]);

  private:
    SystemProperties();
};

#endif
