#include "mediacontroller.h"

#include <QApplication>
#include <QAbstractItemView>
#include <QComboBox>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusArgument>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDBusVariant>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QColor>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QHash>
#include <QImage>
#include <QIcon>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QLabel>
#include <QMenu>
#include <QMouseEvent>
#include <QPixmap>
#include <QPushButton>
#include <QProcess>
#include <QRegularExpression>
#include <QShortcut>
#include <QSize>
#include <QSlider>
#include <QStyle>
#include <QStyleOptionSlider>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QStringList>
#include <QUrl>
#include <QVBoxLayout>
#include <QVariantMap>
#include <QDebug>

namespace {

class ClickableSeekSlider : public QSlider
{
public:
    explicit ClickableSeekSlider(Qt::Orientation orientation,
                                 QWidget *parent = nullptr)
        : QSlider(orientation, parent)
    {
    }

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        if (event->button() == Qt::LeftButton) {
            QStyleOptionSlider option;
            initStyleOption(&option);

            const QRect groove = style()->subControlRect(
                QStyle::CC_Slider,
                &option,
                QStyle::SC_SliderGroove,
                this);

            const QRect handle = style()->subControlRect(
                QStyle::CC_Slider,
                &option,
                QStyle::SC_SliderHandle,
                this);

            // Se clicchiamo fuori dal cursore, saltiamo direttamente.
            if (!handle.contains(event->position().toPoint())) {
                const int sliderMin = groove.left();
                const int sliderMax =
                    groove.right() - handle.width() + 1;

                const int clickPosition =
                    event->position().toPoint().x()
                    - handle.width() / 2
                    - sliderMin;

                const int span = sliderMax - sliderMin;

                if (span > 0) {
                    const int target = QStyle::sliderValueFromPosition(
                        minimum(),
                        maximum(),
                        clickPosition,
                        span,
                        option.upsideDown);

                    setSliderDown(true);
                    setSliderPosition(target);
                    setValue(target);
                    setSliderDown(false);

                    event->accept();
                    return;
                }
            }
        }

        // Mantiene il comportamento normale quando trasciniamo il cursore.
        QSlider::mousePressEvent(event);
    }
};

constexpr auto kRootPath = "/org/mpris/MediaPlayer2";
constexpr auto kPlayerInterface = "org.mpris.MediaPlayer2.Player";
constexpr auto kPropertiesInterface = "org.freedesktop.DBus.Properties";
constexpr auto kPropertiesPath = "/org/mpris/MediaPlayer2";
constexpr qint64 kSeekStepMicroseconds = 5'000'000;
constexpr qint64 kLongSeekStepMicroseconds = 30'000'000;

QVariant unwrapDbusValue(const QVariant &value)
{
    if (value.userType() == qMetaTypeId<QDBusVariant>())
        return value.value<QDBusVariant>().variant();

    return value;
}


QVariantMap metadata(const QDBusInterface &player)
{
    QDBusInterface properties(
        player.service(),
        kPropertiesPath,
        kPropertiesInterface,
        QDBusConnection::sessionBus());

    // Recuperiamo tutte le proprietà dell'interfaccia Player.
    const QDBusReply<QVariantMap> reply =
        properties.call(
            QStringLiteral("GetAll"),
            QString::fromLatin1(kPlayerInterface));

    if (!reply.isValid()) {
        qWarning() << "Errore nella lettura delle proprietà MPRIS:"
                   << reply.error().message();
        return {};
    }

    // Estraiamo la proprietà Metadata.
    QVariant value =
        reply.value().value(QStringLiteral("Metadata"));

    if (!value.isValid()) {
        qWarning() << "La proprietà Metadata non è disponibile per:"
                   << player.service();
        return {};
    }

    // Rimuoviamo eventuali contenitori D-Bus.
    while (value.userType() == qMetaTypeId<QDBusVariant>()) {
        value = value.value<QDBusVariant>().variant();
    }

    // Proviamo a convertire direttamente in QVariantMap.
    if (value.canConvert<QVariantMap>()) {
        const QVariantMap map = value.toMap();

        if (!map.isEmpty())
            return map;
    }

    // Gestiamo anche i dati ricevuti come QDBusArgument.
    if (value.userType() == qMetaTypeId<QDBusArgument>()) {
        const QDBusArgument argument =
            value.value<QDBusArgument>();

        const QVariantMap map =
            qdbus_cast<QVariantMap>(argument);

        if (!map.isEmpty())
            return map;
    }

    qWarning() << "Formato Metadata non riconosciuto:"
               << value.typeName();

    return {};
}

qint64 dbusInteger(const QVariant &value)
{
    if (!value.isValid())
        return 0;

    if (value.userType() == qMetaTypeId<QDBusVariant>())
        return dbusInteger(value.value<QDBusVariant>().variant());

    if (value.canConvert<qlonglong>())
        return value.toLongLong();

    if (value.userType() == qMetaTypeId<QDBusArgument>()) {
        QDBusArgument argument = value.value<QDBusArgument>();
        if (argument.currentType() == QDBusArgument::BasicType) {
            qlonglong result = 0;
            argument >> result;
            return result;
        }
    }

    return value.toString().toLongLong();
}

qint64 playerPosition(const QDBusInterface &player)
{
    QDBusInterface properties(player.service(), kPropertiesPath,
                              kPropertiesInterface,
                              QDBusConnection::sessionBus());
    const QDBusReply<QDBusVariant> reply =
        properties.call(QStringLiteral("Get"),
                        QString::fromLatin1(kPlayerInterface),
                        QStringLiteral("Position"));
    return reply.isValid() ? dbusInteger(reply.value().variant()) : 0;
}

