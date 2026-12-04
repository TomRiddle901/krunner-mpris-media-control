#include "thememanager.h"

#include <QApplication>
#include <QEvent>
#include <QPalette>

#include <QDebug>
#include <QFile>
#include <QJsonDocument>
#include <QJsonParseError>
#include <QJsonValue>
#include <QStringList>

ThemeManager::ThemeManager(QObject *parent)
    : QObject(parent)
{
    qApp->installEventFilter(this);
}

bool ThemeManager::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == qApp &&
        event->type() == QEvent::ApplicationPaletteChange &&
        m_mode == ThemeMode::System) {
        emit themeChanged();
    }

    return QObject::eventFilter(watched, event);
}

bool ThemeManager::loadTheme(const QString &filePath)
{
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Impossibile aprire il file del tema:"
                   << filePath;
        return false;
    }

    const QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    const QJsonDocument document =
        QJsonDocument::fromJson(data, &parseError);

    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "Errore nel JSON del tema:"
                   << parseError.errorString();
        return false;
    }

    if (!document.isObject()) {
        qWarning() << "Il JSON del tema deve contenere un oggetto.";
        return false;
    }

    const QJsonObject root = document.object();

    const QJsonValue modeValue = root.value("mode");
    const QJsonValue themesValue = root.value("themes");

    if (!modeValue.isString() || !themesValue.isObject()) {
        qWarning() << "Struttura del JSON del tema non valida.";
        return false;
    }

    const QJsonObject themes = themesValue.toObject();

    ThemeColors lightTheme;
    ThemeColors darkTheme;

    if (!loadColors(themes.value("light").toObject(), lightTheme) ||
        !loadColors(themes.value("dark").toObject(), darkTheme)) {
        qWarning() << "Configurazione dei colori non valida.";
        return false;
    }

    const QString modeString = modeValue.toString();

    ThemeMode newMode;

    if (modeString == "system") {
        newMode = ThemeMode::System;
    } else if (modeString == "light") {
        newMode = ThemeMode::Light;
    } else if (modeString == "dark") {
        newMode = ThemeMode::Dark;
    } else {
        qWarning() << "Modalità del tema sconosciuta:"
                   << modeString;
        return false;
    }

    m_lightTheme = lightTheme;
    m_darkTheme = darkTheme;
    m_mode = newMode;

    emit themeChanged();

    return true;
}

bool ThemeManager::loadColors(
    const QJsonObject &object,
    ThemeColors &colors
) const
{
    const QStringList keys = {
        "windowBackground",
        "surfaceBackground",
        "textColor",
        "titleText",
        "artistText",
        "albumText",
        "accent",
        "border"
    };

    for (const QString &key : keys) {
        const QJsonValue value = object.value(key);

        if (!value.isString()) {
            qWarning() << "Colore mancante o non testuale:" << key;
            return false;
        }

        const QColor color(value.toString());

        if (!color.isValid()) {
            qWarning() << "Colore non valido:" << key
                       << value.toString();
            return false;
        }
    }

    colors.windowBackground =
        QColor(object.value("windowBackground").toString());

    colors.surfaceBackground =
        QColor(object.value("surfaceBackground").toString());

    colors.textColor =
        QColor(object.value("textColor").toString());

    colors.titleText =
        QColor(object.value("titleText").toString());

    colors.artistText =
        QColor(object.value("artistText").toString());

    colors.albumText =
        QColor(object.value("albumText").toString());

    colors.accent =
        QColor(object.value("accent").toString());

    colors.border =
        QColor(object.value("border").toString());

    return true;
}

ThemeManager::ThemeMode ThemeManager::mode() const
{
    return m_mode;
}

bool ThemeManager::setMode(ThemeMode mode)
{
    if (m_mode == mode)
        return false;

    m_mode = mode;

    emit themeChanged();

    return true;
}

const ThemeManager::ThemeColors &ThemeManager::activeTheme() const
{
    if (m_mode == ThemeMode::Dark)
        return m_darkTheme;

    return m_lightTheme;
}

ThemeManager::ThemeColors ThemeManager::systemTheme() const
{
    const QPalette palette = QApplication::palette();

    ThemeColors colors;

    colors.windowBackground =
        palette.color(QPalette::Window);

    colors.surfaceBackground =
        palette.color(QPalette::Button);

    colors.textColor =
        palette.color(QPalette::WindowText);

    colors.titleText =
        palette.color(QPalette::WindowText);

    colors.artistText =
        palette.color(QPalette::WindowText);

    colors.albumText =
        palette.color(QPalette::WindowText);

    colors.accent =
        palette.color(QPalette::Highlight);

    colors.border =
        palette.color(QPalette::Mid);

    return colors;
}

QColor ThemeManager::windowBackground() const
{
    return m_mode == ThemeMode::System
        ? systemTheme().windowBackground
        : activeTheme().windowBackground;
}

QColor ThemeManager::surfaceBackground() const
{
    return m_mode == ThemeMode::System
        ? systemTheme().surfaceBackground
        : activeTheme().surfaceBackground;
}

QColor ThemeManager::textColor() const
{
    return m_mode == ThemeMode::System
        ? systemTheme().textColor
        : activeTheme().textColor;
}

QColor ThemeManager::titleText() const
{
    return m_mode == ThemeMode::System
        ? systemTheme().titleText
        : activeTheme().titleText;
}

QColor ThemeManager::artistText() const
{
    return m_mode == ThemeMode::System
        ? systemTheme().artistText
        : activeTheme().artistText;
}

QColor ThemeManager::albumText() const
{
    return m_mode == ThemeMode::System
        ? systemTheme().albumText
        : activeTheme().albumText;
}

QColor ThemeManager::primaryText() const
{
    return textColor();
}

QColor ThemeManager::secondaryText() const
{
    return textColor();
}

QColor ThemeManager::accent() const
{
    return m_mode == ThemeMode::System
        ? systemTheme().accent
        : activeTheme().accent;
}

QColor ThemeManager::border() const
{
    return m_mode == ThemeMode::System
        ? systemTheme().border
        : activeTheme().border;
}