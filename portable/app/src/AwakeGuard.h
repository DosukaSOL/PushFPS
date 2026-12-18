// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL and the PushFPS contributors. Part of PushFPS, a modified version of Veyra.
#pragma once

#include <QObject>
#include <QString>

namespace pushfps {
// Keeps the screen on and the computer awake while a picture plays, as the Windows build's
// PlaybackPowerGuard does (SetThreadExecutionState with ES_DISPLAY_REQUIRED | ES_SYSTEM_REQUIRED): someone
// playing with a controller touches neither mouse nor keyboard, and the desktop dimmed the screen for
// inactivity. Released when the picture stops, so an idle PushFPS sleeps like any other program.
// Linux: org.freedesktop.ScreenSaver (KDE, Xfce and others; KDE shows it under PushFPS's name), else the
// desktop portal's Inhibit for idle and suspend (GNOME); both end by themselves if PushFPS ends. KDE
// registers one about 5 s after it is asked for. macOS: an IOKit assertion
// that keeps the display from sleeping. Every D-Bus call is asynchronous: a desktop that does not answer
// never holds the interface. Only called on the GUI thread.
class AwakeGuard : public QObject {
public:
    explicit AwakeGuard(QObject* parent = nullptr);
    ~AwakeGuard() override;
    void update(bool playing);
    bool held() const;

private:
    void acquire();
    void release();
    void say(const char* what);
    bool wanted_ = false;
    bool pending_ = false;    // a request is on its way (Linux)
    QString portalHandle_;    // the portal's request object, closed to release
    quint32 cookie_ = 0;      // org.freedesktop.ScreenSaver's cookie
    bool cookieHeld_ = false;
    quint32 macAssertion_ = 0;  // IOPMAssertionID
};
}  // namespace pushfps
