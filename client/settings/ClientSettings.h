#ifndef CLIENT_SETTINGS_H
#define CLIENT_SETTINGS_H
#pragma once

#include <QSettings>
#include <QString>
#include <QStringList>

// Único punto de acceso a la configuración persistida por el cliente.
// Las claves se mantienen idénticas: cambiarlas dejaría de leer partidas y preferencias guardadas.
class ClientSettings {
public:
    static QStringList knownGameCodes() {
        QSettings settings = instance();
        return settings.value(QLatin1String("known_games")).toStringList();
    }

    static void rememberGameCode(const QString& code) {
        if (code.isEmpty()) {
            return;
        }
        QSettings settings = instance();
        QStringList codes = knownGameCodes();
        if (!codes.contains(code)) {
            codes.append(code);
            settings.setValue(QLatin1String("known_games"), codes);
        }
    }

    static void rememberServer(const QString& host, const QString& port) {
        QSettings settings = instance();
        settings.setValue(QLatin1String("server_host"), host);
        settings.setValue(QLatin1String("server_port"), port);
    }

    static int musicVolume(int fallback) {
        return instance().value(QLatin1String("music_volume"), fallback).toInt();
    }

    static int soundVolume(int fallback) {
        return instance().value(QLatin1String("sound_volume"), fallback).toInt();
    }

    static void setMusicVolume(int value) {
        instance().setValue(QLatin1String("music_volume"), value);
    }

    static void setSoundVolume(int value) {
        instance().setValue(QLatin1String("sound_volume"), value);
    }

    static bool fullscreen() {
        return instance().value(QLatin1String("fullscreen"), true).toBool();
    }

    static void setFullscreen(bool value) {
        instance().setValue(QLatin1String("fullscreen"), value);
    }

    static QString sessionToken(const QString& code) {
        return instance().value(QLatin1String("session/") + code, QString()).toString();
    }

    static void setSessionToken(const QString& code, const QString& token) {
        instance().setValue(QLatin1String("session/") + code, token);
    }

    static bool isOwner(const QString& code) {
        return instance().value(QLatin1String("owner/") + code, false).toBool();
    }

    static void setOwner(const QString& code, bool owner) {
        instance().setValue(QLatin1String("owner/") + code, owner);
    }

    static QString playerName(const QString& code) {
        return instance().value(QLatin1String("playerName/") + code, QString()).toString();
    }

    static void setPlayerName(const QString& code, const QString& name) {
        instance().setValue(QLatin1String("playerName/") + code, name);
    }

    static QStringList appearance(const QString& code) {
        return instance().value(QLatin1String("appearance/") + code).toStringList();
    }

    static void setAppearance(const QString& code, const QStringList& appearanceList) {
        instance().setValue(QLatin1String("appearance/") + code, appearanceList);
    }

private:
    static QSettings instance() {
        return QSettings(QStringLiteral("StardewValley"), QStringLiteral("TP"));
    }
};

#endif  // CLIENT_SETTINGS_H
