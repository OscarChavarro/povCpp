#ifndef __JAVA_VOID__
#define __JAVA_VOID__

namespace java {

/**
Emulation of `java.lang.Void`: it has no instances, so a `Void*` is always
null, as the `Void` results of Java (`Callable<Void*>` returns nullptr).
*/
class Void {
  private:
    Void();
};

}

#endif