QStringList mprisServices()
{
    auto *interface = QDBusConnection::sessionBus().interface();

    if (!interface)
        return {};

    const QDBusReply<QStringList> reply = interface->registeredServiceNames();

    if (!reply.isValid())
        return {};

    QStringList services;

    for (const QString &service : reply.value()) {
        if (service.startsWith(QStringLiteral("org.mpris.MediaPlayer2.")))
            services.append(service);
    }

    return services;
}

QString firstString(const QVariant &value)
{
    if (!value.isValid())
        return {};

    const QVariant unwrapped = unwrapDbusValue(value);
    if (unwrapped != value)
        return firstString(unwrapped);

    if (value.userType() == qMetaTypeId<QDBusArgument>()) {
        QDBusArgument argument = value.value<QDBusArgument>();
        if (argument.currentType() == QDBusArgument::BasicType) {
            QString result;
            argument >> result;
            return result;
        }

        if (argument.currentType() == QDBusArgument::ArrayType) {
            argument.beginArray();
            if (!argument.atEnd()) {
                QString result;
                argument >> result;
                argument.endArray();
                return result;
            }
            argument.endArray();
        }
    }

    if (value.canConvert<QStringList>()) {
        const QStringList values = value.toStringList();

        if (!values.isEmpty())
            return values.first();
    }

    if (value.canConvert<QVariantList>()) {
        const QVariantList values = value.toList();

        if (!values.isEmpty()) {
            for (const QVariant &item : values) {
                const QString result = firstString(item);
                if (!result.isEmpty())
                    return result;
            }
        }
    }

    return value.toString();
}

QPair<QString, QString> fileAudioMetadata(const QVariantMap &data)
{
    QString urlValue = firstString(data.value(QStringLiteral("xesam:url")));
    if (urlValue.isEmpty())
        urlValue = data.value(QStringLiteral("xesam:url")).toString();
    const QUrl url(urlValue);
    if (!url.isLocalFile())
        return {};

    static QHash<QString, QPair<QString, QString>> cache;
    const QString filePath = url.toLocalFile();
    if (cache.contains(filePath))
        return cache.value(filePath);

    QProcess probe;
    probe.start(QStringLiteral("ffprobe"),
                {QStringLiteral("-v"), QStringLiteral("quiet"),
                 QStringLiteral("-print_format"), QStringLiteral("json"),
                 QStringLiteral("-show_entries"),
                 QStringLiteral("format_tags=artist,album"), filePath});
    if (!probe.waitForFinished(1000) ||
        probe.exitStatus() != QProcess::NormalExit ||
        probe.exitCode() != 0) {
        cache.insert(filePath, {});
        return {};
    }

    const QJsonObject format =
        QJsonDocument::fromJson(probe.readAllStandardOutput())
            .object()
            .value(QStringLiteral("format"))
            .toObject();
    const QJsonObject tags = format.value(QStringLiteral("tags")).toObject();
    QPair<QString, QString> result{
        tags.value(QStringLiteral("artist")).toString(),
        tags.value(QStringLiteral("album")).toString()};
    if (result.first.isEmpty() || result.second.isEmpty()) {
        const QString baseName = QFileInfo(filePath).completeBaseName();
        const int separator = baseName.indexOf(QStringLiteral(" - "));
        if (separator > 0 && result.first.isEmpty())
            result.first = baseName.left(separator);
    }
    cache.insert(filePath, result);
    return result;
}

}

