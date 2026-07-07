// Starbow — flight at relativistic speed
// Starfield: relativistic aberration + Doppler shift (blackbody stays blackbody
// under Doppler: T' = D T) + headlight beaming (point-source flux ~ D^3).
// A lattice of rings at rest in the star frame is rendered via retarded
// positions (light-travel time solved per vertex), which produces the
// Terrell-Penrose distortion with no extra machinery. c = 1.
// C++17 / Qt6 Widgets, no other dependencies.

#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QTimer>
#include <QElapsedTimer>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QCheckBox>
#include <QSlider>
#include <QPushButton>
#include <QLabel>
#include <QGroupBox>
#include <QStyleFactory>

#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <random>
#include <thread>
#include <vector>

static inline float clampf(float v, float lo, float hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

// Blackbody temperature -> linear-ish RGB (Tanner Helland fit, normalized)
static void blackbodyRGB(float T, float &r, float &g, float &b)
{
    T = clampf(T, 1000.f, 40000.f) / 100.f;
    if (T <= 66.f) {
        r = 1.f;
        g = clampf((99.47f * std::log(T) - 161.12f) / 255.f, 0.f, 1.f);
        b = T <= 19.f ? 0.f
            : clampf((138.52f * std::log(T - 10.f) - 305.04f) / 255.f, 0.f, 1.f);
    } else {
        r = clampf(329.7f * std::pow(T - 60.f, -0.1332f) / 255.f, 0.f, 1.f);
        g = clampf(288.12f * std::pow(T - 60.f, -0.0755f) / 255.f, 0.f, 1.f);
        b = 1.f;
    }
}

struct SimParams {
    float beta       = 0.90f;
    float fovDeg     = 90.f;
    int   stars      = 30000;
    bool  beaming    = true;
    bool  doppler    = true;
    bool  lattice    = true;
    float exposure   = 1.0f;
    bool  paused     = false;
};

class RelativityCanvas : public QWidget
{
    Q_OBJECT
public:
    explicit RelativityCanvas(QWidget *parent = nullptr)
    {
        setMinimumSize(640, 480);
        if (const char *b = getenv("RELA_BETA"))
            params.beta = clampf(float(atof(b)), 0.f, 0.995f);
        buildStars();
        connect(&m_timer, &QTimer::timeout, this, &RelativityCanvas::frame);
        m_timer.start(16);
        m_clock.start();
    }

    SimParams params;

    void buildStars()
    {
        m_dir.resize(size_t(params.stars) * 3);
        m_temp.resize(params.stars);
        m_lum.resize(params.stars);
        std::mt19937 rng(0x57A125);
        std::uniform_real_distribution<float> u(0.f, 1.f);
        for (int i = 0; i < params.stars; ++i) {
            // isotropic directions
            float z = 2.f * u(rng) - 1.f;
            float a = 6.2831853f * u(rng);
            float s = std::sqrt(std::max(0.f, 1.f - z * z));
            m_dir[3 * i]     = s * std::cos(a);
            m_dir[3 * i + 1] = s * std::sin(a);
            m_dir[3 * i + 2] = z;
            // temperature: mostly cool stars, a few hot ones
            float t = u(rng);
            m_temp[i] = 2800.f + 9000.f * t * t * t;
            float l = u(rng);
            m_lum[i] = 0.25f + 2.5f * l * l;
        }
    }

signals:
    void statsChanged();

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.drawImage(0, 0, m_image);
    }

    void resizeEvent(QResizeEvent *) override
    {
        m_image = QImage(std::max(64, width()), std::max(64, height()),
                         QImage::Format_RGB32);
        m_accum.assign(size_t(m_image.width()) * m_image.height() * 3, 0.f);
    }

    void mousePressEvent(QMouseEvent *e) override { m_last = e->pos(); }
    void mouseMoveEvent(QMouseEvent *e) override
    {
        if (e->buttons() & Qt::LeftButton) {
            m_lookYaw   += (e->pos().x() - m_last.x()) * 0.004f;
            m_lookPitch += (e->pos().y() - m_last.y()) * 0.004f;
            m_lookPitch = clampf(m_lookPitch, -1.5f, 1.5f);
            m_last = e->pos();
        }
    }
    void wheelEvent(QWheelEvent *e) override
    {
        params.fovDeg = clampf(params.fovDeg
                               * std::pow(0.999f, float(e->angleDelta().y())),
                               25.f, 140.f);
    }

private slots:
    void frame()
    {
        render();
        update();
        if (const char *df = getenv("DUMP_FRAMES")) {
            static int left = atoi(df);
            if (--left <= 0) { m_image.save("dump.png"); QApplication::quit(); }
        }
        if (!m_statClock.isValid() || m_statClock.hasExpired(400)) {
            emit statsChanged();
            m_statClock.restart();
        }
    }

private:
    static int threadCount()
    {
        return std::max(2u, std::thread::hardware_concurrency());
    }

    // camera basis from look yaw/pitch (motion is along +z)
    void cameraAxes(float f[3], float r[3], float up[3]) const
    {
        const float cy = std::cos(m_lookYaw), sy = std::sin(m_lookYaw);
        const float cp = std::cos(m_lookPitch), sp = std::sin(m_lookPitch);
        f[0] = sy * cp; f[1] = -sp; f[2] = cy * cp;
        r[0] = cy; r[1] = 0.f; r[2] = -sy;
        up[0] = f[1] * r[2] - f[2] * r[1];
        up[1] = f[2] * r[0] - f[0] * r[2];
        up[2] = f[0] * r[1] - f[1] * r[0];
    }

    bool projectDir(const float d[3], const float f[3], const float r[3],
                    const float up[3], float focal, float &sx, float &sy) const
    {
        const float dz = d[0] * f[0] + d[1] * f[1] + d[2] * f[2];
        if (dz < 1e-4f) return false; // behind camera
        const float dx = d[0] * r[0] + d[1] * r[1] + d[2] * r[2];
        const float dy = d[0] * up[0] + d[1] * up[1] + d[2] * up[2];
        sx = m_image.width() * 0.5f + focal * dx / dz;
        sy = m_image.height() * 0.5f - focal * dy / dz;
        return sx >= 0 && sy >= 0 && sx < m_image.width() - 1
            && sy < m_image.height() - 1;
    }

    void render()
    {
        const int W2 = m_image.width(), H2 = m_image.height();
        if (m_accum.size() != size_t(W2) * H2 * 3)
            m_accum.assign(size_t(W2) * H2 * 3, 0.f);
        std::fill(m_accum.begin(), m_accum.end(), 0.f);

        const float beta = params.beta;
        const float gamma = 1.f / std::sqrt(1.f - beta * beta);
        const float focal = 0.5f * std::min(W2, H2)
                          / std::tan(params.fovDeg * 3.14159265f / 360.f);
        float fwd[3], rgt[3], upv[3];
        cameraAxes(fwd, rgt, upv);

        // ---- stars: aberration + Doppler + beaming, multithreaded into
        //      per-thread accumulators would cost memory; races on += are
        //      benign for a starfield, so deposit directly.
        const int n = params.stars;
        const int T = threadCount();
        std::vector<std::thread> th;
        for (int t = 0; t < T; ++t) {
            th.emplace_back([&, t] {
                for (int i = t; i < n; i += T) {
                    const float dx = m_dir[3 * i], dy = m_dir[3 * i + 1],
                                dz = m_dir[3 * i + 2];
                    // aberration: star direction (unit, rest frame) -> ship frame
                    const float cz = (dz + beta) / (1.f + beta * dz);
                    const float k = std::sqrt(std::max(0.f, 1.f - cz * cz))
                                  / std::max(1e-6f, std::sqrt(dx * dx + dy * dy));
                    float d[3] = { dx * k, dy * k, cz };
                    // Doppler factor for the observed direction
                    const float D = 1.f / (gamma * (1.f - beta * cz));
                    float sx, sy;
                    if (!projectDir(d, fwd, rgt, upv, focal, sx, sy)) continue;

                    float r, g, b;
                    blackbodyRGB(params.doppler ? m_temp[i] * D : m_temp[i],
                                 r, g, b);
                    float flux = m_lum[i] * params.exposure * 0.9f;
                    if (params.beaming) flux *= D * D * D;
                    flux = clampf(flux, 0.f, 40.f);

                    // bilinear splat
                    const int x0 = int(sx), y0 = int(sy);
                    const float fx2 = sx - x0, fy2 = sy - y0;
                    const float w[4] = { (1 - fx2) * (1 - fy2), fx2 * (1 - fy2),
                                         (1 - fx2) * fy2, fx2 * fy2 };
                    const int off[4] = { 0, 1, W2, W2 + 1 };
                    float *base = &m_accum[3 * (size_t(y0) * W2 + x0)];
                    for (int q = 0; q < 4; ++q) {
                        float *acc = base + 3 * off[q];
                        acc[0] += r * flux * w[q];
                        acc[1] += g * flux * w[q];
                        acc[2] += b * flux * w[q];
                    }
                }
            });
        }
        for (auto &x : th) x.join();

        // ---- tone map
        {
            std::vector<std::thread> th2;
            for (int t = 0; t < T; ++t) {
                th2.emplace_back([&, t] {
                    for (int y = t; y < H2; y += T) {
                        QRgb *out = reinterpret_cast<QRgb *>(m_image.scanLine(y));
                        const float *acc = &m_accum[3 * size_t(y) * W2];
                        for (int x = 0; x < W2; ++x) {
                            const float r = 1.f - std::exp(-acc[3 * x]);
                            const float g = 1.f - std::exp(-acc[3 * x + 1]);
                            const float b = 1.f - std::exp(-acc[3 * x + 2]);
                            out[x] = qRgb(int(4 + r * 251), int(4 + g * 251),
                                          int(8 + b * 247));
                        }
                    }
                });
            }
            for (auto &x : th2) x.join();
        }

        // ---- lattice of rings, rendered at retarded positions
        if (params.lattice)
            drawLattice(beta, gamma, fwd, rgt, upv, focal);
    }

    // apparent (retarded) position of a point at rest in the star frame.
    // In the ship frame the point moves with u = (0,0,-beta); observation at
    // the origin at t = 0; emission at t_r < 0 with |P(t_r)| = -t_r (c = 1).
    bool retarded(const float x0[3], float beta, float out[3]) const
    {
        const float uz = -beta;
        const float a = beta * beta - 1.f;              // u^2 - c^2
        const float bq = 2.f * x0[2] * uz;
        const float c = x0[0] * x0[0] + x0[1] * x0[1] + x0[2] * x0[2];
        const float disc = bq * bq - 4.f * a * c;
        if (disc < 0.f) return false;
        const float tr = (-bq + std::sqrt(disc)) / (2.f * a); // negative root
        if (tr >= 0.f) return false;
        out[0] = x0[0];
        out[1] = x0[1];
        out[2] = x0[2] + uz * tr;
        return true;
    }

    void drawLattice(float beta, float gamma, const float f[3],
                     const float r[3], const float up[3], float focal)
    {
        QPainter p(&m_image);
        p.setRenderHint(QPainter::Antialiasing);

        // rings around the flight axis, spaced along z, scrolling toward us
        const float spacing = 14.f, radius = 5.f;
        const int SEG = 40, NRINGS = 22;
        const float t = params.paused ? m_frozenT
                                      : float(m_clock.elapsed()) * 0.001f;
        if (params.paused) {} else m_frozenT = t;
        const float scroll = std::fmod(t * beta * 8.f, spacing);

        for (int ring = 0; ring < NRINGS; ++ring) {
            const float z0 = -spacing * 2.f + ring * spacing - scroll;
            QPointF prev; bool prevOk = false;
            float prevD = 1.f;
            for (int s = 0; s <= SEG; ++s) {
                const float a = 6.2831853f * s / SEG;
                const float x0[3] = { radius * std::cos(a),
                                      radius * std::sin(a), z0 };
                float ap[3];
                if (!retarded(x0, beta, ap)) { prevOk = false; continue; }
                const float len = std::sqrt(ap[0] * ap[0] + ap[1] * ap[1]
                                            + ap[2] * ap[2]);
                if (len < 0.4f) { prevOk = false; continue; }
                const float d[3] = { ap[0] / len, ap[1] / len, ap[2] / len };
                // Doppler for a source moving with u = (0,0,-beta):
                // n points from source to observer = -d
                const float D = 1.f / (gamma * (1.f - beta * d[2]));
                float sx, sy;
                if (!projectDir(d, f, r, up, focal, sx, sy)) { prevOk = false; continue; }
                if (prevOk) {
                    const float Dm = 0.5f * (D + prevD);
                    float cr, cg, cb;
                    blackbodyRGB(params.doppler ? 6600.f * Dm : 6600.f,
                                 cr, cg, cb);
                    float bright = clampf((params.beaming ? Dm * Dm : 1.f)
                                          * 6.f / (len + 3.f), 0.06f, 1.f);
                    p.setPen(QPen(QColor(int(cr * 255 * bright),
                                         int(cg * 255 * bright),
                                         int(cb * 255 * bright)), 1.4));
                    p.drawLine(prev, QPointF(sx, sy));
                }
                prev = QPointF(sx, sy);
                prevOk = true; prevD = D;
            }
        }
    }

    QImage m_image{800, 600, QImage::Format_RGB32};
    std::vector<float> m_accum;
    std::vector<float> m_dir, m_temp, m_lum;

    float m_lookYaw = 0.f, m_lookPitch = 0.f, m_frozenT = 0.f;
    QPoint m_last;
    QTimer m_timer;
    QElapsedTimer m_clock, m_statClock;
};

