#include "mediacontroller.h"
#include "thememanager.h"

#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QColor>
#include <QComboBox>
#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDebug>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QFont>
#include <QFontMetrics>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QHash>
#include <QIcon>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeySequence>
#include <QLabel>
#include <QLinearGradient>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPixmap>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QShortcut>
#include <QSize>
#include <QSlider>
#include <QStringList>
#include <QStyle>
#include <QStyleOptionSlider>
#include <QSystemTrayIcon>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>
#include <QVariantMap>

namespace {

enum class MediaGlyph {
    Play,
    Pause,
    Previous,
    Next,
    Rewind,
    FastForward,
    Shuffle,
    Repeat,
    RepeatOne,
    VolumeHigh,
    VolumeDown,
    VolumeUp,
    VolumeMuted,
    Refresh,
    Minimize,
    Quit,
    More,
    ChevronDown
};

QIcon drawMediaGlyph(MediaGlyph glyph, const QColor &color, int size, qreal dpr = 1.0)
{
    const int px = qRound(size * dpr);
    QPixmap pixmap(px, px);
    pixmap.setDevicePixelRatio(dpr);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);

    QPen strokePen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    painter.setPen(strokePen);
    painter.setBrush(color);

    const qreal s = static_cast<qreal>(size);
    const qreal c = s / 2.0;