MediaController::MediaController(QWidget *parent)
    : QMainWindow(parent)
{
    QDBusConnection::sessionBus().registerObject(
        QStringLiteral("/MediaController"),
        QStringLiteral("org.MprisMediaController.standalone"),
        this,
        QDBusConnection::ExportScriptableSlots);

    setWindowTitle(QStringLiteral("MPRIS Media Controller"));
    // Scorciatoia per terminare completamente il programma.
    auto *quitShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q), this);

    connect(quitShortcut, &QShortcut::activated,
            qApp, &QApplication::quit);

    // Aggiorna manualmente lettori e metadati.
    auto *refreshShortcut =
        new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_R), this);

    refreshShortcut->setContext(Qt::WindowShortcut);

    connect(refreshShortcut, &QShortcut::activated,
            this, &MediaController::refreshCurrentPlayer);

    // Arresta la riproduzione.
    auto *stopShortcut =
        new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_S), this);

    stopShortcut->setContext(Qt::WindowShortcut);

    connect(stopShortcut, &QShortcut::activated,
            this, [this]() {
                callPlayer(QStringLiteral("Stop"));
    });

    // Aumenta il volume del 5%.
    auto *volumeUpShortcut =
        new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Up), this);

    volumeUpShortcut->setContext(Qt::WindowShortcut);

    connect(volumeUpShortcut, &QShortcut::activated,
            this, [this]() {
                adjustVolume(0.05);
    });

    // Diminuisce il volume del 5%.
    auto *volumeDownShortcut =
        new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Down), this);

    volumeDownShortcut->setContext(Qt::WindowShortcut);

    connect(volumeDownShortcut, &QShortcut::activated,
            this, [this]() {
                adjustVolume(-0.05);
    });

    // Attiva o disattiva il mute.
    auto *muteShortcut =
        new QShortcut(QKeySequence(Qt::Key_M), this);

    muteShortcut->setContext(Qt::WindowShortcut);

    connect(muteShortcut, &QShortcut::activated,
            this, &MediaController::toggleMute);

    // Play / Pause con Spazio.
    auto *playPauseShortcut =
        new QShortcut(QKeySequence(Qt::Key_Space), this);

    playPauseShortcut->setContext(Qt::WindowShortcut);

    connect(playPauseShortcut, &QShortcut::activated,
            this, [this]() {
                callPlayer(QStringLiteral("PlayPause"));
    });

    // Brano successivo.
    auto *nextShortcut =
        new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Right), this);

    nextShortcut->setContext(Qt::WindowShortcut);

    connect(nextShortcut, &QShortcut::activated,
            this, [this]() {
                callPlayer(QStringLiteral("Next"));
    });

    // Brano precedente.
    auto *previousShortcut =
        new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Left), this);

    previousShortcut->setContext(Qt::WindowShortcut);

    connect(previousShortcut, &QShortcut::activated,
            this, [this]() {
                callPlayer(QStringLiteral("Previous"));
    });

    // Riavvolge di cinque secondi.
    auto *rewindShortcut =
        new QShortcut(QKeySequence(Qt::SHIFT | Qt::Key_Left), this);

    rewindShortcut->setContext(Qt::WindowShortcut);

    connect(rewindShortcut, &QShortcut::activated,
            this, [this]() {
                seekBy(-kSeekStepMicroseconds);
    });

    // Avanza di cinque secondi.
    auto *forwardShortcut = new QShortcut(QKeySequence(Qt::SHIFT | Qt::Key_Right), this);

    forwardShortcut->setContext(Qt::WindowShortcut);

    connect(forwardShortcut, &QShortcut::activated, this, [this]() {
                seekBy(kSeekStepMicroseconds);
            });

    // Salta indietro di trenta secondi.
    auto *longRewindShortcut =
        new QShortcut(
            QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Left), this);

    longRewindShortcut->setContext(Qt::WindowShortcut);

    connect(longRewindShortcut, &QShortcut::activated,
            this, [this]() {
                seekBy(-kLongSeekStepMicroseconds);
    });

    // Salta avanti di trenta secondi.
    auto *longForwardShortcut =
        new QShortcut(
            QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Right), this);

    longForwardShortcut->setContext(Qt::WindowShortcut);

    connect(longForwardShortcut, &QShortcut::activated,
            this, [this]() {
                seekBy(kLongSeekStepMicroseconds);
    });

    // Nasconde il controller nella tray.
    auto *escapeShortcut =
        new QShortcut(QKeySequence(Qt::Key_Escape), this);

    escapeShortcut->setContext(Qt::WindowShortcut);

    connect(escapeShortcut, &QShortcut::activated,
            this, [this]() {
                hide();
    });

    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_QuitOnClose, false);
    setAttribute(Qt::WA_TranslucentBackground);
    resize(460, 310);

    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("CentralWidget"));
    central->setStyleSheet(QStringLiteral(
        "#CentralWidget {"
        "background-color: palette(window);"
        "border-radius: 16px;"
        "border: 1px solid rgba(128, 128, 128, 0.2);"
        "}"));
    auto *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(0);

    m_playerSelector = new QComboBox(central);
    m_titleLabel = new QLabel(central);
    m_artistLabel = new QLabel(central);
    m_technicalLabel = new QLabel(central);
    m_artworkLabel = new QLabel(central);
    m_timeLabel = new QLabel(central);
    m_positionSlider = new ClickableSeekSlider(Qt::Horizontal, central);
    m_volumeSlider = new QSlider(Qt::Horizontal, central);
    m_volumeLabel = new QLabel(central);
    m_rewindButton = new QPushButton(central);
    m_previousButton = new QPushButton(central);
    m_playPauseButton = new QPushButton(central);
    m_nextButton = new QPushButton(central);
    m_fastForwardButton = new QPushButton(central);

    m_rewindButton->setIcon(
        style()->standardIcon(QStyle::SP_MediaSeekBackward));
    m_previousButton->setIcon(style()->standardIcon(QStyle::SP_MediaSkipBackward));
    m_playPauseButton->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    m_nextButton->setIcon(style()->standardIcon(QStyle::SP_MediaSkipForward));
    m_fastForwardButton->setIcon(
        style()->standardIcon(QStyle::SP_MediaSeekForward));
    m_rewindButton->setIconSize(QSize(24, 24));
    m_previousButton->setIconSize(QSize(24, 24));
    m_playPauseButton->setIconSize(QSize(32, 32));
    m_nextButton->setIconSize(QSize(24, 24));
    m_fastForwardButton->setIconSize(QSize(24, 24));

    const QString buttonStyle = QStringLiteral(
        "QPushButton { background: transparent; border-radius: 20px; "
        "min-width: 40px; min-height: 40px; }"
        "QPushButton:hover { background: rgba(128, 128, 128, 0.15); }"
        "QPushButton:pressed { background: rgba(128, 128, 128, 0.3); }");
    m_previousButton->setStyleSheet(buttonStyle);
    m_playPauseButton->setStyleSheet(buttonStyle);
    m_nextButton->setStyleSheet(buttonStyle);
    m_rewindButton->setStyleSheet(buttonStyle);
    m_fastForwardButton->setStyleSheet(buttonStyle);

    m_rewindButton->setCursor(Qt::PointingHandCursor);
    m_fastForwardButton->setCursor(Qt::PointingHandCursor);
    m_rewindButton->setToolTip(
        QStringLiteral("Indietro veloce: clic -5 secondi, tieni premuto per riavvolgere"));
    m_fastForwardButton->setToolTip(
        QStringLiteral("Avanti veloce: clic +5 secondi, tieni premuto per avanzare"));

    const QString sliderStyle = QStringLiteral(
        "QSlider::groove:horizontal {"
        "border: none; height: 6px; background: rgba(128, 128, 128, 0.3); "
        "border-radius: 3px;"
        "}"
        "QSlider::sub-page:horizontal {"
        "background: palette(highlight); border-radius: 3px;"
        "}"
        "QSlider::handle:horizontal {"
        "background: palette(text); width: 14px; margin: -4px 0; "
        "border-radius: 7px;"
        "}");
    m_positionSlider->setStyleSheet(sliderStyle);
    m_volumeSlider->setStyleSheet(sliderStyle);

    m_titleLabel->setAlignment(Qt::AlignLeft | Qt::AlignBottom);
    m_titleLabel->setStyleSheet(
        QStringLiteral("font-size: 20px; font-weight: 800;"));
    m_titleLabel->setWordWrap(true);
    m_artistLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_artistLabel->setStyleSheet(QStringLiteral(
        "font-size: 14px; color: palette(text); font-weight: 500;"));
    m_artistLabel->setWordWrap(true);
    m_technicalLabel->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_technicalLabel->setStyleSheet(
        QStringLiteral("font-size: 11px; color: palette(mid);"));
    m_artworkLabel->setFixedSize(130, 130);
    m_artworkLabel->setAlignment(Qt::AlignCenter);
    m_artworkLabel->setStyleSheet(QStringLiteral(
        "background: rgba(128, 128, 128, 0.1); border-radius: 12px;"));
    auto *shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(20);
    shadow->setColor(QColor(0, 0, 0, 80));
    shadow->setOffset(0, 6);
    m_artworkLabel->setGraphicsEffect(shadow);
    m_playerSelector->setIconSize(QSize(20, 20));
    m_playerSelector->setMaximumWidth(240);
    m_timeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_timeLabel->setStyleSheet(QStringLiteral(
        "font-size: 12px; font-family: monospace; color: palette(mid);"));
    m_positionSlider->setRange(0, 1000);
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(100);
    m_volumeSlider->setMaximumWidth(250);
    m_volumeLabel->setMinimumWidth(45);
    m_volumeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_volumeLabel->setText(QStringLiteral("100%"));

    m_previousButton->setCursor(Qt::PointingHandCursor);
    m_playPauseButton->setCursor(Qt::PointingHandCursor);
    m_nextButton->setCursor(Qt::PointingHandCursor);
    m_positionSlider->setCursor(Qt::PointingHandCursor);
    m_volumeSlider->setCursor(Qt::PointingHandCursor);
    m_playerSelector->setCursor(Qt::PointingHandCursor);
    m_playerSelector->view()->setCursor(Qt::PointingHandCursor);

    auto *buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(m_rewindButton);
    buttons->addWidget(m_previousButton);
    buttons->addWidget(m_playPauseButton);
    buttons->addWidget(m_nextButton);
    buttons->addWidget(m_fastForwardButton);
    buttons->addStretch();

    auto *detailsLayout = new QVBoxLayout;
    detailsLayout->setAlignment(Qt::AlignVCenter);
    detailsLayout->setSpacing(2);
    detailsLayout->addWidget(m_titleLabel);
    detailsLayout->addWidget(m_artistLabel);
    detailsLayout->addWidget(m_technicalLabel);

    auto *contentLayout = new QHBoxLayout;
    contentLayout->setSpacing(20);
    contentLayout->addWidget(m_artworkLabel);
    contentLayout->addLayout(detailsLayout, 1);

    auto *timeAndSliderLayout = new QVBoxLayout;
    timeAndSliderLayout->setSpacing(2);
    timeAndSliderLayout->addWidget(m_timeLabel);
    timeAndSliderLayout->addWidget(m_positionSlider);

    mainLayout->addWidget(m_playerSelector, 0, Qt::AlignHCenter);
    mainLayout->addSpacing(15);
    mainLayout->addLayout(contentLayout);
    mainLayout->addSpacing(15);
    mainLayout->addLayout(timeAndSliderLayout);
    mainLayout->addSpacing(10);
    auto *volumeLayout = new QHBoxLayout;
    auto *volumeIconLabel = new QLabel(central);
    volumeIconLabel->setPixmap(
        style()->standardIcon(QStyle::SP_MediaVolume).pixmap(16, 16));
    volumeLayout->addWidget(volumeIconLabel);
    volumeLayout->addWidget(m_volumeSlider, 1);
    volumeLayout->addWidget(m_volumeLabel);
    mainLayout->addLayout(volumeLayout);
    mainLayout->addLayout(buttons);

    auto *quitButton = new QPushButton(
        style()->standardIcon(QStyle::SP_DialogCloseButton),
        QStringLiteral("Esci"),
        central);
    quitButton->setCursor(Qt::PointingHandCursor);
    quitButton->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "background: transparent;"
        "border: none;"
        "border-radius: 8px;"
        "padding: 6px 12px;"
        "color: palette(mid);"
        "}"
        "QPushButton:hover {"
        "background: rgba(220, 50, 50, 0.12);"
        "color: #e05050;"
        "}"));
    connect(quitButton, &QPushButton::clicked,
            qApp, &QApplication::quit);

    m_muteButton = new QPushButton(
        style()->standardIcon(QStyle::SP_MediaVolume),
        QStringLiteral("Audio"),
        central);
    m_muteButton->setCursor(Qt::PointingHandCursor);
    connect(m_muteButton, &QPushButton::clicked,
            this, &MediaController::toggleMute);

    const QString footerButtonStyle = QStringLiteral(
        "QPushButton {"
        "    background: transparent;"
        "    border: none;"
        "    border-radius: 8px;"
        "    padding: 6px 10px;"
        "    color: palette(text);"
        "}"
        "QPushButton:hover {"
        "    background: rgba(128, 128, 128, 0.15);"
        "}"
        "QPushButton:pressed {"
        "    background: rgba(128, 128, 128, 0.25);"
        "}"
        "QPushButton:disabled {"
        "    color: palette(mid);"
        "}");
    m_muteButton->setStyleSheet(footerButtonStyle);

    m_refreshButton = new QPushButton(
        style()->standardIcon(QStyle::SP_BrowserReload),
        QStringLiteral("Aggiorna"),
        central);
    m_refreshButton->setCursor(Qt::PointingHandCursor);
    m_refreshButton->setStyleSheet(footerButtonStyle);
    connect(m_refreshButton, &QPushButton::clicked,
            this, [this]() {
                m_refreshButton->setEnabled(false);
                m_refreshButton->setText(QStringLiteral("Aggiornamento..."));

                QTimer::singleShot(0, this, [this]() {
                    refreshCurrentPlayer();

                    QTimer::singleShot(300, this, [this]() {
                        m_refreshButton->setText(QStringLiteral("Aggiorna"));
                        m_refreshButton->setEnabled(true);
                    });
                });
            });

    auto *hideButton = new QPushButton(
        style()->standardIcon(QStyle::SP_TitleBarMinButton),
        QStringLiteral("Nascondi"),
        central);
    hideButton->setCursor(Qt::PointingHandCursor);
    hideButton->setStyleSheet(footerButtonStyle);
    connect(hideButton, &QPushButton::clicked,
            this, &QWidget::hide);

    auto *bottomLayout = new QHBoxLayout;
    bottomLayout->addWidget(m_refreshButton);
    bottomLayout->addWidget(m_muteButton);
    bottomLayout->addWidget(hideButton);
    bottomLayout->addStretch();
    bottomLayout->addWidget(quitButton);
    mainLayout->addSpacing(8);
    mainLayout->addLayout(bottomLayout);

    setCentralWidget(central);

    connect(m_playerSelector, &QComboBox::currentIndexChanged,
            this, &MediaController::updatePlayerView);
    connect(m_previousButton, &QPushButton::clicked,
            this, [this]() { callPlayer(QStringLiteral("Previous")); });
    connect(m_playPauseButton, &QPushButton::clicked,
            this, [this]() { callPlayer(QStringLiteral("PlayPause")); });
    connect(m_nextButton, &QPushButton::clicked,
            this, [this]() { callPlayer(QStringLiteral("Next")); });
    m_fastSeekTimer = new QTimer(this);
    m_fastSeekTimer->setInterval(300);
    connect(m_fastSeekTimer, &QTimer::timeout,
            this, [this]() {
                m_fastSeekTriggered = true;
                seekBy(m_fastSeekOffset);
                m_fastSeekTimer->setInterval(100);
            });

    auto configureFastSeekButton =
        [this](QPushButton *button, qint64 offset) {
            connect(button, &QPushButton::pressed,
                    this, [this, offset]() {
                        m_fastSeekOffset = offset;
                        m_fastSeekTriggered = false;
                        m_fastSeekTimer->setInterval(300);
                        m_fastSeekTimer->start();
                    });

            connect(button, &QPushButton::released,
                    this, [this, offset]() {
                        m_fastSeekTimer->stop();

                        if (!m_fastSeekTriggered) {
                            seekBy(offset > 0
                                       ? kSeekStepMicroseconds
                                       : -kSeekStepMicroseconds);
                        }

                        m_fastSeekOffset = 0;
                        m_fastSeekTriggered = false;
                    });
        };

    configureFastSeekButton(m_rewindButton, -1'000'000);
    configureFastSeekButton(m_fastForwardButton, 1'000'000);

    connect(m_positionSlider, &QSlider::sliderReleased, this, [this]() {
        seekTo(m_positionSlider->value());
    });
    connect(m_volumeSlider, &QSlider::valueChanged,
            this, [this](int value) {
                m_volumeLabel->setText(
                    QStringLiteral("%1%").arg(value));

                if (!m_updatingVolume && !m_volumeSlider->isSliderDown())
                    setPlayerVolume(value / 100.0);
            });
    connect(m_volumeSlider, &QSlider::sliderReleased, this, [this]() {
        setPlayerVolume(m_volumeSlider->value() / 100.0);
    });

    m_refreshTimer = new QTimer(this);
    m_refreshTimer->setInterval(500);
    connect(m_refreshTimer, &QTimer::timeout,
            this, &MediaController::refreshCurrentPlayer);
    m_refreshTimer->start();

    m_trayIcon = new QSystemTrayIcon(this);
    m_trayIcon->setIcon(QIcon::fromTheme(QStringLiteral("multimedia-player")));
    auto *trayMenu = new QMenu(this);
    trayMenu->addAction(QStringLiteral("Show controller"), this,
                        &MediaController::showController);
    trayMenu->addAction(QStringLiteral("Quit"), qApp, &QApplication::quit);
    m_trayIcon->setContextMenu(trayMenu);
    connect(m_trayIcon, &QSystemTrayIcon::activated, this,
            [this](QSystemTrayIcon::ActivationReason reason) {
                if (reason == QSystemTrayIcon::Trigger)
                    showController();
            });
    m_trayIcon->show();

    refreshPlayers();
    updatePlayerView();
}

