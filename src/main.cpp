// queens3d -- rotating 3D view of n^2 non-attacking queens, Q = {(x, y, (2x - 4y) mod n)}.
// Q is a configuration of pairwise non-attacking queens on the n x n x n board iff gcd(n, 210) = 1.
// Qt6 Widgets only.  Usage: queens3d --help
#include <QApplication>
#include <QCommandLineParser>
#include <QElapsedTimer>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPixmap>
#include <QRadialGradient>
#include <QSettings>
#include <QTextStream>
#include <QTimer>
#include <QWidget>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

#ifndef QUEENS3D_VERSION
#define QUEENS3D_VERSION "dev"
#endif
static constexpr double kPi = 3.14159265358979323846;

struct Config {
    int n = 17;
    double speed = 8.0;        // degrees per second
    double perspective = 33.0; // 0 = orthographic .. 100 = strong
    double size = 1.0;         // overall scale
    double dot = 1.0;          // dot size factor
    QString color = "z";       // z | x | y | cycle | white
    QColor bg = QColor(16, 20, 28);
    int fps = 60;
    bool wobble = true;
    bool cube = true;
    bool saver = false;        // fullscreen, hidden cursor, exit on any input
    bool fullscreen = false;

    static QSettings settings() { return QSettings(QSettings::IniFormat, QSettings::UserScope, "queens3d", "queens3d"); }
    void load() {
        QSettings s = settings();
        n = s.value("n", n).toInt();
        speed = s.value("speed", speed).toDouble();
        perspective = s.value("perspective", perspective).toDouble();
        size = s.value("size", size).toDouble();
        dot = s.value("dot", dot).toDouble();
        color = s.value("color", color).toString();
        bg = QColor(s.value("background", bg.name()).toString());
        fps = s.value("fps", fps).toInt();
        wobble = s.value("wobble", wobble).toBool();
        cube = s.value("cube", cube).toBool();
    }
    void save() const {
        QSettings s = settings();
        s.setValue("n", n); s.setValue("speed", speed); s.setValue("perspective", perspective);
        s.setValue("size", size); s.setValue("dot", dot); s.setValue("color", color);
        s.setValue("background", bg.name()); s.setValue("fps", fps);
        s.setValue("wobble", wobble); s.setValue("cube", cube);
        s.sync();
    }
};

class View : public QWidget {
public:
    View(const Config &c, double yaw0, double pitch0) : cfg(c), yaw(yaw0), pitch(pitch0) {
        for (int x = 0; x < cfg.n; ++x)
            for (int y = 0; y < cfg.n; ++y)
                pts.push_back({x, y, (((2 * x - 4 * y) % cfg.n) + cfg.n) % cfg.n});
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        if (cfg.saver) setCursor(Qt::BlankCursor);
        clock.start();
        timer.setInterval(std::max(1, 1000 / std::max(1, cfg.fps)));
        QObject::connect(&timer, &QTimer::timeout, [this] { tick(); });
        timer.start();
    }

protected:
    struct P { int x, y, z; };
    struct R { double sx, sy, depth, r; int idx; };

    void tick() {
        double dt = clock.restart() / 1000.0;
        if (!paused && !dragging) yaw += cfg.speed * kPi / 180.0 * dt;
        t += dt;
        update();
    }