    switch (glyph) {
    case MediaGlyph::Play: {
        painter.setPen(Qt::NoPen);
        QPainterPath path;
        const qreal r = s * 0.34;
        // Leggero offset a destra (+0.05 * s) per centratura ottica del triangolo
        const qreal cx = c + s * 0.05;
        path.moveTo(cx - r * 0.72, c - r);
        path.lineTo(cx + r * 0.95, c);
        path.lineTo(cx - r * 0.72, c + r);
        path.closeSubpath();
        painter.drawPath(path);
        break;
    }
    case MediaGlyph::Pause: {
        painter.setPen(Qt::NoPen);
        const qreal barW = s * 0.14;
        const qreal barH = s * 0.52;
        const qreal gap = s * 0.14;
        const qreal top = c - barH / 2.0;
        painter.drawRoundedRect(QRectF(c - gap / 2.0 - barW, top, barW, barH), 1.6, 1.6);
        painter.drawRoundedRect(QRectF(c + gap / 2.0, top, barW, barH), 1.6, 1.6);
        break;
    }
    case MediaGlyph::Previous: {
        painter.setPen(Qt::NoPen);
        const qreal barW = s * 0.10;
        const qreal h = s * 0.46;
        const qreal top = c - h / 2.0;
        painter.drawRoundedRect(QRectF(c - s * 0.28, top, barW, h), 1.2, 1.2);

        QPainterPath tri;
        tri.moveTo(c + s * 0.28, top);
        tri.lineTo(c - s * 0.12, c);
        tri.lineTo(c + s * 0.28, top + h);
        tri.closeSubpath();
        painter.drawPath(tri);
        break;
    }
    case MediaGlyph::Next: {
        painter.setPen(Qt::NoPen);
        const qreal barW = s * 0.10;
        const qreal h = s * 0.46;
        const qreal top = c - h / 2.0;
        painter.drawRoundedRect(QRectF(c + s * 0.28 - barW, top, barW, h), 1.2, 1.2);

        QPainterPath tri;
        tri.moveTo(c - s * 0.28, top);
        tri.lineTo(c + s * 0.12, c);
        tri.lineTo(c - s * 0.28, top + h);
        tri.closeSubpath();
        painter.drawPath(tri);
        break;
    }
    case MediaGlyph::Rewind: {
        painter.setPen(Qt::NoPen);
        const qreal h = s * 0.42;
        const qreal top = c - h / 2.0;
        for (int i = 0; i < 2; ++i) {
            const qreal offset = (i == 0) ? -s * 0.04 : s * 0.24;
            QPainterPath tri;
            tri.moveTo(c + offset, top);
            tri.lineTo(c + offset - s * 0.26, c);
            tri.lineTo(c + offset, top + h);
            tri.closeSubpath();
            painter.drawPath(tri);
        }
        break;
    }
    case MediaGlyph::FastForward: {
        painter.setPen(Qt::NoPen);
        const qreal h = s * 0.42;
        const qreal top = c - h / 2.0;
        for (int i = 0; i < 2; ++i) {
            const qreal offset = (i == 0) ? -s * 0.24 : s * 0.04;
            QPainterPath tri;
            tri.moveTo(c + offset, top);
            tri.lineTo(c + offset + s * 0.26, c);
            tri.lineTo(c + offset, top + h);
            tri.closeSubpath();
            painter.drawPath(tri);
        }
        break;
    }
    case MediaGlyph::Shuffle: {
        painter.save();
        painter.scale(s / 20.0, s / 20.0);

        QPainterPath path;
        path.moveTo(3, 6);
        path.lineTo(5, 6);
        path.cubicTo(9, 6, 11, 14, 15, 14);
        path.lineTo(17, 14);

        path.moveTo(14, 11);
        path.lineTo(17, 14);
        path.lineTo(14, 17);

        path.moveTo(3, 14);
        path.lineTo(5, 14);
        path.cubicTo(7, 14, 9, 6, 15, 6);
        path.lineTo(17, 6);

        path.moveTo(14, 3);
        path.lineTo(17, 6);
        path.lineTo(14, 9);

        painter.drawPath(path);
        painter.restore();
        break;
    }
    case MediaGlyph::Repeat: {
        painter.save();
        painter.scale(s / 24.0, s / 24.0);

        QPainterPath path;
        // Freccia superiore
        path.moveTo(5, 7);
        path.lineTo(18, 7);
        path.lineTo(18, 3);
        path.lineTo(23, 8);
        path.lineTo(18, 13);
        path.lineTo(18, 9);
        path.lineTo(5, 9);

        // Freccia inferiore
        path.moveTo(19, 17);
        path.lineTo(6, 17);
        path.lineTo(6, 21);
        path.lineTo(1, 16);
        path.lineTo(6, 11);
        path.lineTo(6, 15);
        path.lineTo(19, 15);

        painter.drawPath(path);

        painter.restore();
        break;
    }
    case MediaGlyph::RepeatOne: {
        painter.save();
        painter.scale(s / 24.0, s / 24.0);

        QPainterPath path;
        // Freccia superiore
        path.moveTo(5, 7);
        path.lineTo(18, 7);
        path.lineTo(18, 3);
        path.lineTo(23, 8);
        path.lineTo(18, 13);
        path.lineTo(18, 9);
        path.lineTo(5, 9);

        // Freccia inferiore
        path.moveTo(19, 17);
        path.lineTo(6, 17);
        path.lineTo(6, 21);
        path.lineTo(1, 16);
        path.lineTo(6, 11);
        path.lineTo(6, 15);
        path.lineTo(19, 15);

        painter.drawPath(path);

        // Numero 1 in alto a destra
        painter.setPen(color);
        painter.setFont(QFont(QStringLiteral("Sans Serif"), 15, QFont::Bold));
        painter.drawText(QRectF(15, 0, 9, 12),
                         Qt::AlignCenter,
                         QStringLiteral("1"));

        painter.restore();
        break;
    }
    case MediaGlyph::VolumeHigh:
    case MediaGlyph::VolumeDown:
    case MediaGlyph::VolumeUp:
    case MediaGlyph::VolumeMuted: {
        painter.setPen(Qt::NoPen);
        QPainterPath speaker;
        speaker.moveTo(s * 0.16, c - s * 0.14);
        speaker.lineTo(s * 0.30, c - s * 0.14);
        speaker.lineTo(s * 0.48, c - s * 0.28);
        speaker.lineTo(s * 0.48, c + s * 0.28);
        speaker.lineTo(s * 0.30, c + s * 0.14);
        speaker.lineTo(s * 0.16, c + s * 0.14);
        speaker.closeSubpath();
        painter.drawPath(speaker);

        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(color, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        if (glyph == MediaGlyph::VolumeHigh) {
            painter.drawArc(QRectF(s * 0.44, c - s * 0.16, s * 0.22, s * 0.32), -55 * 16, 110 * 16);
            painter.drawArc(QRectF(s * 0.46, c - s * 0.28, s * 0.36, s * 0.56), -55 * 16, 110 * 16);
        } else if (glyph == MediaGlyph::VolumeMuted) {
            painter.drawLine(QPointF(s * 0.60, c - s * 0.13), QPointF(s * 0.82, c + s * 0.13));
            painter.drawLine(QPointF(s * 0.82, c - s * 0.13), QPointF(s * 0.60, c + s * 0.13));
        } else {
            const qreal x = s * 0.72;
            const qreal halfWidth = s * 0.11;

            painter.drawLine(
                QPointF(x - halfWidth, c),
                QPointF(x + halfWidth, c));

            if (glyph == MediaGlyph::VolumeUp) {
                painter.drawLine(
                    QPointF(x, c - halfWidth),
                    QPointF(x, c + halfWidth));
            }
        }
        break;
    }
    case MediaGlyph::Refresh: {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(color, 1.75, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const QRectF arcRect(s * 0.20, s * 0.20, s * 0.60, s * 0.60);
        painter.drawArc(arcRect, 35 * 16, 285 * 16);

        // Punta della freccia
        const QPointF tip(s * 0.76, s * 0.34);
        painter.drawLine(tip, QPointF(tip.x() - s * 0.16, tip.y() - s * 0.02));
        painter.drawLine(tip, QPointF(tip.x() - s * 0.02, tip.y() - s * 0.16));
        break;
    }
    case MediaGlyph::Minimize: {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(color, 1.85, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawLine(QPointF(s * 0.24, c - s * 0.08), QPointF(c, c + s * 0.14));
        painter.drawLine(QPointF(c, c + s * 0.14), QPointF(s * 0.76, c - s * 0.08));
        break;
    }
    case MediaGlyph::Quit: {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(color, 1.85, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        const qreal m = s * 0.27;
        painter.drawLine(QPointF(m, m), QPointF(s - m, s - m));
        painter.drawLine(QPointF(s - m, m), QPointF(m, s - m));
        break;
    }
    case MediaGlyph::More: {
        painter.setPen(Qt::NoPen);
        const qreal radius = s * 0.08;
        for (const qreal y : {s * 0.22, c, s * 0.78})
            painter.drawEllipse(QPointF(c, y), radius, radius);
        break;
    }
    case MediaGlyph::ChevronDown: {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(color, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawLine(QPointF(s * 0.26, c - s * 0.10), QPointF(c, c + s * 0.14));
        painter.drawLine(QPointF(c, c + s * 0.14), QPointF(s * 0.74, c - s * 0.10));
        break;
    }
    }

    return QIcon(pixmap);
}

QPixmap makeRoundedArtwork(
    const QPixmap &source,
    const QSize &targetSize,
    int radius,
    qreal dpr,
    const QColor &backgroundColor,
    const QColor &accentColor,
    const QColor &ringColor,
    const QColor &noteColor,
    const QColor &borderColor)
{
    const QSize physicalSize(
        qRound(targetSize.width() * dpr),
        qRound(targetSize.height() * dpr));

    QPixmap output(physicalSize);
    output.setDevicePixelRatio(dpr);
    output.fill(Qt::transparent);

    QPainter painter(&output);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QPainterPath clipPath;
    clipPath.addRoundedRect(QRectF(0, 0, targetSize.width(), targetSize.height()), radius, radius);
    painter.setClipPath(clipPath);

    if (!source.isNull()) {
        const QPixmap scaled = source.scaled(
            physicalSize,
            Qt::KeepAspectRatioByExpanding,
            Qt::SmoothTransformation);

        const int offsetX = (scaled.width() - physicalSize.width()) / 2;
        const int offsetY = (scaled.height() - physicalSize.height()) / 2;
        painter.drawPixmap(
            QRect(0, 0, targetSize.width(), targetSize.height()),
            scaled,
            QRect(offsetX, offsetY, physicalSize.width(), physicalSize.height()));
    } else {
        // Placeholder con colori personalizzati del tema
        QColor baseBg = backgroundColor;
        QColor accent = accentColor;
        accent.setAlpha(48);

        QLinearGradient grad(0, 0, targetSize.width(), targetSize.height());
        grad.setColorAt(0.0, baseBg.lighter(108));
        grad.setColorAt(1.0, accent);
        painter.fillRect(QRectF(0, 0, targetSize.width(), targetSize.height()), grad);

        // Cerchio vinile centrale sottile
        QColor ring = ringColor;
        ring.setAlpha(55);
        painter.setPen(QPen(ring, 1.5));
        painter.setBrush(Qt::NoBrush);
        const qreal cx = targetSize.width() / 2.0;
        const qreal cy = targetSize.height() / 2.0;
        painter.drawEllipse(QPointF(cx, cy), 34.0, 34.0);

        // Nota musicale
        QColor note = noteColor;
        note.setAlpha(140);
        painter.setPen(Qt::NoPen);
        painter.setBrush(note);
        painter.drawEllipse(QPointF(cx - 7.0, cy + 11.0), 6.5, 5.0);
        painter.drawEllipse(QPointF(cx + 9.0, cy + 8.0), 6.5, 5.0);
        painter.drawRoundedRect(QRectF(cx - 2.3, cy - 13.0, 2.6, 24.0), 1.2, 1.2);
        painter.drawRoundedRect(QRectF(cx + 13.7, cy - 16.0, 2.6, 24.0), 1.2, 1.2);

        QPainterPath beam;
        beam.moveTo(cx - 2.3, cy - 13.0);
        beam.lineTo(cx + 16.3, cy - 16.5);
        beam.lineTo(cx + 16.3, cy - 11.5);
        beam.lineTo(cx - 2.3, cy - 8.0);
        beam.closeSubpath();
        painter.drawPath(beam);
    }

    // Bordo interno sottilissimo per definire la copertina su qualsiasi sfondo
    painter.setClipping(false);
    QColor artworkBorder = borderColor;
    artworkBorder.setAlpha(45);
    painter.setPen(QPen(artworkBorder, 1.0));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(
        QRectF(0.5, 0.5, targetSize.width() - 1.0, targetSize.height() - 1.0),
        radius,
        radius);

    return output;
}

QString formatPlayerDisplayName(const QString &service)
{
    QString raw = service.mid(QStringLiteral("org.mpris.MediaPlayer2.").length());
    // Rimuove suffissi tecnici come ".instance_1_42" o ".instance1234"
    raw.remove(QRegularExpression(QStringLiteral("\\.instance.*$"),
                                  QRegularExpression::CaseInsensitiveOption));
    raw.replace(QLatin1Char('_'), QLatin1Char(' '));
    raw.replace(QLatin1Char('-'), QLatin1Char(' '));

    if (!raw.isEmpty())
        raw[0] = raw[0].toUpper();

    return raw;
}

QString elideMultiline(const QString &text, const QFont &font, int maxWidth, int maxLines)
{
    if (text.isEmpty() || maxWidth <= 20)
        return text;

    const QFontMetrics fm(font);
    if (fm.horizontalAdvance(text) <= maxWidth)
        return text;

    if (maxLines <= 1)
        return fm.elidedText(text, Qt::ElideRight, maxWidth);

    // Per 2 righe, elide se supera circa 1.85x della larghezza singola
    return fm.elidedText(text, Qt::ElideRight, qRound(maxWidth * 1.85));
}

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

        QSlider::mousePressEvent(event);
    }
};

constexpr auto kRootPath = "/org/mpris/MediaPlayer2";
constexpr auto kPlayerInterface = "org.mpris.MediaPlayer2.Player";
constexpr auto kPropertiesInterface = "org.freedesktop.DBus.Properties";
constexpr auto kPropertiesPath = "/org/mpris/MediaPlayer2";
constexpr qint64 kSeekStepMicroseconds = 5'000'000;
constexpr qint64 kLongSeekStepMicroseconds = 30'000'000;
constexpr int kArtworkSize = 124;
constexpr int kArtworkRadius = 14;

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

    const QDBusReply<QVariantMap> reply =
        properties.call(
            QStringLiteral("GetAll"),
            QString::fromLatin1(kPlayerInterface));

    if (!reply.isValid()) {
        qWarning() << "Errore nella lettura delle proprietà MPRIS:"
                   << reply.error().message();
        return {};
    }

    QVariant value =
        reply.value().value(QStringLiteral("Metadata"));

    if (!value.isValid()) {
        qWarning() << "La proprietà Metadata non è disponibile per:"
                   << player.service();
        return {};
    }

    while (value.userType() == qMetaTypeId<QDBusVariant>()) {
        value = value.value<QDBusVariant>().variant();
    }

    if (value.canConvert<QVariantMap>()) {
        const QVariantMap map = value.toMap();

        if (!map.isEmpty())
            return map;
    }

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

} // namespace

MediaController::MediaController(QWidget *parent)
    : QMainWindow(parent)
{
    QDBusConnection::sessionBus().registerObject(
        QStringLiteral("/MediaController"),
        QStringLiteral("org.MprisMediaController.standalone"),
        this,
        QDBusConnection::ExportScriptableSlots);

    setWindowTitle(QStringLiteral("MPRIS Media Controller"));

    // Scorciatoie da tastiera
    auto *quitShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Q), this);
    connect(quitShortcut, &QShortcut::activated, qApp, &QApplication::quit);