bool MediaController::event(QEvent *event)
{
    const bool result = QMainWindow::event(event);

    if (event->type() == QEvent::WindowDeactivate && isVisible())
        hide();

    if (event->type() == QEvent::WindowActivate)
        refreshCurrentPlayer();

    return result;
}

QString MediaController::currentService() const
{
    return m_playerSelector->currentData().toString();
}

void MediaController::refreshPlayers()
{
    const QString selected = currentService();
    const QStringList services = mprisServices();
    m_playerSelector->setVisible(!services.isEmpty());

    QStringList currentItems;
    for (int i = 0; i < m_playerSelector->count(); ++i)
        currentItems.append(m_playerSelector->itemData(i).toString());

    const bool multiplePlayers = services.size() > 1;
    if (services == currentItems &&
        m_playerSelector->isEnabled() == multiplePlayers) {
        return;
    }

    m_playerSelector->blockSignals(true);
    m_playerSelector->clear();

    for (const QString &service : services) {
        const QString name =
            service.mid(QStringLiteral("org.mpris.MediaPlayer2.").length());
        m_playerSelector->addItem(playerIcon(service), name, service);
    }

    int selectedIndex = m_playerSelector->findData(selected);

    // Se non abbiamo ancora un lettore selezionato, preferiamo Elisa.
    if (selectedIndex < 0) {
        selectedIndex = m_playerSelector->findData(QStringLiteral("org.mpris.MediaPlayer2.elisa"));
    }

    // Se Elisa non è disponibile, scegliamo il primo lettore trovato.
    if (selectedIndex < 0 && m_playerSelector->count() > 0) selectedIndex = 0;

    if (selectedIndex >= 0) m_playerSelector->setCurrentIndex(selectedIndex);

    m_playerSelector->blockSignals(false);

    m_playerSelector->setStyleSheet(QStringLiteral(
        "QComboBox {"
        "background: rgba(128, 128, 128, 0.15);"
        "border-radius: 14px;"
        "padding: 4px 16px;"
        "font-weight: 600;"
        "color: palette(text);"
        "}"
        "QComboBox:disabled {"
        "color: palette(text);"
        "}"
        "QComboBox::drop-down {"
        "border: none;"
        "width: %1px;"
        "}"
        "QComboBox QAbstractItemView {"
        "background-color: palette(base);"
        "color: palette(text);"
        "border: 1px solid rgba(128, 128, 128, 0.3);"
        "border-radius: 8px;"
        "selection-background-color: palette(highlight);"
        "selection-color: palette(highlighted-text);"
        "outline: none;"
        "}").arg(multiplePlayers ? 24 : 0));
    m_playerSelector->setEnabled(multiplePlayers);
    m_playerSelector->setCursor(
        multiplePlayers ? Qt::PointingHandCursor : Qt::ArrowCursor);
}