// -------------------------------------------------------------------- window

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow()
    {
        setWindowTitle("Starbow — relativistic flight");
        auto *canvas = new RelativityCanvas;

        auto *beta = new QSlider(Qt::Horizontal);
        beta->setRange(0, 995);
        beta->setValue(int(canvas->params.beta * 1000));
        auto *betaLabel = new QLabel(QString::number(canvas->params.beta, 'f', 3));

        auto *stars = new QSpinBox;
        stars->setRange(2000, 200000); stars->setSingleStep(5000);
        stars->setValue(canvas->params.stars);

        auto *expo = new QDoubleSpinBox;
        expo->setRange(0.1, 8.0); expo->setSingleStep(0.1);
        expo->setValue(canvas->params.exposure);

        auto *doppler = new QCheckBox("Doppler shift");
        doppler->setChecked(true);
        auto *beaming = new QCheckBox("Headlight beaming (D^3)");
        beaming->setChecked(true);
        auto *lattice = new QCheckBox("Ring lattice (Terrell)");
        lattice->setChecked(true);
        auto *pause = new QPushButton("Pause scroll");
        pause->setCheckable(true);

        auto *hint = new QLabel("LMB drag: look around\nWheel: FOV");
        hint->setStyleSheet("color:#889");
        auto *stats = new QLabel;
        stats->setStyleSheet("color:#8fa;font-family:monospace");

        auto *form = new QFormLayout;
        auto *betaRow = new QHBoxLayout;
        betaRow->addWidget(beta); betaRow->addWidget(betaLabel);
        form->addRow("beta = v/c", betaRow);
        form->addRow("Stars", stars);
        form->addRow("Exposure", expo);
        form->addRow(doppler);
        form->addRow(beaming);
        form->addRow(lattice);
        form->addRow(pause);
        form->addRow(hint);
        form->addRow(stats);

        auto *group = new QGroupBox("Parameters");
        group->setLayout(form);
        group->setFixedWidth(280);

        auto *layout = new QHBoxLayout(this);
        layout->addWidget(group);
        layout->addWidget(canvas, 1);

        connect(beta, &QSlider::valueChanged, this, [canvas, betaLabel](int v) {
            canvas->params.beta = v / 1000.f;
            betaLabel->setText(QString::number(canvas->params.beta, 'f', 3));
        });
        connect(stars, &QSpinBox::valueChanged, this, [canvas](int v) {
            canvas->params.stars = v;
            canvas->buildStars();
        });
        connect(expo, &QDoubleSpinBox::valueChanged, this, [canvas](double v) { canvas->params.exposure = float(v); });
        connect(doppler, &QCheckBox::toggled, this, [canvas](bool b) { canvas->params.doppler = b; });
        connect(beaming, &QCheckBox::toggled, this, [canvas](bool b) { canvas->params.beaming = b; });
        connect(lattice, &QCheckBox::toggled, this, [canvas](bool b) { canvas->params.lattice = b; });
        connect(pause, &QPushButton::toggled, this, [canvas](bool b) { canvas->params.paused = b; });
        connect(canvas, &RelativityCanvas::statsChanged, this, [canvas, stats] {
            const float b = canvas->params.beta;
            stats->setText(QString("gamma = %1")
                           .arg(1.f / std::sqrt(1.f - b * b), 0, 'f', 3));
        });

        resize(1280, 800);
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setStyle(QStyleFactory::create("Fusion"));
    QPalette pal;
    pal.setColor(QPalette::Window, QColor(37, 37, 42));
    pal.setColor(QPalette::WindowText, QColor(220, 220, 224));
    pal.setColor(QPalette::Base, QColor(28, 28, 32));
    pal.setColor(QPalette::Text, QColor(220, 220, 224));
    pal.setColor(QPalette::Button, QColor(48, 48, 54));
    pal.setColor(QPalette::ButtonText, QColor(220, 220, 224));
    pal.setColor(QPalette::Highlight, QColor(70, 120, 200));
    app.setPalette(pal);

    MainWindow w;
    w.show();
    return app.exec();
}

#include "main.moc"