    auto *refreshShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_R), this);
    refreshShortcut->setContext(Qt::WindowShortcut);
    connect(refreshShortcut, &QShortcut::activated,
            this, &MediaController::refreshCurrentPlayer);

    auto *stopShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_S), this);
    stopShortcut->setContext(Qt::WindowShortcut);
    connect(stopShortcut, &QShortcut::activated,
            this, [this]() { callPlayer(QStringLiteral("Stop")); });

    auto *volumeUpShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Up), this);
    volumeUpShortcut->setContext(Qt::WindowShortcut);
    connect(volumeUpShortcut, &QShortcut::activated,
            this, [this]() { adjustVolume(0.05); });

    auto *volumeDownShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Down), this);
    volumeDownShortcut->setContext(Qt::WindowShortcut);
    connect(volumeDownShortcut, &QShortcut::activated,
            this, [this]() { adjustVolume(-0.05); });

    auto *muteShortcut = new QShortcut(QKeySequence(Qt::Key_M), this);
    muteShortcut->setContext(Qt::WindowShortcut);
    connect(muteShortcut, &QShortcut::activated,
            this, &MediaController::toggleMute);

    auto *playPauseShortcut = new QShortcut(QKeySequence(Qt::Key_Space), this);
    playPauseShortcut->setContext(Qt::WindowShortcut);
    connect(playPauseShortcut, &QShortcut::activated,
            this, [this]() { callPlayer(QStringLiteral("PlayPause")); });

    auto *nextShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Right), this);
    nextShortcut->setContext(Qt::WindowShortcut);
    connect(nextShortcut, &QShortcut::activated,
            this, [this]() { callPlayer(QStringLiteral("Next")); });

    auto *previousShortcut = new QShortcut(QKeySequence(Qt::CTRL | Qt::Key_Left), this);
    previousShortcut->setContext(Qt::WindowShortcut);
    connect(previousShortcut, &QShortcut::activated,
            this, [this]() { callPlayer(QStringLiteral("Previous")); });

    auto *rewindShortcut = new QShortcut(QKeySequence(Qt::SHIFT | Qt::Key_Left), this);
    rewindShortcut->setContext(Qt::WindowShortcut);
    connect(rewindShortcut, &QShortcut::activated,
            this, [this]() { seekBy(-kSeekStepMicroseconds); });

    auto *forwardShortcut = new QShortcut(QKeySequence(Qt::SHIFT | Qt::Key_Right), this);
    forwardShortcut->setContext(Qt::WindowShortcut);
    connect(forwardShortcut, &QShortcut::activated,
            this, [this]() { seekBy(kSeekStepMicroseconds); });

    auto *longRewindShortcut =
        new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Left), this);
    longRewindShortcut->setContext(Qt::WindowShortcut);
    connect(longRewindShortcut, &QShortcut::activated,
            this, [this]() { seekBy(-kLongSeekStepMicroseconds); });

    auto *longForwardShortcut =
        new QShortcut(QKeySequence(Qt::CTRL | Qt::SHIFT | Qt::Key_Right), this);
    longForwardShortcut->setContext(Qt::WindowShortcut);
    connect(longForwardShortcut, &QShortcut::activated,
            this, [this]() { seekBy(kLongSeekStepMicroseconds); });

    auto *escapeShortcut = new QShortcut(QKeySequence(Qt::Key_Escape), this);
    escapeShortcut->setContext(Qt::WindowShortcut);
    connect(escapeShortcut, &QShortcut::activated,
            this, [this]() { hide(); });

    setWindowFlags(Qt::Tool | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_QuitOnClose, false);
    setAttribute(Qt::WA_TranslucentBackground);

    // Finestra 486x376 con margine esterno 12px per permettere un'ombra morbida non tagliata
    setFixedSize(486, 376);

    auto *windowWrapper = new QWidget(this);
    auto *wrapperLayout = new QVBoxLayout(windowWrapper);
    wrapperLayout->setContentsMargins(12, 12, 12, 12);
    wrapperLayout->setSpacing(0);

    auto *cardWidget = new QWidget(windowWrapper);
    cardWidget->setObjectName(QStringLiteral("CardWidget"));
    cardWidget->setStyleSheet(QString());

    auto *cardShadow = new QGraphicsDropShadowEffect(cardWidget);
    cardShadow->setBlurRadius(24);
    cardShadow->setColor(QColor(0, 0, 0, 95));
    cardShadow->setOffset(0, 5);
    cardWidget->setGraphicsEffect(cardShadow);

    wrapperLayout->addWidget(cardWidget);
    setCentralWidget(windowWrapper);

    auto *mainLayout = new QVBoxLayout(cardWidget);
    mainLayout->setContentsMargins(18, 14, 18, 12);
    mainLayout->setSpacing(0);

    // --- 1. HEADER: Selettore Player + Badge Stato ---
    m_playerSelector = new QComboBox(cardWidget);
    m_playerSelector->setIconSize(QSize(18, 18));
    m_playerSelector->setMaximumWidth(230);
    m_playerSelector->setFocusPolicy(Qt::NoFocus);
    m_playerSelector->setCursor(Qt::PointingHandCursor);
    m_playerSelector->view()->setCursor(Qt::PointingHandCursor);

    m_statusBadge = new QLabel(cardWidget);
    m_statusBadge->setAlignment(Qt::AlignCenter);

    auto *headerLayout = new QHBoxLayout;
    headerLayout->setContentsMargins(0, 0, 0, 0);
    headerLayout->setSpacing(4);
    headerLayout->addWidget(m_playerSelector, 0, Qt::AlignLeft | Qt::AlignVCenter);
    headerLayout->addStretch();
    headerLayout->addWidget(m_statusBadge, 0, Qt::AlignRight | Qt::AlignVCenter);

    // --- 2. SEZIONE CENTRALE: Artwork + Metadati ---
    m_artworkLabel = new QLabel(cardWidget);
    m_artworkLabel->setFixedSize(kArtworkSize, kArtworkSize);
    m_artworkLabel->setAlignment(Qt::AlignCenter);
    m_artworkLabel->setStyleSheet(QStringLiteral("background: transparent;"));

    auto *artworkShadow = new QGraphicsDropShadowEffect(m_artworkLabel);
    artworkShadow->setBlurRadius(18);
    artworkShadow->setColor(QColor(0, 0, 0, 85));
    artworkShadow->setOffset(0, 5);
    m_artworkLabel->setGraphicsEffect(artworkShadow);

    m_titleLabel = new QLabel(cardWidget);
    m_titleLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_titleLabel->setWordWrap(true);
    m_titleLabel->setStyleSheet(QStringLiteral(
        "font-size: 18px; font-weight: 800; color: palette(text);"));

    m_artistLabel = new QLabel(cardWidget);
    m_artistLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_artistLabel->setMinimumHeight(20);
    m_artistLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_artistLabel->setStyleSheet(
        "font-size: 13px;"
        "font-weight: 600;"
        "color: #FFFFFF;");

    m_albumLabel = new QLabel(cardWidget);
    m_albumLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_albumLabel->setMinimumHeight(20);
    m_albumLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_albumLabel->setStyleSheet(
        "font-size: 12px;"
        "font-weight: 400;"
        "color: #B0B0B0;");

    m_technicalLabel = new QLabel(cardWidget);
    m_technicalLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_technicalLabel->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
    m_technicalLabel->setStyleSheet(QStringLiteral(
        "font-size: 10.5px;"
        "font-weight: 600;"
        "color: palette(mid);"
        "background: rgba(128, 128, 128, 0.12);"
        "border-radius: 6px;"
        "padding: 2px 7px;"));
    m_technicalLabel->hide();

    auto *detailsLayout = new QVBoxLayout;
    detailsLayout->setAlignment(Qt::AlignVCenter);
    detailsLayout->setSpacing(4);
    detailsLayout->addWidget(m_titleLabel);
    detailsLayout->addWidget(m_artistLabel);
    detailsLayout->addWidget(m_albumLabel);
    detailsLayout->addSpacing(2);
    detailsLayout->addWidget(m_technicalLabel, 0, Qt::AlignLeft);

    auto *contentLayout = new QHBoxLayout;
    contentLayout->setSpacing(16);
    contentLayout->addWidget(m_artworkLabel);
    contentLayout->addLayout(detailsLayout, 1);

    // --- 3. BARRA DI AVANZAMENTO + TEMPI DIVISI ---
    m_positionSlider = new ClickableSeekSlider(Qt::Horizontal, cardWidget);
    m_positionSlider->setRange(0, 1000);
    m_positionSlider->setFocusPolicy(Qt::NoFocus);
    m_positionSlider->setCursor(Qt::PointingHandCursor);

    m_timeLabel = new QLabel(QStringLiteral("--:--"), cardWidget);
    m_timeLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_timeLabel->setStyleSheet(QStringLiteral(
        "font-size: 11px; font-family: monospace; color: palette(mid);"));

    m_durationLabel = new QLabel(QStringLiteral("--:--"), cardWidget);
    m_durationLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_durationLabel->setStyleSheet(QStringLiteral(
        "font-size: 11px; font-family: monospace; color: palette(mid);"));

    auto *timestampsLayout = new QHBoxLayout;
    timestampsLayout->setContentsMargins(2, 0, 2, 0);
    timestampsLayout->addWidget(m_timeLabel);
    timestampsLayout->addStretch();
    timestampsLayout->addWidget(m_durationLabel);

    auto *progressLayout = new QVBoxLayout;
    progressLayout->setContentsMargins(0, 12, 0, 0);
    progressLayout->setSpacing(2);
    progressLayout->addWidget(m_positionSlider);
    progressLayout->addLayout(timestampsLayout);

    // --- 4. CONTROLLI DI RIPRODUZIONE ---
    m_repeatButton = new QPushButton(cardWidget);
    m_rewindButton = new QPushButton(cardWidget);
    m_previousButton = new QPushButton(cardWidget);
    m_playPauseButton = new QPushButton(cardWidget);
    m_nextButton = new QPushButton(cardWidget);
    m_fastForwardButton = new QPushButton(cardWidget);
    m_shuffleButton = new QPushButton(cardWidget);

    const QList<QPushButton *> transportButtons = {
        m_repeatButton,
        m_previousButton,
        m_rewindButton,
        m_playPauseButton,
        m_fastForwardButton,
        m_nextButton,
        m_shuffleButton
    };
    for (QPushButton *btn : transportButtons) {
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setCursor(Qt::PointingHandCursor);
    }

    m_rewindButton->setIconSize(QSize(18, 18));
    m_previousButton->setIconSize(QSize(20, 20));
    m_playPauseButton->setIconSize(QSize(24, 24));
    m_nextButton->setIconSize(QSize(20, 20));
    m_fastForwardButton->setIconSize(QSize(18, 18));

    m_rewindButton->setToolTip(
        QStringLiteral("Indietro veloce: clic -5s, tieni premuto per riavvolgere"));
    m_previousButton->setToolTip(QStringLiteral("Brano precedente (Ctrl+Sinistra)"));
    m_playPauseButton->setToolTip(QStringLiteral("Play / Pausa (Spazio)"));
    m_nextButton->setToolTip(QStringLiteral("Brano successivo (Ctrl+Destra)"));
    m_fastForwardButton->setToolTip(
        QStringLiteral("Avanti veloce: clic +5s, tieni premuto per avanzare"));
    m_repeatButton->setToolTip(QStringLiteral("Ripetizione"));
    m_shuffleButton->setToolTip(QStringLiteral("Riproduzione casuale"));

    auto *buttonsLayout = new QHBoxLayout;
    buttonsLayout->setSpacing(10);
    buttonsLayout->addStretch(1);
    buttonsLayout->addWidget(m_repeatButton, 0, Qt::AlignVCenter);
    buttonsLayout->addWidget(m_previousButton, 0, Qt::AlignVCenter);
    buttonsLayout->addWidget(m_rewindButton, 0, Qt::AlignVCenter);
    buttonsLayout->addWidget(m_playPauseButton, 0, Qt::AlignVCenter);
    buttonsLayout->addWidget(m_fastForwardButton, 0, Qt::AlignVCenter);
    buttonsLayout->addWidget(m_nextButton, 0, Qt::AlignVCenter);
    buttonsLayout->addWidget(m_shuffleButton, 0, Qt::AlignVCenter);
    buttonsLayout->addStretch(1);

    // --- 5. RIGA VOLUME ---
    m_muteButton = new QPushButton(cardWidget);
    m_muteButton->setFixedSize(28, 28);
    m_muteButton->setFocusPolicy(Qt::NoFocus);
    m_muteButton->setCursor(Qt::PointingHandCursor);
    m_muteButton->setIconSize(QSize(17, 17));
    m_muteButton->setToolTip(QStringLiteral("Attiva / Disattiva audio (M)"));

    m_volumeDownButton = new QPushButton(cardWidget);
    m_volumeUpButton = new QPushButton(cardWidget);

    for (QPushButton *button : {m_volumeDownButton, m_volumeUpButton}) {
        button->setFixedSize(28, 28);
        button->setIconSize(QSize(17, 17));
        button->setFocusPolicy(Qt::NoFocus);
        button->setCursor(Qt::PointingHandCursor);
    }

    m_volumeDownButton->setToolTip(QStringLiteral("Abbassa volume del 5% (Ctrl+Giù)"));
    m_volumeUpButton->setToolTip(QStringLiteral("Aumenta volume del 5% (Ctrl+Su)"));

    m_volumeSlider = new QSlider(Qt::Horizontal, cardWidget);
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(100);
    m_volumeSlider->setFocusPolicy(Qt::NoFocus);
    m_volumeSlider->setCursor(Qt::PointingHandCursor);

    m_volumeLabel = new QLabel(QStringLiteral("100%"), cardWidget);
    m_volumeLabel->setMinimumWidth(38);
    m_volumeLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_volumeLabel->setStyleSheet(QStringLiteral(
        "font-size: 11px; font-family: monospace; color: palette(mid);"));

    auto *volumeLayout = new QHBoxLayout;
    volumeLayout->setSpacing(6);
    volumeLayout->addWidget(m_volumeDownButton);
    volumeLayout->addWidget(m_volumeSlider, 1);
    volumeLayout->addWidget(m_volumeUpButton);
    volumeLayout->addWidget(m_volumeLabel);
    volumeLayout->addSpacing(6);
    volumeLayout->addWidget(m_muteButton);

    // --- 6. AZIONI SECONDARIE ---
    m_hideButton = new QPushButton(QStringLiteral("Nascondi"), cardWidget);
    m_hideButton->setText(QString());
    m_hideButton->setFixedSize(28, 28);
    m_hideButton->setIconSize(QSize(16, 16));
    m_hideButton->setFocusPolicy(Qt::NoFocus);
    m_hideButton->setCursor(Qt::PointingHandCursor);
    m_hideButton->setToolTip(QStringLiteral("Riduci nella tray (Esc)"));

    m_quitButton = new QPushButton(QStringLiteral("Esci"), cardWidget);
    m_quitButton->setText(QString());
    m_quitButton->setFixedSize(28, 28);
    m_quitButton->setIconSize(QSize(16, 16));
    m_quitButton->setFocusPolicy(Qt::NoFocus);
    m_quitButton->setCursor(Qt::PointingHandCursor);
    m_quitButton->setToolTip(QStringLiteral("Chiudi completamente (Ctrl+Q)"));
    m_quitButton->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "    background: transparent;"
        "    border: none;"
        "    border-radius: 8px;"
        "    padding: 5px;"
        "    color: palette(mid);"
        "}"
        "QPushButton:hover {"
        "    background: rgba(220, 53, 69, 0.14);"
        "    color: #e05260;"
        "}"
        "QPushButton:pressed {"
        "    background: rgba(220, 53, 69, 0.24);"
        "}"));

    m_moreButton = new QPushButton(cardWidget);
    m_moreButton->setFixedSize(28, 28);
    m_moreButton->setIconSize(QSize(16, 16));
    m_moreButton->setFocusPolicy(Qt::NoFocus);
    m_moreButton->setCursor(Qt::PointingHandCursor);
    m_moreButton->setToolTip(QStringLiteral("Altre azioni"));
    m_moreButton->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "    background: transparent;"
        "    border: none;"
        "    border-radius: 8px;"
        "    padding: 5px;"
        "}"
        "QPushButton:hover {"
        "    background: rgba(128, 128, 128, 0.14);"
        "}"
        "QPushButton:pressed {"
        "    background: rgba(128, 128, 128, 0.24);"
        "}"));
    m_moreMenu = new QMenu(m_moreButton);
    m_refreshAction = m_moreMenu->addAction(
        QStringLiteral("Controlla player e info"));
    m_refreshAction->setToolTip(QStringLiteral(
        "Rileva i player disponibili e aggiorna i metadati in riproduzione (Ctrl+R)"));
    connect(m_moreButton, &QPushButton::clicked, this, [this]() {
        QPoint menuPosition = m_moreButton->mapToGlobal(
            QPoint(m_moreButton->width(), m_moreButton->height()));
        menuPosition.rx() -= m_moreMenu->sizeHint().width();
        m_moreMenu->popup(menuPosition);
    });

    headerLayout->addWidget(m_moreButton, 0, Qt::AlignVCenter);
    headerLayout->addWidget(m_hideButton, 0, Qt::AlignVCenter);
    headerLayout->addWidget(m_quitButton, 0, Qt::AlignVCenter);

    // --- ASSEMBLAGGIO LAYOUT ---
    mainLayout->addLayout(headerLayout);
    mainLayout->addSpacing(12);
    mainLayout->addLayout(contentLayout);
    mainLayout->addLayout(progressLayout);
    mainLayout->addSpacing(6);
    mainLayout->addLayout(buttonsLayout);
    mainLayout->addSpacing(8);
    mainLayout->addLayout(volumeLayout);

    // Connessioni segnali
    connect(m_playerSelector, &QComboBox::currentIndexChanged,
            this, &MediaController::updatePlayerView);
    connect(m_previousButton, &QPushButton::clicked,
            this, [this]() { callPlayer(QStringLiteral("Previous")); });
    connect(m_playPauseButton, &QPushButton::clicked,
            this, [this]() { callPlayer(QStringLiteral("PlayPause")); });
    connect(m_nextButton, &QPushButton::clicked,
            this, [this]() { callPlayer(QStringLiteral("Next")); });
    connect(m_repeatButton, &QPushButton::clicked,
            this, &MediaController::cycleRepeatMode);
    connect(m_shuffleButton, &QPushButton::clicked,
            this, &MediaController::toggleShuffle);
    connect(m_muteButton, &QPushButton::clicked,
            this, &MediaController::toggleMute);
    connect(m_volumeDownButton, &QPushButton::clicked,
            this, [this]() { adjustVolume(-0.05); });
    connect(m_volumeUpButton, &QPushButton::clicked,
            this, [this]() { adjustVolume(0.05); });
    connect(m_hideButton, &QPushButton::clicked,
            this, &QWidget::hide);
    connect(m_quitButton, &QPushButton::clicked,
            qApp, &QApplication::quit);

    connect(m_refreshAction, &QAction::triggered,
            this, [this]() {
                m_refreshAction->setEnabled(false);
                m_refreshAction->setText(QStringLiteral("Controllo player e info..."));
                m_moreButton->setEnabled(false);
                m_moreButton->setToolTip(QStringLiteral("Controllo player e info in corso..."));
                m_moreButton->setIcon(drawMediaGlyph(
                    MediaGlyph::Refresh,
                    m_themeManager->primaryText(),
                    16,
                    devicePixelRatioF()));

                QTimer::singleShot(0, this, [this]() {
                    refreshCurrentPlayer();

                    QTimer::singleShot(350, this, [this]() {
                        m_refreshAction->setText(QStringLiteral("Controlla player e info"));
                        m_refreshAction->setEnabled(true);
                        m_moreButton->setEnabled(true);
                        m_moreButton->setToolTip(QStringLiteral("Altre azioni"));
                        m_moreButton->setIcon(drawMediaGlyph(
                            MediaGlyph::More,
                            m_themeManager->primaryText(),
                            16,
                            devicePixelRatioF()));
                    });
                });
            });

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
                m_volumeLabel->setText(QStringLiteral("%1%").arg(value));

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

    // Gestione del tema
    m_themeManager = new ThemeManager(this);

    const QString themePath = QDir::cleanPath(
        QDir(QCoreApplication::applicationDirPath())
            .filePath("../test/settings/theme.json"));

    m_themeManager->loadTheme(themePath);

    connect(m_themeManager, &ThemeManager::themeChanged,
            this, [this]() {
                applyThemeStyles();
                updateSelectorStyle(m_playerSelector->count() > 1);
                applyDynamicIcons();
            });

    applyThemeStyles();
    applyDynamicIcons();
    refreshPlayers();
    updatePlayerView();
}