void MediaController::refreshCurrentPlayer()
{
    refreshPlayers();
    updatePlayerView();
}

void MediaController::updatePlayerView()
{
    const QString service = currentService();


    if (service.isEmpty()) {
        m_titleLabel->setText(QStringLiteral("No MPRIS player found"));
        m_artistLabel->clear();
        m_technicalLabel->clear();
        m_artworkLabel->setPixmap({});
        m_artworkLabel->setText(QStringLiteral("No artwork"));
        m_timeLabel->clear();
        m_updatingVolume = true;
        m_volumeSlider->setValue(0);
        m_volumeSlider->setEnabled(false);
        m_volumeLabel->setText(QStringLiteral("--"));
        m_updatingVolume = false;
        m_muteButton->setEnabled(false);
        m_muteButton->setIcon(style()->standardIcon(QStyle::SP_MediaVolume));
        m_muteButton->setText(QStringLiteral("Audio"));
        m_playPauseButton->setEnabled(false);
        m_previousButton->setEnabled(false);
        m_nextButton->setEnabled(false);
        m_rewindButton->setEnabled(false);
        m_fastForwardButton->setEnabled(false);
        return;
    }

    QDBusInterface player(service, kRootPath, kPlayerInterface,
                          QDBusConnection::sessionBus());
    const QVariantMap data = metadata(player);
    const QString status = player.property("PlaybackStatus").toString();
    const QVariant volume = player.property("Volume");
    const bool canSeek = player.property("CanSeek").toBool();

    m_rewindButton->setEnabled(canSeek);
    m_fastForwardButton->setEnabled(canSeek);

    const bool volumeAvailable = volume.isValid();
    const bool muted = volumeAvailable && volume.toDouble() <= 0.001;
    m_muteButton->setEnabled(volumeAvailable);
    m_muteButton->setIcon(style()->standardIcon(
        muted
            ? QStyle::SP_MediaVolumeMuted
            : QStyle::SP_MediaVolume));
    m_muteButton->setText(
        muted ? QStringLiteral("Muto")
              : QStringLiteral("Audio"));

    if (!m_volumeSlider->isSliderDown()) {
        m_updatingVolume = true;

        if (volumeAvailable) {
            double currentVolume =
                qBound(0.0, volume.toDouble(), 1.0);

            if (currentVolume >= 0.99)
                currentVolume = 1.0;

            const int volumePercent = qRound(currentVolume * 100.0);

            m_volumeSlider->setValue(volumePercent);
            m_volumeSlider->setEnabled(true);
            m_volumeLabel->setText(
                QStringLiteral("%1%").arg(volumePercent));
        } else {
            m_volumeSlider->setEnabled(false);
            m_volumeLabel->setText(QStringLiteral("--"));
        }

        m_updatingVolume = false;
    }

    const qint64 position = playerPosition(player);
    const qint64 duration = dbusInteger(data.value("mpris:length"));

    // Aggiorna il tempo e la barra di avanzamento.
    if (duration > 0) {
        const qint64 boundedPosition =
            qBound<qint64>(0, position, duration);

        m_timeLabel->setText(
            formatTime(boundedPosition) +
            QStringLiteral(" / ") +
            formatTime(duration));

        // Non modificare la barra mentre l'utente la trascina.
        if (!m_positionSlider->isSliderDown()) {
            const int sliderPosition = qRound(
                static_cast<double>(boundedPosition) * 1000.0 /
                static_cast<double>(duration));

            m_updatingSlider = true;
            m_positionSlider->setValue(sliderPosition);
            m_updatingSlider = false;
        }

        m_positionSlider->setEnabled(canSeek);
    } else {
        m_timeLabel->setText(QStringLiteral("--:-- / --:--"));
        m_positionSlider->setEnabled(false);

        if (!m_positionSlider->isSliderDown()) {
            m_updatingSlider = true;
            m_positionSlider->setValue(0);
            m_updatingSlider = false;
        }
    }

    QString artist = firstString(data.value("xesam:artist"));
    QString album = firstString(data.value("xesam:album"));

    if (artist.isEmpty())
        artist = firstString(data.value("xesam:albumArtist"));

    if (artist.isEmpty() || album.isEmpty()) {
        const auto fileMetadata = fileAudioMetadata(data);
        if (artist.isEmpty())
            artist = fileMetadata.first;
        if (album.isEmpty())
            album = fileMetadata.second;
    }

    m_titleLabel->setText(firstString(data.value("xesam:title")));
    if (!artist.isEmpty() && !album.isEmpty())
        m_artistLabel->setText(
            artist + QStringLiteral(" · ") + album);
    else
        m_artistLabel->setText(artist.isEmpty() ? album : artist);
    m_technicalLabel->setText(technicalMetadata(data));
    updateArtwork(data);
    m_playPauseButton->setIcon(style()->standardIcon(
        status == QStringLiteral("Playing")
            ? QStyle::SP_MediaPause
            : QStyle::SP_MediaPlay));
    m_playPauseButton->setEnabled(true);
    m_previousButton->setEnabled(true);
    m_nextButton->setEnabled(true);
}

