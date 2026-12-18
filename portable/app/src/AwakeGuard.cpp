// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 DosukaSOL and the PushFPS contributors. Part of PushFPS, a modified version of Veyra.
#include "AwakeGuard.h"

#include <cstdio>

#if defined(PUSHFPS_AWAKE_DBUS)
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QVariantMap>
#endif

#if defined(__APPLE__)
namespace pushfps {
bool macKeepDisplayAwake(quint32& assertion);  // MacActivity.mm
void macLetDisplaySleep(quint32& assertion);
}
#endif

namespace pushfps {

namespace {
#if defined(PUSHFPS_AWAKE_DBUS)
const QString kReason = QStringLiteral("Showing live video from a capture card");
const QString kPortal = QStringLiteral("org.freedesktop.portal.Desktop");
const QString kSaver = QStringLiteral("org.freedesktop.ScreenSaver");
constexpr quint32 kSuspend = 4, kIdle = 8;  // the portal's flags
#endif
}  // namespace

AwakeGuard::AwakeGuard(QObject* parent) : QObject(parent) {}

AwakeGuard::~AwakeGuard() {
    wanted_ = false;
    release();  // a request still on its way ends with PushFPS's connection to the bus
}

bool AwakeGuard::held() const { return !portalHandle_.isEmpty() || cookieHeld_ || macAssertion_ != 0; }

void AwakeGuard::say(const char* what) { std::fprintf(stderr, "[awake] %s\n", what); }

void AwakeGuard::update(bool playing) {
    if (playing == wanted_) return;
    wanted_ = playing;
    if (playing) acquire();
    else release();
}

void AwakeGuard::acquire() {
    if (held() || pending_) return;
#if defined(__APPLE__)
    if (macKeepDisplayAwake(macAssertion_)) say("screen kept on while the picture plays");
    else say("could not keep the screen on (IOKit refused)");
#elif defined(PUSHFPS_AWAKE_DBUS)
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) { say("could not keep the screen on: no session bus"); return; }
    // org.freedesktop.ScreenSaver first: KDE lists it under PushFPS's name (the portal's under no name for a
    // program outside a sandbox); the portal for the desktops that have no such service, GNOME among them.
    auto portal = [this, bus] {
        QDBusMessage m = QDBusMessage::createMethodCall(kPortal, QStringLiteral("/org/freedesktop/portal/desktop"),
                                                        QStringLiteral("org.freedesktop.portal.Inhibit"),
                                                        QStringLiteral("Inhibit"));
        m << QString() << (kIdle | kSuspend) << QVariantMap{{QStringLiteral("reason"), kReason}};
        pending_ = true;
        auto* w = new QDBusPendingCallWatcher(bus.asyncCall(m), this);
        connect(w, &QDBusPendingCallWatcher::finished, this, [this](QDBusPendingCallWatcher* w) {
            w->deleteLater();
            pending_ = false;
            QDBusPendingReply<QDBusObjectPath> r = *w;
            if (r.isError()) { say("could not keep the screen on: neither the screen saver nor the portal answered"); return; }
            portalHandle_ = r.value().path();
            say("screen kept on while the picture plays (portal)");
            if (!wanted_) release();
        });
    };
    QDBusMessage m = QDBusMessage::createMethodCall(kSaver, QStringLiteral("/org/freedesktop/ScreenSaver"), kSaver,
                                                    QStringLiteral("Inhibit"));
    m << QStringLiteral("PushFPS") << kReason;
    pending_ = true;
    auto* w = new QDBusPendingCallWatcher(bus.asyncCall(m), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, portal](QDBusPendingCallWatcher* w) {
        w->deleteLater();
        pending_ = false;
        QDBusPendingReply<quint32> r = *w;
        if (r.isError()) {
            if (wanted_) portal();
            return;
        }
        cookie_ = r.value();
        cookieHeld_ = true;
        say("screen kept on while the picture plays (screen saver)");
        if (!wanted_) release();
    });
#endif
}

void AwakeGuard::release() {
#if defined(__APPLE__)
    if (macAssertion_ != 0) { macLetDisplaySleep(macAssertion_); say("screen may sleep again"); }
#elif defined(PUSHFPS_AWAKE_DBUS)
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!portalHandle_.isEmpty()) {
        bus.call(QDBusMessage::createMethodCall(kPortal, portalHandle_, QStringLiteral("org.freedesktop.portal.Request"),
                                                QStringLiteral("Close")), QDBus::NoBlock);
        portalHandle_.clear();
        say("screen may sleep again");
    }
    if (cookieHeld_) {
        QDBusMessage m = QDBusMessage::createMethodCall(kSaver, QStringLiteral("/org/freedesktop/ScreenSaver"), kSaver,
                                                        QStringLiteral("UnInhibit"));
        m << cookie_;
        bus.call(m, QDBus::NoBlock);
        cookieHeld_ = false;
        say("screen may sleep again");
    }
#endif
}

}  // namespace pushfps