void MediaController::applyThemeStyles()
{
    const QColor fg = m_themeManager->primaryText();
    const QColor secondary = m_themeManager->secondaryText();
    const QColor surface = m_themeManager->surfaceBackground();
    const QColor border = m_themeManager->border();
    const QColor windowBg = m_themeManager->windowBackground();

    const QString secondaryColor = secondary.name(QColor::HexRgb);
    const QString primaryColor = fg.name(QColor::HexRgb);
    const QString surfaceColor = surface.name(QColor::HexRgb);
    const QString borderColor = border.name(QColor::HexRgb);
    const QString windowColor = windowBg.name(QColor::HexRgb);

    QWidget *cardWidget = findChild<QWidget *>(
        QStringLiteral("CardWidget"));

    QWidget *windowWrapper = centralWidget();

    if (windowWrapper) {
        windowWrapper->setAttribute(Qt::WA_TranslucentBackground);

        windowWrapper->setStyleSheet(QStringLiteral(
            "background-color: %1;"
            "border: none;").arg(windowColor));
    }

    if (cardWidget) {
        cardWidget->setStyleSheet(QStringLiteral(
            "#CardWidget {"
            "    background-color: %1;"
            "    border-radius: 18px;"
            "    border: 1px solid %2;"
            "}").arg(surfaceColor, borderColor));
    }

    m_titleLabel->setStyleSheet(QStringLiteral(
        "font-size: 18px;"
        "font-weight: 800;"
        "color: %1;").arg(primaryColor));

    m_artistLabel->setStyleSheet(QStringLiteral(
        "font-size: 13px;"
        "font-weight: 600;"
        "color: %1;").arg(primaryColor));

    m_albumLabel->setStyleSheet(QStringLiteral(
        "font-size: 12px;"
        "font-weight: 400;"
        "color: %1;").arg(secondaryColor));

    const QString mutedRgba = QStringLiteral("rgba(%1, %2, %3, 195)")
                                  .arg(fg.red())
                                  .arg(fg.green())
                                  .arg(fg.blue());
    const QString monoStyle = QStringLiteral(
        "font-size: 11px; font-family: monospace; color: %1;");
    const QString primaryMonoStyle = monoStyle.arg(primaryColor);
    m_timeLabel->setStyleSheet(primaryMonoStyle);
    m_durationLabel->setStyleSheet(primaryMonoStyle);
    m_volumeLabel->setStyleSheet(primaryMonoStyle);

    m_technicalLabel->setStyleSheet(QStringLiteral(
        "font-size: 10.5px;"
        "font-weight: 600;"
        "color: %1;"
        "background: rgba(%2, %3, %4, 0.12);"
        "border-radius: 6px;"
        "padding: 2px 7px;")
        .arg(secondaryColor)
        .arg(border.red())
        .arg(border.green())
        .arg(border.blue()));

    const QColor accent = m_themeManager->accent();
    const QString accentSubtle = QStringLiteral("rgba(%1, %2, %3, 0.15)")
                                     .arg(accent.red()).arg(accent.green()).arg(accent.blue());
    const QString accentHover = QStringLiteral("rgba(%1, %2, %3, 0.25)")
                                    .arg(accent.red()).arg(accent.green()).arg(accent.blue());
    const QString accentBorder = QStringLiteral("rgba(%1, %2, %3, 0.45)")
                                     .arg(accent.red()).arg(accent.green()).arg(accent.blue());

    // --- SLIDER ---
    const QColor track = border;
    const QString trackColor = QStringLiteral("rgba(%1, %2, %3, 75)")
                                   .arg(track.red())
                                   .arg(track.green())
                                   .arg(track.blue());

    const QString accentColor = accent.name(QColor::HexRgb);
    const QString handleColor = fg.name(QColor::HexRgb);

    const QString sliderStyle = QStringLiteral(
        "QSlider {"
        "    background-color: transparent;"
        "    border: none;"
        "    padding: 0px;"
        "}"
        "QSlider::groove:horizontal {"
        "    background-color: %1;"
        "    border: none;"
        "    height: 4px;"
        "    border-radius: 2px;"
        "}"
        "QSlider::add-page:horizontal {"
        "    background-color: %1;"
        "    border: none;"
        "    border-radius: 2px;"
        "}"
        "QSlider::sub-page:horizontal {"
        "    background-color: %2;"
        "    border: none;"
        "    border-radius: 2px;"
        "}"
        "QSlider::handle:horizontal {"
        "    background-color: %3;"
        "    border: none;"
        "    width: 12px;"
        "    height: 12px;"
        "    margin: -4px 0;"
        "    border-radius: 6px;"
        "}"
        "QSlider::handle:horizontal:hover {"
        "    background-color: %2;"
        "    width: 14px;"
        "    height: 14px;"
        "    margin: -5px 0;"
        "    border-radius: 7px;"
        "}"
        "QSlider::handle:horizontal:disabled {"
        "    background-color: transparent;"
        "}").arg(trackColor, accentColor, handleColor);

    m_positionSlider->setAttribute(Qt::WA_TranslucentBackground);
    m_volumeSlider->setAttribute(Qt::WA_TranslucentBackground);

    m_positionSlider->setStyleSheet(sliderStyle);
    m_volumeSlider->setStyleSheet(sliderStyle);

    const QString neutralSubtle = QStringLiteral("rgba(%1, %2, %3, 0.08)")
                                      .arg(border.red())
                                      .arg(border.green())
                                      .arg(border.blue());

    const QString neutralBorder = QStringLiteral("rgba(%1, %2, %3, 0.15)")
                                      .arg(border.red())
                                      .arg(border.green())
                                      .arg(border.blue());

    const QString buttonHover = QStringLiteral("rgba(%1, %2, %3, 0.16)")
                                    .arg(border.red())
                                    .arg(border.green())
                                    .arg(border.blue());

    const QString buttonPressed = QStringLiteral("rgba(%1, %2, %3, 0.28)")
                                      .arg(border.red())
                                      .arg(border.green())
                                      .arg(border.blue());

    const QString navigationButtonStyle = QStringLiteral(
        "QPushButton {"
        "    background: transparent;"
        "    border: none;"
        "    border-radius: 18px;"
        "    min-width: 36px; max-width: 36px;"
        "    min-height: 36px; max-height: 36px;"
        "}"
        "QPushButton:hover {"
        "    background: %1;"
        "}"
        "QPushButton:pressed {"
        "    background: %2;"
        "}").arg(buttonHover, buttonPressed);

    const QString secondaryTransportStyle = QStringLiteral(
        "QPushButton {"
        "    background: transparent;"
        "    border: none;"
        "    border-radius: 18px;"
        "    min-width: 36px; max-width: 36px;"
        "    min-height: 36px; max-height: 36px;"
        "}"
        "QPushButton:hover {"
        "    background: %1;"
        "}"
        "QPushButton:pressed {"
        "    background: %2;"
        "}").arg(buttonHover, buttonPressed);

    const QString volumeAdjustStyle = QStringLiteral(
        "QPushButton {"
        "    background: transparent;"
        "    border: none;"
        "    border-radius: 14px;"
        "}"
        "QPushButton:hover {"
        "    background: %1;"
        "}"
        "QPushButton:pressed {"
        "    background: %2;"
        "}").arg(buttonHover, buttonPressed);

    m_previousButton->setStyleSheet(navigationButtonStyle);
    m_nextButton->setStyleSheet(navigationButtonStyle);
    m_rewindButton->setStyleSheet(secondaryTransportStyle);
    m_fastForwardButton->setStyleSheet(secondaryTransportStyle);
    m_repeatButton->setStyleSheet(secondaryTransportStyle);
    m_shuffleButton->setStyleSheet(secondaryTransportStyle);
    m_volumeDownButton->setStyleSheet(volumeAdjustStyle);
    m_volumeUpButton->setStyleSheet(volumeAdjustStyle);

    m_playPauseButton->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "    background: %1;"
        "    border: 1px solid %2;"
        "    border-radius: 20px;"
        "    min-width: 40px; max-width: 40px;"
        "    min-height: 40px; max-height: 40px;"
        "}"
        "QPushButton:hover {"
        "    background: %3;"
        "    border-color: %4;"
        "}"
        "QPushButton:pressed {"
        "    background: %5;"
        "    border-color: %4;"
        "}").arg(neutralSubtle,
                 neutralBorder,
                 accentSubtle,
                 accentBorder,
                 accentHover));

    const QString headerActionStyle = QStringLiteral(
        "QPushButton {"
        "    background: transparent;"
        "    border: none;"
        "    border-radius: 8px;"
        "    padding: 5px;"
        "    color: %1;"
        "}"
        "QPushButton:hover {"
        "    background: %2;"
        "}"
        "QPushButton:pressed {"
        "    background: %3;"
        "}").arg(mutedRgba, buttonHover, buttonPressed);
    m_hideButton->setStyleSheet(headerActionStyle);
    m_moreButton->setStyleSheet(headerActionStyle);

    const QString menuStyle = QStringLiteral(
        "QMenu {"
        "    background: %1;"
        "    color: %2;"
        "    border: 1px solid %3;"
        "    border-radius: 10px;"
        "}"
        "QMenu::item {"
        "    background: transparent;"
        "    color: %2;"
        "    border-radius: 6px;"
        "    padding: 4px 8px;"
        "    margin: 2px 6px;"
        "}"
        "QMenu::item:selected {"
        "    background: %4;"
        "    color: %2;"
        "    border-radius: 6px;"
        "}"
        "QMenu::item:disabled {"
        "    color: %5;"
        "}")
        .arg(surfaceColor, primaryColor, borderColor,
             buttonHover, secondaryColor);

    m_moreMenu->setStyleSheet(menuStyle);
    m_moreMenu->setCursor(Qt::PointingHandCursor);

    const QString muteButtonStyle = QStringLiteral(
        "QPushButton {"
        "    background: %1;"
        "    border: 1px solid %2;"
        "    border-radius: 8px;"
        "    padding: 4px 10px;"
        "    font-size: 11.5px;"
        "    font-weight: 600;"
        "    color: %3;"
        "}"
        "QPushButton:hover {"
        "    background: %4;"
        "    color: %5;"
        "}"
        "QPushButton:pressed {"
        "    background: %6;"
        "}"
        "QPushButton:disabled {"
        "    color: rgba(%7, %8, %9, 95);"
        "    background: %10;"
        "}")
        .arg(neutralSubtle)
        .arg(neutralBorder)
        .arg(mutedRgba)
        .arg(buttonHover)
        .arg(fg.name())
        .arg(buttonPressed)
        .arg(fg.red())
        .arg(fg.green())
        .arg(fg.blue())
        .arg(neutralSubtle);
    m_muteButton->setStyleSheet(muteButtonStyle);

    m_quitButton->setStyleSheet(QStringLiteral(
        "QPushButton {"
        "    background: %1;"
        "    border: 1px solid %2;"
        "    border-radius: 8px;"
        "    padding: 5px;"
        "    color: %3;"
        "}"
        "QPushButton:hover {"
        "    background: rgba(220, 53, 69, 0.16);"
        "    color: #e05260;"
        "}"
        "QPushButton:pressed {"
        "    background: rgba(220, 53, 69, 0.26);"
        "}").arg(neutralSubtle, neutralBorder, mutedRgba));
}