    QColor colorOf(const P &p) const {
        if (cfg.color == "white") return QColor(235, 235, 235);
        double v = (cfg.color == "x") ? p.x : (cfg.color == "y") ? p.y : p.z;
        double h = v / cfg.n;
        if (cfg.color == "cycle") h += t * 0.05;
        return QColor::fromHsvF(std::fmod(h, 1.0), 1.0, 1.0);
    }

    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.fillRect(rect(), cfg.bg);
        const double W = width(), H = height(), N = cfg.n, mid = (N - 1) / 2.0;
        const double pit = pitch + (cfg.wobble ? 0.25 * std::sin(t * 0.35) : 0.0);
        const double cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pit), sp = std::sin(pit);
        const double s0 = std::min(W, H) / (N * 1.9) * zoom * cfg.size, k = cfg.perspective / (100.0 * N);
        auto proj = [&](double x, double y, double z, double &sx, double &sy2, double &depth, double &f) {
            x -= mid; y -= mid; z -= mid;
            double x1 = cy * x + sy * y, y1 = -sy * x + cy * y;
            double y2 = cp * y1 - sp * z, z2 = sp * y1 + cp * z;
            f = 1.0 / (1.0 - y2 * k);
            sx = W / 2 + x1 * s0 * f; sy2 = H / 2 - z2 * s0 * f; depth = y2;
        };
        if (cfg.cube) {
            QColor ec = cfg.bg.lightnessF() < 0.5 ? QColor(120, 132, 156) : QColor(90, 98, 115);
            p.setPen(QPen(ec, 1.2));
            const double m = N - 1;
            double X[8], Y[8], D, F;
            for (int i = 0; i < 8; ++i) proj((i & 1) * m, ((i >> 1) & 1) * m, ((i >> 2) & 1) * m, X[i], Y[i], D, F);
            for (int i = 0; i < 8; ++i)
                for (int b = 0; b < 3; ++b)
                    if (!(i & (1 << b))) p.drawLine(QPointF(X[i], Y[i]), QPointF(X[i | (1 << b)], Y[i | (1 << b)]));
        }
        std::vector<R> rs;
        rs.reserve(pts.size());
        for (int i = 0; i < (int)pts.size(); ++i) {
            if (slice >= 0 && (sliceAxis == 0 ? pts[i].x : sliceAxis == 1 ? pts[i].y : pts[i].z) != slice) continue;
            double sx, sy2, d, f;
            proj(pts[i].x, pts[i].y, pts[i].z, sx, sy2, d, f);
            rs.push_back({sx, sy2, d, std::max(2.5, s0 * 0.42 * f * cfg.dot), i});
        }
        std::sort(rs.begin(), rs.end(), [](const R &a, const R &b) { return a.depth > b.depth; }); // far first
        for (const R &r : rs) {
            QColor c = colorOf(pts[r.idx]);
            QRadialGradient g(QPointF(r.sx - r.r * 0.3, r.sy - r.r * 0.3), r.r * 1.3);
            g.setColorAt(0.0, c.lighter(135));
            g.setColorAt(1.0, c.darker(125));
            p.setBrush(g);
            p.setPen(QPen(cfg.bg, 0.8));
            p.drawEllipse(QPointF(r.sx, r.sy), r.r, r.r);
        }
        if (!cfg.saver) {
            p.setPen(QColor(150, 160, 180));
            p.drawText(QRect(10, height() - 48, width() - 20, 40), Qt::AlignBottom | Qt::TextWordWrap,
                       QString("n=%1  %2 queens   perspective %3%   drag: rotate   wheel: zoom   o/p: perspective   space: pause   c: colour mode   x/y/z: colour by axis   Shift+x/y/z: slice axis   [ ]: slice   m: cube   r: reset   f: fullscreen   q: quit")
                           .arg(cfg.n).arg(pts.size()).arg(qRound(cfg.perspective)));
        }
    }

    void exitIfSaver(bool force = false) { if (cfg.saver || force) QApplication::quit(); }
    void mousePressEvent(QMouseEvent *e) override {
        if (cfg.saver) { exitIfSaver(); return; }
        dragging = true; last = e->position();
    }
    void mouseReleaseEvent(QMouseEvent *) override { dragging = false; }
    void mouseMoveEvent(QMouseEvent *e) override {
        if (cfg.saver) {
            if (clock0.elapsed() > 800) { moved += (e->position() - last).manhattanLength(); last = e->position(); if (moved > 30) exitIfSaver(); }
            else last = e->position();
            return;
        }
        if (!dragging) return;
        QPointF d = e->position() - last; last = e->position();
        yaw += d.x() * 0.008;
        pitch = std::clamp(pitch + d.y() * 0.008, -1.55, 1.55);
    }
    void wheelEvent(QWheelEvent *e) override {
        if (cfg.saver) { exitIfSaver(); return; }
        zoom = std::clamp(zoom * (e->angleDelta().y() > 0 ? 1.08 : 0.92), 0.3, 5.0);
    }
    void keyPressEvent(QKeyEvent *e) override {
        if (cfg.saver) { exitIfSaver(); return; }
        switch (e->key()) {
        case Qt::Key_Q: case Qt::Key_Escape: QApplication::quit(); break;
        case Qt::Key_Space: paused = !paused; break;
        case Qt::Key_C: {
            static const QStringList modes{"z", "x", "y", "cycle", "white"};
            cfg.color = modes[(modes.indexOf(cfg.color) + 1) % modes.size()]; break; }
        case Qt::Key_M: cfg.cube = !cfg.cube; break;
        case Qt::Key_P: cfg.perspective = std::min(100.0, cfg.perspective + 5.0); break;
        case Qt::Key_O: cfg.perspective = std::max(0.0, cfg.perspective - 5.0); break;
        case Qt::Key_R: yaw = 0.7; pitch = 0.5; zoom = 1.0; break;
        case Qt::Key_X: case Qt::Key_Y: case Qt::Key_Z: {
            int a = e->key() == Qt::Key_X ? 0 : e->key() == Qt::Key_Y ? 1 : 2;
            if (e->modifiers() & Qt::ShiftModifier) { sliceAxis = a; slice = -1; }   // Shift+x/y/z: slice axis
            else cfg.color = (a == 0 ? "x" : a == 1 ? "y" : "z");                    // x/y/z: colour by axis
            break; }
        case Qt::Key_BracketRight: slice = std::min(cfg.n - 1, slice + 1); break;
        case Qt::Key_BracketLeft: slice = std::max(-1, slice - 1); break;
        case Qt::Key_Plus: case Qt::Key_Equal: zoom = std::min(5.0, zoom * 1.1); break;
        case Qt::Key_Minus: zoom = std::max(0.3, zoom / 1.1); break;
        case Qt::Key_F: isFullScreen() ? showNormal() : showFullScreen(); break;
        default: break;
        }
    }

