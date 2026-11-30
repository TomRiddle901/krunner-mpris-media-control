
#pragma once

#include <QMainWindow>
#include <QIcon>
#include <QTimer>
#include <QVariantMap>

class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QSystemTrayIcon;
class QEvent;

class MediaController : public QMainWindow
{
    Q_OBJECT
    Q_CLASSINFO(
        "D-Bus Interface",
        "org.MprisMediaController.standalone")

public:
    explicit MediaController(QWidget *parent = nullptr);

public Q_SLOTS:
    Q_SCRIPTABLE
    void toggleVisibility();

protected:
    bool event(QEvent *event) override;

private:
    void refreshPlayers();
    void refreshCurrentPlayer();
    void updatePlayerView();

    void callPlayer(const QString &method);
    void adjustVolume(double offset);
    void setPlayerVolume(double volume);
    void toggleMute();
    void seekBy(qint64 offset);
    void seekTo(int position);

    QString currentService() const;
    QString formatTime(qint64 microseconds) const;

    void showController();
    void updateArtwork(const QVariantMap &data);

    QString technicalMetadata(const QVariantMap &data) const;
    QIcon playerIcon(const QString &service) const;

    QComboBox *m_playerSelector = nullptr;

    QLabel *m_titleLabel = nullptr;
    QLabel *m_artistLabel = nullptr;
    QLabel *m_technicalLabel = nullptr;
    QLabel *m_artworkLabel = nullptr;
    QLabel *m_timeLabel = nullptr;
    QLabel *m_volumeLabel = nullptr;

    QSlider *m_positionSlider = nullptr;
    QSlider *m_volumeSlider = nullptr;

    QPushButton *m_previousButton = nullptr;
    QPushButton *m_playPauseButton = nullptr;
    QPushButton *m_nextButton = nullptr;
    QPushButton *m_rewindButton = nullptr;
    QPushButton *m_fastForwardButton = nullptr;
    QPushButton *m_muteButton = nullptr;
    QPushButton *m_refreshButton = nullptr;

    QSystemTrayIcon *m_trayIcon = nullptr;
    QTimer *m_refreshTimer = nullptr;
    QTimer *m_fastSeekTimer = nullptr;

    bool m_updatingSlider = false;
    bool m_updatingVolume = false;
    bool m_fastSeekTriggered = false;

    qint64 m_fastSeekOffset = 0;
    double m_previousVolume = 1.0;

    QString m_lastArtworkUrl;
};