void MediaController::applyDynamicIcons()
{
    const qreal dpr = devicePixelRatioF();
    const QColor fg = m_themeManager->primaryText();
    const QColor mutedIconCol(fg.red(), fg.green(), fg.blue(), 200);
    const QColor accentCol = m_themeManager->accent();

    m_rewindButton->setIcon(drawMediaGlyph(MediaGlyph::Rewind, fg, 18, dpr));
    m_previousButton->setIcon(drawMediaGlyph(MediaGlyph::Previous, fg, 20, dpr));
    m_nextButton->setIcon(drawMediaGlyph(MediaGlyph::Next, fg, 20, dpr));
    m_fastForwardButton->setIcon(drawMediaGlyph(MediaGlyph::FastForward, fg, 18, dpr));
    const QColor repeatColor =
        m_loopStatus != QStringLiteral("None") ? accentCol : mutedIconCol;

    const MediaGlyph repeatGlyph =
        m_loopStatus == QStringLiteral("Track")
            ? MediaGlyph::RepeatOne
            : MediaGlyph::Repeat;

    m_repeatButton->setIcon(
        drawMediaGlyph(repeatGlyph, repeatColor, 20, dpr));
    m_shuffleButton->setIcon(
        drawMediaGlyph(
            MediaGlyph::Shuffle,
            m_shuffleEnabled ? accentCol : mutedIconCol,
            20,
            dpr));

    m_playPauseButton->setIcon(drawMediaGlyph(
        m_isPlaying ? MediaGlyph::Pause : MediaGlyph::Play,
        accentCol,
        24,
        dpr));

    m_muteButton->setIcon(drawMediaGlyph(
        m_isMuted ? MediaGlyph::VolumeMuted : MediaGlyph::VolumeHigh,
        m_isMuted ? QColor(QStringLiteral("#e05260")) : mutedIconCol,
        13,
        dpr));
    m_volumeDownButton->setIcon(
        drawMediaGlyph(MediaGlyph::VolumeDown, mutedIconCol, 17, dpr));
    m_volumeUpButton->setIcon(
        drawMediaGlyph(MediaGlyph::VolumeUp, mutedIconCol, 17, dpr));

    m_refreshAction->setIcon(drawMediaGlyph(MediaGlyph::Refresh, mutedIconCol, 13, dpr));
    m_hideButton->setIcon(drawMediaGlyph(MediaGlyph::Minimize, mutedIconCol, 16, dpr));
    m_quitButton->setIcon(drawMediaGlyph(MediaGlyph::Quit, mutedIconCol, 16, dpr));
    m_moreButton->setIcon(drawMediaGlyph(MediaGlyph::More, mutedIconCol, 16, dpr));
}

