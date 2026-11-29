#pragma once

#ifdef __APPLE__
#include <AvailabilityMacros.h>
#include <IOKit/IOKitLib.h>

// kIOMasterPortDefault was renamed kIOMainPortDefault in macOS 12.
#if defined(MAC_OS_VERSION_12_0) && MAC_OS_X_VERSION_MAX_ALLOWED >= MAC_OS_VERSION_12_0
  #define GPULITE_IOKIT_PORT kIOMainPortDefault
#else
  #define GPULITE_IOKIT_PORT kIOMasterPortDefault
#endif
#endif