QString MediaController::technicalMetadata(const QVariantMap &data) const
{
    QStringList values;

    const QString audioCodec =
        firstString(data.value(QStringLiteral("mpris:audioCodec")));
    const QString videoCodec =
        firstString(data.value(QStringLiteral("mpris:videoCodec")));
    const QString bitrate =
        firstString(data.value(QStringLiteral("mpris:audioBitrate")));
    const QString videoBitrate =
        firstString(data.value(QStringLiteral("mpris:videoBitrate")));
    const QString videoWidth =
        firstString(data.value(QStringLiteral("mpris:videoWidth")));
    const QString videoHeight =
        firstString(data.value(QStringLiteral("mpris:videoHeight")));
    const QString channels =
        firstString(data.value(QStringLiteral("mpris:audioChannels")));

    if (!audioCodec.isEmpty())
        values.append(audioCodec);
    if (!videoCodec.isEmpty())
        values.append(videoCodec);
    if (!bitrate.isEmpty())
        values.append(bitrate + QStringLiteral(" kbps"));
    if (!videoBitrate.isEmpty())
        values.append(videoBitrate + QStringLiteral(" kbps"));
    if (!videoWidth.isEmpty() && !videoHeight.isEmpty())
        values.append(videoWidth + QStringLiteral("x") + videoHeight);
    if (!channels.isEmpty())
        values.append(channels + QStringLiteral(" ch"));

    return values.join(QStringLiteral(" · "));
}