void MediaController::updatePlaybackModes()
{
    const QString service = currentService();

    if (service.isEmpty()) {
        m_shuffleEnabled = false;
        m_loopStatus = QStringLiteral("None");

        m_shuffleButton->setEnabled(false);
        m_repeatButton->setEnabled(false);

        applyDynamicIcons();
        return;
    }

    QDBusInterface player(
        service,
        kRootPath,
        kPlayerInterface,
        QDBusConnection::sessionBus());

    if (!player.isValid()) {
        m_shuffleButton->setEnabled(false);
        m_repeatButton->setEnabled(false);
        return;
    }

    const QVariant shuffleValue = player.property("Shuffle");
    const QVariant loopValue = player.property("LoopStatus");

    const bool shuffleAvailable = shuffleValue.isValid();
    const bool repeatAvailable = loopValue.isValid();

    const bool shuffle = shuffleAvailable && shuffleValue.toBool();

    QString loopStatus = loopValue.toString();

    if (loopStatus != QStringLiteral("Track") &&
        loopStatus != QStringLiteral("Playlist")) {
        loopStatus = QStringLiteral("None");
    }

    const bool stateChanged =
        m_shuffleEnabled != shuffle ||
        m_loopStatus != loopStatus;

    m_shuffleEnabled = shuffle;
    m_loopStatus = loopStatus;

    m_shuffleButton->setEnabled(shuffleAvailable);
    m_repeatButton->setEnabled(repeatAvailable);

    m_shuffleButton->setToolTip(
        shuffle
            ? QStringLiteral("Riproduzione casuale: attiva")
            : QStringLiteral("Riproduzione casuale: disattivata"));

    if (loopStatus == QStringLiteral("Track")) {
        m_repeatButton->setToolTip(
            QStringLiteral("Ripetizione: brano corrente"));
    } else if (loopStatus == QStringLiteral("Playlist")) {
        m_repeatButton->setToolTip(
            QStringLiteral("Ripetizione: playlist"));
    } else {
        m_repeatButton->setToolTip(
            QStringLiteral("Ripetizione: disattivata"));
    }

    if (stateChanged)
        applyDynamicIcons();
}