private:
    Config cfg;
    std::vector<P> pts;
    QTimer timer;
    QElapsedTimer clock, clock0 = [] { QElapsedTimer t; t.start(); return t; }();
    double yaw, pitch, zoom = 1.0, t = 0.0, moved = 0.0;
    bool paused = false, dragging = false;
    int slice = -1, sliceAxis = 2;
    QPointF last;
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("queens3d");
    QApplication::setApplicationVersion(QUEENS3D_VERSION);
    Config cfg;
    cfg.load();

    QCommandLineParser ap;
    ap.setApplicationDescription("Rotating 3D view of n^2 non-attacking queens, z = (2x - 4y) mod n (valid iff gcd(n,210)=1).");
    ap.addHelpOption();
    ap.addVersionOption();
    auto opt = [&](const char *name, const char *desc, const char *def = nullptr) {
        QCommandLineOption o(name, desc, "value", def ? QString(def) : QString()); ap.addOption(o); return o; };
    QCommandLineOption oN = opt("n", "board size (default 17; warns unless gcd(n,210)=1)");
    QCommandLineOption oSpeed = opt("speed", "rotation speed in degrees/second (default 8)");
    QCommandLineOption oPersp = opt("perspective", "0 (orthographic) .. 100 (default 33)");
    QCommandLineOption oSize = opt("size", "overall scale factor (default 1.0)");
    QCommandLineOption oDot = opt("dot", "dot size factor (default 1.0)");
    QCommandLineOption oColor = opt("color", "z | x | y | cycle | white (default z)");
    QCommandLineOption oBg = opt("background", "background colour, e.g. '#101418' or black");
    QCommandLineOption oFps = opt("fps", "frames per second (default 60)");
    QCommandLineOption oGrab = opt("grab", "render one frame to this PNG file and exit");
    QCommandLineOption oSizeWH = opt("window-size", "window size WxH for --grab (default 1280x800)");
    QCommandLineOption oYaw = opt("yaw", "initial yaw in radians (default 0.7)");
    QCommandLineOption oPitch = opt("pitch", "initial pitch in radians (default 0.5)");
    QCommandLineOption oNoWobble("no-wobble", "disable the gentle tilt wobble");
    QCommandLineOption oNoCube("no-cube", "hide the cube wireframe");
    QCommandLineOption oSaver("screensaver", "fullscreen, black, hidden cursor, quit on any input");
    QCommandLineOption oFull("fullscreen", "start fullscreen");
    QCommandLineOption oSave("write-config", "store the effective options in ~/.config/queens3d/queens3d.ini and exit");
    for (auto *o : {&oNoWobble, &oNoCube, &oSaver, &oFull, &oSave}) ap.addOption(*o);
    ap.process(app);

    if (ap.isSet(oN)) cfg.n = ap.value(oN).toInt();
    if (ap.isSet(oSpeed)) cfg.speed = ap.value(oSpeed).toDouble();
    if (ap.isSet(oPersp)) cfg.perspective = ap.value(oPersp).toDouble();
    if (ap.isSet(oSize)) cfg.size = ap.value(oSize).toDouble();
    if (ap.isSet(oDot)) cfg.dot = ap.value(oDot).toDouble();
    if (ap.isSet(oColor)) cfg.color = ap.value(oColor);
    if (ap.isSet(oBg)) cfg.bg = QColor(ap.value(oBg));
    if (ap.isSet(oFps)) cfg.fps = ap.value(oFps).toInt();
    if (ap.isSet(oNoWobble)) cfg.wobble = false;
    if (ap.isSet(oNoCube)) cfg.cube = false;
    if (ap.isSet(oSaver)) { cfg.saver = true; cfg.fullscreen = true; cfg.bg = QColor(0, 0, 0); }
    if (ap.isSet(oFull)) cfg.fullscreen = true;
    cfg.n = std::clamp(cfg.n, 2, 61);
    if (!cfg.bg.isValid()) cfg.bg = QColor(16, 20, 28);

    QTextStream err(stderr);
    if (std::gcd(cfg.n, 210) != 1)
        err << "warning: gcd(" << cfg.n << ",210) = " << std::gcd(cfg.n, 210)
            << " > 1, so this lattice contains attacking queens (it is still drawn).\n";
    if (ap.isSet(oSave)) { cfg.save(); err << "saved to " << Config::settings().fileName() << "\n"; return 0; }

    View v(cfg, ap.isSet(oYaw) ? ap.value(oYaw).toDouble() : 0.7, ap.isSet(oPitch) ? ap.value(oPitch).toDouble() : 0.5);
    v.setWindowTitle(QString("%1 queens on a %2x%2x%2 board").arg(cfg.n * cfg.n).arg(cfg.n));
    int w = 1280, h = 800;
    if (ap.isSet(oSizeWH)) { auto parts = ap.value(oSizeWH).split('x'); if (parts.size() == 2) { w = parts[0].toInt(); h = parts[1].toInt(); } }
    v.resize(w, h);
    if (ap.isSet(oGrab)) {
        v.show();
        QCoreApplication::processEvents();
        QPixmap pm = v.grab();
        return pm.save(ap.value(oGrab)) ? 0 : 1;
    }
    cfg.fullscreen ? v.showFullScreen() : v.show();
    return app.exec();
}
