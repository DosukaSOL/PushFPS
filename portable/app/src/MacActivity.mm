// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL and the PushFPS contributors. Part of PushFPS, a modified version of Veyra.
// Compiled with ARC (-fobjc-arc): the static strong reference keeps the activity for the program's lifetime.
#import <Foundation/Foundation.h>
#include <IOKit/pwr_mgt/IOPMLib.h>

#include "MacActivity.h"

namespace pushfps {

void keepTimingPrecise() {
    static id<NSObject> activity = [[NSProcessInfo processInfo]
        beginActivityWithOptions:(NSActivityUserInitiatedAllowingIdleSystemSleep | NSActivityLatencyCritical)
                          reason:@"Live video from a capture card"];
    (void)activity;
}

// AwakeGuard.cpp: the display kept on while a picture plays (the activity above allows idle sleep).
bool macKeepDisplayAwake(unsigned int& assertion) {
    IOPMAssertionID id = kIOPMNullAssertionID;
    const IOReturn r = IOPMAssertionCreateWithName(kIOPMAssertionTypePreventUserIdleDisplaySleep, kIOPMAssertionLevelOn,
                                                   CFSTR("Showing live video from a capture card"), &id);
    if (r != kIOReturnSuccess) return false;
    assertion = id;
    return true;
}

void macLetDisplaySleep(unsigned int& assertion) {
    if (assertion != kIOPMNullAssertionID) IOPMAssertionRelease(assertion);
    assertion = kIOPMNullAssertionID;
}

}  // namespace pushfps