void MediaController::updateSelectorStyle(bool multiplePlayers)
{
    const QColor fg = m_themeManager->primaryText();
    const QColor secondary = m_themeManager->secondaryText();
    const QColor surface = m_themeManager->surfaceBackground();
    const QColor border = m_themeManager->border();
    const QColor accent = m_themeManager->accent();

    QPalette selectorPalette = m_playerSelector->palette();
    selectorPalette.setColor(QPalette::Text, fg);
    selectorPalette.setColor(QPalette::ButtonText, fg);
    selectorPalette.setColor(QPalette::HighlightedText, Qt::white);
    m_playerSelector->setPalette(selectorPalette);

    const QString primaryColor = fg.name(QColor::HexRgb);
    const QString secondaryColor = secondary.name(QColor::HexRgb);
    const QString surfaceColor = surface.name(QColor::HexRgb);
    const QString borderColor = border.name(QColor::HexRgb);
    const QString accentColor = accent.name(QColor::HexRgb);

    const QString selectorBackground =
        QStringLiteral("rgba(%1, %2, %3, 0.08)")
            .arg(border.red())
            .arg(border.green())
            .arg(border.blue());

    const QString selectorHover =
        QStringLiteral("rgba(%1, %2, %3, 0.16)")
            .arg(border.red())
            .arg(border.green())
            .arg(border.blue());

    const QString selectorDisabled =
        QStringLiteral("rgba(%1, %2, %3, 0.05)")
            .arg(border.red())
            .arg(border.green())
            .arg(border.blue());

    m_playerSelector->setStyleSheet(QStringLiteral(
        "QComboBox {"
        "    background: %1;"
        "    border: 1px solid %2;"
        "    border-radius: 13px;"
        "    padding: 3px %3px 3px 12px;"
        "    font-size: 12px;"
        "    font-weight: 700;"
        "    color: %4;"
        "}"
        "QComboBox:hover {"
        "    background: %5;"
        "}"
        "QComboBox:disabled {"
        "    color: %6;"
        "    background: %7;"
        "}"
        "QComboBox::drop-down {"
        "    border: none;"
        "    width: %8px;"
        "}"
        "QComboBox QAbstractItemView {"
        "    background-color: %9;"
        "    color: %4;"
        "    border: 1px solid %2;"
        "    border-radius: 10px;"
        "    padding: 4px;"
        "    selection-background-color: %10;"
        "    selection-color: %11;"
        "    outline: none;"
        "}")
        .arg(selectorBackground)
        .arg(borderColor)
        .arg(multiplePlayers ? 22 : 12)
        .arg(primaryColor)
        .arg(selectorHover)
        .arg(primaryColor)
        .arg(selectorDisabled)
        .arg(multiplePlayers ? 20 : 0)
        .arg(surfaceColor)
        .arg(accentColor)
        .arg(QStringLiteral("#ffffff")));
}

void MediaController::updateStatusBadge(const QString &status, bool hasPlayer)
{
    const QColor primary = m_themeManager->primaryText();
    const QColor secondary = m_themeManager->secondaryText();
    const QColor border = m_themeManager->border();
    const QColor accent = m_themeManager->accent();

    const QString primaryColor = primary.name(QColor::HexRgb);
    const QString secondaryColor = secondary.name(QColor::HexRgb);
    const QString accentColor = accent.name(QColor::HexRgb);

    const QString neutralBackground =
        QStringLiteral("rgba(%1, %2, %3, 0.12)")
            .arg(border.red())
            .arg(border.green())
            .arg(border.blue());

    const QString playingBackground =
        QStringLiteral("rgba(%1, %2, %3, 0.13)")
            .arg(border.red())
            .arg(border.green())
            .arg(border.blue());

    if (!hasPlayer) {
        m_statusBadge->setText(QStringLiteral("Offline"));
        m_statusBadge->setStyleSheet(QStringLiteral(
            "font-size: 10.5px;"
            "font-weight: 600;"
            "color: %1;"
            "background: %2;"
            "border-radius: 10px;"
            "padding: 3px 9px;")
            .arg(secondaryColor, neutralBackground));
        return;
    }

    if (status == QStringLiteral("Playing")) {
        m_statusBadge->setText(QStringLiteral("● In riproduzione"));
        m_statusBadge->setStyleSheet(QStringLiteral(
            "font-size: 10.5px;"
            "font-weight: 700;"
            "color: %1;"
            "background: %2;"
            "border-radius: 10px;"
            "padding: 3px 9px;")
            .arg(accentColor, playingBackground));
    } else if (status == QStringLiteral("Paused")) {
        m_statusBadge->setText(QStringLiteral("❚❚ In pausa"));
        m_statusBadge->setStyleSheet(QStringLiteral(
            "font-size: 10.5px;"
            "font-weight: 600;"
            "color: %1;"
            "background: %2;"
            "border-radius: 10px;"
            "padding: 3px 9px;")
            .arg(primaryColor, playingBackground));
    } else {
        m_statusBadge->setText(QStringLiteral("■ Fermo"));
        m_statusBadge->setStyleSheet(QStringLiteral(
            "font-size: 10.5px;"
            "font-weight: 600;"
            "color: %1;"
            "background: %2;"
            "border-radius: 10px;"
            "padding: 3px 9px;")
            .arg(secondaryColor, neutralBackground));
    }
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

void MediaController::changeEvent(QEvent *event)
{
    QMainWindow::changeEvent(event);

    if (event->type() == QEvent::PaletteChange ||
        event->type() == QEvent::StyleChange) {
        m_lastArtworkKey.clear();
        applyThemeStyles();
        applyDynamicIcons();
        updatePlayerView();
    }
}

void MediaController::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_draggingWindow = true;
        m_dragOffset = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
        return;
    }
    QMainWindow::mousePressEvent(event);
}

void MediaController::mouseMoveEvent(QMouseEvent *event)
{
    if (m_draggingWindow && (event->buttons() & Qt::LeftButton)) {
        move(event->globalPosition().toPoint() - m_dragOffset);
        event->accept();
        return;
    }
    QMainWindow::mouseMoveEvent(event);
}

