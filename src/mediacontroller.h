#pragma once

#include <QIcon>
#include <QMainWindow>
#include <QPoint>
#include <QTimer>
#include <QVariantMap>

class QComboBox;
class QAction;
class QEvent;
class QLabel;
class QMouseEvent;
class QMenu;
class QPushButton;
class QSlider;
class QSystemTrayIcon;
class ThemeManager;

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
    void changeEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void refreshPlayers();
    void refreshCurrentPlayer();
    void updatePlayerView();
    void applyThemeStyles();
    void applyDynamicIcons();
    void updateSelectorStyle(bool multiplePlayers);
    void updateStatusBadge(const QString &status, bool hasPlayer);

    void callPlayer(const QString &method);
    void adjustVolume(double offset);
    void setPlayerVolume(double volume);
    void toggleMute();
    void toggleShuffle();
    void cycleRepeatMode();
    void updatePlaybackModes();
    void seekBy(qint64 offset);
    void seekTo(int position);

    QString currentService() const;
    QString formatTime(qint64 microseconds) const;

    void showController();
    void updateArtwork(const QVariantMap &data);

    QString technicalMetadata(const QVariantMap &data) const;
    QIcon playerIcon(const QString &service) const;

    QComboBox *m_playerSelector = nullptr;
    QLabel *m_statusBadge = nullptr;

    QLabel *m_titleLabel = nullptr;
    QLabel *m_artistLabel = nullptr;
    QLabel *m_albumLabel = nullptr;
    QLabel *m_technicalLabel = nullptr;
    QLabel *m_artworkLabel = nullptr;
    QLabel *m_timeLabel = nullptr;
    QLabel *m_durationLabel = nullptr;
    QLabel *m_volumeLabel = nullptr;

    QSlider *m_positionSlider = nullptr;
    QSlider *m_volumeSlider = nullptr;

    QPushButton *m_previousButton = nullptr;
    QPushButton *m_playPauseButton = nullptr;
    QPushButton *m_nextButton = nullptr;
    QPushButton *m_rewindButton = nullptr;
    QPushButton *m_fastForwardButton = nullptr;
    QPushButton *m_shuffleButton = nullptr;
    QPushButton *m_repeatButton = nullptr;
    QPushButton *m_muteButton = nullptr;
    QPushButton *m_volumeDownButton = nullptr;
    QPushButton *m_volumeUpButton = nullptr;
    QPushButton *m_hideButton = nullptr;
    QPushButton *m_quitButton = nullptr;
    QAction *m_refreshAction = nullptr;
    QPushButton *m_moreButton = nullptr;
    QMenu *m_moreMenu = nullptr;

    QSystemTrayIcon *m_trayIcon = nullptr;
    ThemeManager *m_themeManager = nullptr;
    QTimer *m_refreshTimer = nullptr;
    QTimer *m_fastSeekTimer = nullptr;

    bool m_updatingSlider = false;
    bool m_updatingVolume = false;
    bool m_fastSeekTriggered = false;
    bool m_isPlaying = false;
    bool m_isMuted = false;
    bool m_shuffleEnabled = false;
    bool m_draggingWindow = false;

    QPoint m_dragOffset;
    qint64 m_fastSeekOffset = 0;
    double m_previousVolume = 1.0;

    QString m_loopStatus = QStringLiteral("None");
    QString m_lastArtworkKey;
    QPixmap m_cachedArtwork;
};
