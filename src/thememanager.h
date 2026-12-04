#pragma once

#include <QObject>
#include <QColor>
#include <QString>
#include <QJsonObject>

class QEvent;

class ThemeManager : public QObject
{
    Q_OBJECT

public:
    enum class ThemeMode {
        System,
        Light,
        Dark
    };
    Q_ENUM(ThemeMode)

    explicit ThemeManager(QObject *parent = nullptr);

    bool loadTheme(const QString &filePath);

    ThemeMode mode() const;
    bool setMode(ThemeMode mode);

    QColor windowBackground() const;
    QColor surfaceBackground() const;
    QColor textColor() const;
    QColor titleText() const;
    QColor artistText() const;
    QColor albumText() const;

    // Getter temporanei di compatibilità
    QColor primaryText() const;
    QColor secondaryText() const;
    QColor accent() const;
    QColor border() const;

signals:
    void themeChanged();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    struct ThemeColors {
        QColor windowBackground;
        QColor surfaceBackground;
        QColor textColor;
        QColor titleText;
        QColor artistText;
        QColor albumText;
        QColor accent;
        QColor border;
    };

    ThemeMode m_mode = ThemeMode::System;

    ThemeColors m_lightTheme;
    ThemeColors m_darkTheme;

    bool loadColors(
        const QJsonObject &object,
        ThemeColors &colors
    ) const;

    const ThemeColors &activeTheme() const;
    ThemeColors systemTheme() const;
};