void MediaController::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton && m_draggingWindow) {
        m_draggingWindow = false;
        event->accept();
        return;
    }
    QMainWindow::mouseReleaseEvent(event);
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
        QString label = formatPlayerDisplayName(service);
        if (multiplePlayers)
            label += QStringLiteral("  ▾");
        m_playerSelector->addItem(playerIcon(service), label, service);
    }

    int selectedIndex = m_playerSelector->findData(selected);

    if (selectedIndex < 0)
        selectedIndex = m_playerSelector->findData(QStringLiteral("org.mpris.MediaPlayer2.elisa"));

    if (selectedIndex < 0 && m_playerSelector->count() > 0)
        selectedIndex = 0;

    if (selectedIndex >= 0)
        m_playerSelector->setCurrentIndex(selectedIndex);

    m_playerSelector->blockSignals(false);

    updateSelectorStyle(multiplePlayers);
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
    const int detailsMaxWidth = 220;

    if (service.isEmpty()) {
        updateStatusBadge(QString(), false);
        m_titleLabel->setText(QStringLiteral("Nessun lettore MPRIS attivo"));
        m_artistLabel->setText(QStringLiteral("Avvia un player per iniziare"));
        m_albumLabel->clear();
        m_albumLabel->hide();
        m_technicalLabel->clear();
        m_technicalLabel->hide();
        updateArtwork({});
        m_timeLabel->setText(QStringLiteral("--:--"));
        m_durationLabel->setText(QStringLiteral("--:--"));
        m_positionSlider->setEnabled(false);
        if (!m_positionSlider->isSliderDown()) {
            m_updatingSlider = true;
            m_positionSlider->setValue(0);
            m_updatingSlider = false;
        }
        m_updatingVolume = true;
        m_volumeSlider->setValue(0);
        m_volumeSlider->setEnabled(false);
        m_volumeLabel->setText(QStringLiteral("--"));
        m_updatingVolume = false;
        m_isPlaying = false;
        m_isMuted = false;
        m_shuffleEnabled = false;
        m_loopStatus = QStringLiteral("None");

        applyDynamicIcons();

        m_shuffleButton->setEnabled(false);
        m_repeatButton->setEnabled(false);
        m_muteButton->setEnabled(false);
        m_volumeDownButton->setEnabled(false);
        m_volumeUpButton->setEnabled(false);
        m_playPauseButton->setEnabled(false);
        m_previousButton->setEnabled(false);
        m_nextButton->setEnabled(false);
        m_rewindButton->setEnabled(false);
        m_fastForwardButton->setEnabled(false);
        return;
    }

    QDBusInterface player(service, kRootPath, kPlayerInterface,
                          QDBusConnection::sessionBus());
    updatePlaybackModes();
    const QVariantMap data = metadata(player);
    const QString status = player.property("PlaybackStatus").toString();
    const QVariant volume = unwrapDbusValue(player.property("Volume"));
    const bool canSeek = player.property("CanSeek").toBool();

    updateStatusBadge(status, true);

    m_rewindButton->setEnabled(canSeek);
    m_fastForwardButton->setEnabled(canSeek);

    const bool volumeAvailable = volume.isValid();
    const bool muted = volumeAvailable && volume.toDouble() <= 0.001;
    const bool playing = (status == QStringLiteral("Playing"));

    const bool iconStateChanged = (m_isPlaying != playing) || (m_isMuted != muted);
    m_isPlaying = playing;
    m_isMuted = muted;
    if (iconStateChanged)
        applyDynamicIcons();

    m_muteButton->setEnabled(volumeAvailable);
    m_volumeDownButton->setEnabled(volumeAvailable);
    m_volumeUpButton->setEnabled(volumeAvailable);

    if (!m_volumeSlider->isSliderDown()) {
        m_updatingVolume = true;

        if (volumeAvailable) {
            double currentVolume = qBound(0.0, volume.toDouble(), 1.0);
            if (currentVolume >= 0.99)
                currentVolume = 1.0;

            const int volumePercent = qRound(currentVolume * 100.0);
            m_volumeSlider->setValue(volumePercent);
            m_volumeSlider->setEnabled(true);
            m_volumeLabel->setText(QStringLiteral("%1%").arg(volumePercent));
        } else {
            m_volumeSlider->setEnabled(false);
            m_volumeLabel->setText(QStringLiteral("--"));
        }

        m_updatingVolume = false;
    }

    const qint64 position = playerPosition(player);
    const qint64 duration = dbusInteger(data.value("mpris:length"));

    if (duration > 0) {
        const qint64 boundedPosition = qBound<qint64>(0, position, duration);

        m_timeLabel->setText(formatTime(boundedPosition));
        m_durationLabel->setText(formatTime(duration));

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
        m_timeLabel->setText(QStringLiteral("--:--"));
        m_durationLabel->setText(QStringLiteral("--:--"));
        m_positionSlider->setEnabled(false);

        if (!m_positionSlider->isSliderDown()) {
            m_updatingSlider = true;
            m_positionSlider->setValue(0);
            m_updatingSlider = false;
        }
    }

    QString title = firstString(data.value("xesam:title"));
    if (title.isEmpty())
        title = QStringLiteral("Nessun brano in riproduzione");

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

    if (artist.isEmpty())
        artist = QStringLiteral("Artista sconosciuto");

    if (album.isEmpty())
        album = QStringLiteral("Album sconosciuto");

    m_titleLabel->setText(elideMultiline(title, m_titleLabel->font(), detailsMaxWidth, 2));
    m_artistLabel->setText(elideMultiline(artist, m_artistLabel->font(), detailsMaxWidth, 1));
    m_artistLabel->setVisible(true);
    m_albumLabel->setText(elideMultiline(album, m_albumLabel->font(), detailsMaxWidth, 1));
    m_albumLabel->setVisible(true);

    const QString tech = technicalMetadata(data);
    m_technicalLabel->setText(elideMultiline(tech, m_technicalLabel->font(), detailsMaxWidth - 14, 1));
    m_technicalLabel->setVisible(!tech.isEmpty());

    updateArtwork(data);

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
        values.append(audioCodec.toUpper());
    if (!videoCodec.isEmpty())
        values.append(videoCodec.toUpper());
    if (!bitrate.isEmpty())
        values.append(bitrate + QStringLiteral(" kbps"));
    if (!videoBitrate.isEmpty())
        values.append(videoBitrate + QStringLiteral(" kbps"));
    if (!videoWidth.isEmpty() && !videoHeight.isEmpty())
        values.append(videoWidth + QStringLiteral("×") + videoHeight);
    if (!channels.isEmpty())
        values.append(channels + QStringLiteral(" ch"));

    return values.join(QStringLiteral(" · "));
}

void MediaController::updateArtwork(const QVariantMap &data)
{
    const QString artUrlValue =
        data.value(QStringLiteral("mpris:artUrl")).toString();
    const QString cacheKey = artUrlValue.isEmpty()
        ? QStringLiteral("__empty__")
        : artUrlValue;

    if (cacheKey == m_lastArtworkKey && !m_cachedArtwork.isNull()) {
        m_artworkLabel->setPixmap(m_cachedArtwork);
        return;
    }

    QPixmap artwork;
    const QUrl artUrl(artUrlValue);

    if (artUrl.isLocalFile()) {
        artwork.load(artUrl.toLocalFile());
    } else if (artUrlValue.startsWith(QStringLiteral("data:"))) {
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

    m_lastArtworkKey = cacheKey;
    m_cachedArtwork = makeRoundedArtwork(
        artwork,
        QSize(kArtworkSize, kArtworkSize),
        kArtworkRadius,
        devicePixelRatioF(),
        m_themeManager->surfaceBackground(),
        m_themeManager->accent(),
        m_themeManager->border(),
        m_themeManager->primaryText(),
        m_themeManager->border());
    m_artworkLabel->setPixmap(m_cachedArtwork);
}

QIcon MediaController::playerIcon(const QString &service) const
{
    QString iconName =
        service.mid(QStringLiteral("org.mpris.MediaPlayer2.").length())
            .toLower();
    iconName.remove(QRegularExpression(QStringLiteral("\\.instance.*$")));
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

    const QVariant currentVolume =
        unwrapDbusValue(player.property("Volume"));

    if (!currentVolume.isValid() || !currentVolume.canConvert<double>()) {
        qWarning() << "Proprietà Volume non disponibile:" << service;
        return;
    }

    const int currentPercent = qRound(
        qBound(0.0, currentVolume.toDouble(), 1.0) * 100.0);
    const int step = qRound(offset * 100.0);
    const int newPercent = qBound(0, currentPercent + step, 100);

    setPlayerVolume(newPercent / 100.0);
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

void MediaController::toggleShuffle()
{
    const QString service = currentService();

    if (service.isEmpty())
        return;

    QDBusInterface player(
        service, kRootPath, kPlayerInterface,
        QDBusConnection::sessionBus());

    if (!player.isValid())
        return;

    const QVariant currentShuffle = player.property("Shuffle");

    if (!currentShuffle.isValid()) {
        qWarning() << "Proprietà Shuffle non disponibile:" << service;
        return;
    }

    const bool newValue = !currentShuffle.toBool();

    QDBusInterface properties(
        service,
        kPropertiesPath,
        kPropertiesInterface,
        QDBusConnection::sessionBus());

    const QDBusReply<void> reply =
        properties.call(
            QStringLiteral("Set"),
            QString::fromLatin1(kPlayerInterface),
            QStringLiteral("Shuffle"),
            QVariant::fromValue(QDBusVariant(newValue)));

    if (!reply.isValid()) {
        qWarning() << "Errore durante la modifica di Shuffle:"
                   << reply.error().message();
        return;
    }

    updatePlaybackModes();
}

void MediaController::cycleRepeatMode()
{
    const QString service = currentService();

    if (service.isEmpty())
        return;

    QDBusInterface player(
        service, kRootPath, kPlayerInterface,
        QDBusConnection::sessionBus());

    if (!player.isValid())
        return;

    const QVariant currentLoop = player.property("LoopStatus");

    if (!currentLoop.isValid()) {
        qWarning() << "Proprietà LoopStatus non disponibile:" << service;
        return;
    }

    const QString currentStatus = currentLoop.toString();

    QString nextStatus;

    if (currentStatus == QStringLiteral("None")) {
        nextStatus = QStringLiteral("Track");
    } else if (currentStatus == QStringLiteral("Track")) {
        nextStatus = QStringLiteral("Playlist");
    } else {
        nextStatus = QStringLiteral("None");
    }

    QDBusInterface properties(
        service,
        kPropertiesPath,
        kPropertiesInterface,
        QDBusConnection::sessionBus());

    const QDBusReply<void> reply =
        properties.call(
            QStringLiteral("Set"),
            QString::fromLatin1(kPlayerInterface),
            QStringLiteral("LoopStatus"),
            QVariant::fromValue(QDBusVariant(nextStatus)));

    if (!reply.isValid()) {
        qWarning() << "Errore durante la modifica di LoopStatus:"
                   << reply.error().message();
        return;
    }

    updatePlaybackModes();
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