void MediaController::updateArtwork(const QVariantMap &data)
{
    QPixmap artwork;
    const QString artUrlValue =
        data.value(QStringLiteral("mpris:artUrl")).toString();
    const QUrl artUrl(artUrlValue);

    if (artUrl.isLocalFile())
        artwork.load(artUrl.toLocalFile());
    else if (artUrlValue.startsWith(QStringLiteral("data:"))) {
        const qsizetype separator = artUrlValue.indexOf(QLatin1Char(','));

        if (separator > 0) {
            const QString header = artUrlValue.left(separator);
            const QString payload = artUrlValue.mid(separator + 1);
            const QByteArray imageData =
                header.contains(QStringLiteral(";base64"),
                               Qt::CaseInsensitive)
                    ? QByteArray::fromBase64(payload.toLatin1())
                    : QUrl::fromPercentEncoding(
                          payload.toLatin1()).toUtf8();

            artwork.loadFromData(imageData);
        }
    }

    if (artwork.isNull()) {
        m_artworkLabel->setPixmap(
            QIcon::fromTheme(QStringLiteral("multimedia-player"))
                .pixmap(96, 96));
        m_artworkLabel->setText(QString());
        return;
    }

    m_artworkLabel->setText(QString());
    m_artworkLabel->setPixmap(
        artwork.scaled(
            m_artworkLabel->size(),
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation));
}

QIcon MediaController::playerIcon(const QString &service) const
{
    QString iconName =
        service.mid(QStringLiteral("org.mpris.MediaPlayer2.").length())
            .toLower();
    iconName.replace(
        QRegularExpression(QStringLiteral("[^a-z0-9_-]")),
        QString());

    const QIcon icon = QIcon::fromTheme(iconName);
    return icon.isNull()
        ? QIcon::fromTheme(QStringLiteral("multimedia-player"))
        : icon;
}

