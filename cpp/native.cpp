#include "native_helpers.h"
#include "global_menu.h"

#include <QtCore/QDir>
#include <QtCore/QFile>
#include <QtCore/QProcessEnvironment>
#include <QtCore/QUrl>
#include <QtCore/QUrlQuery>
#include <QtGui/QClipboard>
#include <QtGui/QFontDatabase>
#include <QtGui/QGuiApplication>
#include <QtGui/QIcon>
#include <QtGui/QPainter>
#include <QtGui/QWindow>
#include <QtQml/QQmlApplicationEngine>
#include <QtQml/qqml.h>
#include <QtQuick/QQuickImageProvider>
#include <QtQuick/QQuickWindow>
#include <algorithm>

namespace {

QString findCairnSvg()
{
    const QString bin = QCoreApplication::applicationDirPath();
    const QStringList candidates {
        bin + QStringLiteral("/../share/icons/hicolor/scalable/apps/cairn.svg"),
        bin + QStringLiteral("/../share/icons/hicolor/scalable/apps/io.github.benwbooth.Cairn.svg"),
        bin + QStringLiteral("/../Resources/cairn.svg"),
        bin + QStringLiteral("/cairn.svg"),
        bin + QStringLiteral("/../../icons/cairn.svg"),
    };
    for (const QString& p : candidates)
        if (QFile::exists(p)) return p;
    return QString();
}

// image://icon/<name>[|fallback...]?tint=rrggbb : a freedesktop theme icon,
// drawn at exactly the size asked, optionally recoloured.
class IconProvider : public QQuickImageProvider {
public:
    IconProvider() : QQuickImageProvider(QQuickImageProvider::Image, QQuickImageProvider::ForceAsynchronousImageLoading) {}
    QImage requestImage(const QString& id, QSize* size, const QSize& req) override
    {
        const int s = qMax(16, qMax(req.width(), req.height()));
        QString key = id;
        QColor tint;
        const int q = key.lastIndexOf(QLatin1Char('?'));
        if (q >= 0) {
            const QUrlQuery query(key.mid(q + 1));
            if (query.hasQueryItem(QStringLiteral("tint")))
                tint = QColor(QLatin1Char('#') + query.queryItemValue(QStringLiteral("tint")));
            key.truncate(q);
        }
        QIcon icon;
        for (const QString& n : QUrl::fromPercentEncoding(key.toUtf8()).split(QLatin1Char('|'), Qt::SkipEmptyParts)) {
            if (n == QLatin1String("cairn")) {
                const QString own = findCairnSvg();
                if (!own.isEmpty()) { icon = QIcon(own); break; }
            }
            if (QIcon::hasThemeIcon(n)) { icon = QIcon::fromTheme(n); break; }
        }
        QImage img(s, s, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        if (!icon.isNull()) {
            QPainter p(&img);
            icon.paint(&p, QRect(0, 0, s, s));
            if (tint.isValid() && tint.alpha() > 0) {
                p.setCompositionMode(QPainter::CompositionMode_SourceIn);
                p.fillRect(img.rect(), tint);
            }
        }
        if (size) *size = img.size();
        return img;
    }
};

bool themeExists(const QString& name)
{
    for (const QString& d : QIcon::themeSearchPaths())
        if (QFile::exists(d + QLatin1Char('/') + name + QStringLiteral("/index.theme"))) return true;
    return false;
}

}  // namespace

void cairn_create_app()
{
    // Native (FreeType) text everywhere: Qt Quick's distance-field text is
    // soft at fractional scales. Must be set before any window exists.
    QQuickWindow::setTextRenderType(QQuickWindow::NativeTextRendering);
    static int argc = 1;
    static char name[] = "cairn";
    static char* argv[] = { name, nullptr };
    new QGuiApplication(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("cairn"));
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Cairn"));
    QGuiApplication::setApplicationVersion(QStringLiteral(CAIRN_VERSION));
    QGuiApplication::setOrganizationName(QStringLiteral("cairn"));
    QGuiApplication::setDesktopFileName(
        QFile::exists(QStringLiteral("/.flatpak-info"))
            ? QStringLiteral("io.github.benwbooth.Cairn")
            : QStringLiteral("cairn"));
    const QString own = findCairnSvg();
    QGuiApplication::setWindowIcon(!own.isEmpty() ? QIcon(own) : QIcon::fromTheme(QStringLiteral("cairn"), QIcon::fromTheme(QStringLiteral("drive-harddisk"))));
    const QString fontDir = QString::fromLocal8Bit(qgetenv("CAIRN_FONT_DIR"));
    if (!fontDir.isEmpty()) {
        const QFileInfoList files = QDir(fontDir).entryInfoList({ QStringLiteral("Inter*.tt*") }, QDir::Files);
        for (const QFileInfo& f : files) QFontDatabase::addApplicationFont(f.absoluteFilePath());
    }
    QStringList paths = QIcon::themeSearchPaths();
    const QString home = QString::fromLocal8Bit(qgetenv("HOME"));
    QString dataHome = QString::fromLocal8Bit(qgetenv("XDG_DATA_HOME"));
    if (dataHome.isEmpty()) dataHome = home + QStringLiteral("/.local/share");
    QStringList want { dataHome + QStringLiteral("/icons"), home + QStringLiteral("/.icons") };
    QString dirs = QString::fromLocal8Bit(qgetenv("XDG_DATA_DIRS"));
    if (dirs.isEmpty()) dirs = QStringLiteral("/usr/local/share:/usr/share");
    for (const QString& d : dirs.split(QLatin1Char(':'), Qt::SkipEmptyParts)) want << d + QStringLiteral("/icons");
    want << QStringLiteral("/run/current-system/sw/share/icons") << home + QStringLiteral("/.nix-profile/share/icons");
    for (const QString& w : want)
        if (!paths.contains(w) && QFile::exists(w)) paths << w;
    QIcon::setThemeSearchPaths(paths);
    cairn_set_icon_theme(true);
}

void cairn_set_icon_theme(bool dark)
{
    static const QString desktop = QIcon::themeName();
    if (!desktop.isEmpty() && desktop != QLatin1String("hicolor")) return;
    const QStringList tries = dark ? QStringList { QStringLiteral("WhiteSur-dark"), QStringLiteral("breeze-dark"), QStringLiteral("Adwaita") }
                                   : QStringList { QStringLiteral("WhiteSur"), QStringLiteral("breeze"), QStringLiteral("Adwaita") };
    for (const QString& t : tries) {
        if (themeExists(t)) { QIcon::setThemeName(t); break; }
    }
    QIcon::setFallbackThemeName(QStringLiteral("hicolor"));
}

static void restoreLaunchEnv()
{
    const QStringList keys = QProcessEnvironment::systemEnvironment().keys();
    for (const QString& k : keys) {
        if (!k.startsWith(QLatin1String("__APP_ORIG_")))
            continue;
        const QByteArray key = k.toLocal8Bit();
        const QByteArray name = k.mid(11).toLocal8Bit();
        const QByteArray v = qgetenv(key.constData());
        if (v.startsWith('='))
            qputenv(name.constData(), v.mid(1));
        else
            qunsetenv(name.constData());
        qunsetenv(key.constData());
    }
}

int cairn_run(const QString& url, const QString& importPath)
{
    qmlRegisterType<GlobalMenuBar>("GlobalMenu", 1, 0, "GlobalMenuBar");
    auto* engine = new QQmlApplicationEngine;
    engine->addImageProvider(QStringLiteral("icon"), new IconProvider);
    if (!importPath.isEmpty()) engine->addImportPath(importPath);
    engine->load(QUrl(url));
    if (engine->rootObjects().isEmpty()) return 1;
    restoreLaunchEnv();
    return QGuiApplication::exec();
}

void cairn_grab_windows(const QString& path)
{
    int n = 0;
    QList<QQuickWindow*> wins;
    for (QWindow* w : QGuiApplication::topLevelWindows())
        if (auto* q = qobject_cast<QQuickWindow*>(w); q && q->isVisible()) wins << q;
    std::stable_sort(wins.begin(), wins.end(), [](QQuickWindow* a, QQuickWindow* b) { return a->width() * a->height() > b->width() * b->height(); });
    for (QQuickWindow* q : wins) {
        QString out = path;
        if (n > 0) out.replace(QStringLiteral(".png"), QStringLiteral("-%1.png").arg(n));
        q->grabWindow().save(out);
        n++;
    }
}

void cairn_copy_text(const QString& text)
{
    QGuiApplication::clipboard()->setText(text);
}