void MediaController::callPlayer(const QString &method)
{
    const QString service = currentService();

    if (service.isEmpty())
        return;

    QDBusInterface player(service, kRootPath, kPlayerInterface,
                          QDBusConnection::sessionBus());

    if (!player.isValid()) {
        qWarning() << "Impossibile raggiungere il lettore MPRIS:"
                   << service;
        return;
    }

    const QDBusMessage result = player.call(method);

    if (result.type() == QDBusMessage::ErrorMessage) {
        qWarning() << "Errore durante l'esecuzione del comando MPRIS:"
                   << method << result.errorMessage();
    }
}

void MediaController::adjustVolume(double offset)
{
    const QString service = currentService();

    if (service.isEmpty())
        return;

    QDBusInterface player(service, kRootPath, kPlayerInterface,
                          QDBusConnection::sessionBus());

    if (!player.isValid()) {
        qWarning() << "Impossibile raggiungere il lettore MPRIS:"
                   << service;
        return;
    }

    const QVariant currentVolume = player.property("Volume");

    if (!currentVolume.isValid()) {
        qWarning() << "Proprietà Volume non disponibile per:"
                   << service;
        return;
    }

    setPlayerVolume(currentVolume.toDouble() + offset);
}

void MediaController::setPlayerVolume(double volume)
{
    const QString service = currentService();

    if (service.isEmpty())
        return;

    volume = qBound(0.0, volume, 1.0);

    if (volume > 0.0)
        m_previousVolume = volume;

    QDBusInterface properties(
        service,
        kPropertiesPath,
        kPropertiesInterface,
        QDBusConnection::sessionBus());

    const QDBusReply<void> reply =
        properties.call(
            QStringLiteral("Set"),
            QString::fromLatin1(kPlayerInterface),
            QStringLiteral("Volume"),
            QVariant::fromValue(QDBusVariant(volume)));

    if (!reply.isValid()) {
        qWarning() << "Errore durante la modifica del volume:"
                   << reply.error().message();
    }
}

void MediaController::toggleMute()
{
    const QString service = currentService();

    if (service.isEmpty())
        return;

    QDBusInterface player(
        service, kRootPath, kPlayerInterface,
        QDBusConnection::sessionBus());

    if (!player.isValid())
        return;

    const QVariant currentVolume = player.property("Volume");

    if (!currentVolume.isValid())
        return;

    const double volume = currentVolume.toDouble();

    if (volume > 0.0) {
        const double boundedVolume = qBound(0.0, volume, 1.0);
        m_previousVolume =
            boundedVolume >= 0.99
                ? 1.0
                : boundedVolume;
        setPlayerVolume(0.0);
    } else {
        setPlayerVolume(m_previousVolume);
    }
}

void MediaController::seekBy(qint64 offset)
{
    const QString service = currentService();
    if (service.isEmpty())
        return;

    QDBusInterface player(service, kRootPath, kPlayerInterface,
                          QDBusConnection::sessionBus());
    if (!player.isValid()) {
        qWarning() << "Impossibile raggiungere il lettore MPRIS:" << service;
        return;
    }

    if (!player.property("CanSeek").toBool()) {
        qInfo() << "Il lettore MPRIS non supporta la ricerca:" << service;
        return;
    }

    const QDBusReply<void> reply =
        player.call(QStringLiteral("Seek"), offset);
    if (!reply.isValid())
        qWarning() << "Errore durante la ricerca MPRIS:"
                   << reply.error().message();
}

void MediaController::seekTo(int position)
{
    if (m_updatingSlider)
        return;

    const QString service = currentService();

    if (service.isEmpty())
        return;

    QDBusInterface player(
        service,
        kRootPath,
        kPlayerInterface,
        QDBusConnection::sessionBus());

    if (!player.isValid()) {
        qWarning() << "Impossibile raggiungere il lettore MPRIS:"
                   << service;
        return;
    }

    if (!player.property("CanSeek").toBool()) {
        qWarning() << "Il lettore non supporta la ricerca:" << service;
        return;
    }

    const QVariantMap data = metadata(player);
    const qint64 duration = dbusInteger(data.value("mpris:length"));

    if (duration <= 0)
        return;

    const QVariant trackId =
        unwrapDbusValue(data.value("mpris:trackid"));

    const QString trackPath =
        trackId.canConvert<QDBusObjectPath>()
            ? trackId.value<QDBusObjectPath>().path()
            : trackId.toString();

    static const QRegularExpression objectPathPattern(
        QStringLiteral("^/(?:[A-Za-z0-9_]+(?:/[A-Za-z0-9_]+)*)?$"));

    if (!objectPathPattern.match(trackPath).hasMatch()) {
        qWarning() << "Track ID MPRIS non valido:" << trackId;
        return;
    }

    const QDBusObjectPath path(trackPath);
    const int boundedPosition = qBound(0, position, 1000);

    const qint64 targetPosition =
        duration * boundedPosition / 1000;

    const QDBusMessage result =
        player.call(
            QStringLiteral("SetPosition"),
            path,
            targetPosition);

    if (result.type() == QDBusMessage::ErrorMessage) {
        qWarning() << "Errore durante SetPosition:"
                   << result.errorMessage();
    }
}

QString MediaController::formatTime(qint64 microseconds) const
{
    const qint64 seconds = qMax<qint64>(0, microseconds / 1000000);
    return QStringLiteral("%1:%2")
        .arg(seconds / 60, 2, 10, QLatin1Char('0'))
        .arg(seconds % 60, 2, 10, QLatin1Char('0'));
}

void MediaController::showController()
{
    show();
    raise();
    activateWindow();
}

void MediaController::toggleVisibility()
{
    if (isVisible())
        hide();
    else
        showController();
}
