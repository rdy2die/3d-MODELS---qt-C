#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "viewport.h"

#include <QPushButton>
#include <QLineEdit>
#include <QGroupBox>
#include <QDoubleSpinBox>
#include <QSlider>
#include <QFileDialog>
#include <QMessageBox>
#include <QString>
#include <QByteArray>
#include <QSize>
#include <QtGlobal>
#include <cstring>

static const double F_STEP  = 100.0;
static const double F_SCALE = 100.0;
static const double F_ROT   = 10.0;
static const double F_TRANS = 100.0;

static const double SPIN_LIM      = 1.0e300;
static const int    SPIN_DECIMALS = 12;

static const double DEF_STEP     = 1.0;
static const double DEF_NORM_MIN = 0.0;
static const double DEF_NORM_MAX = 30.0;
static const double DEF_ROT_X    = -62.0;
static const double DEF_ROT_Y    = 0.0;
static const double DEF_ROT_Z    = -28.0;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    ui_(new Ui::MainWindow),
    viewport_(nullptr),
    fileEdit_(nullptr),
    stepXSlider_(nullptr), stepXSpin_(nullptr),
    stepYSlider_(nullptr), stepYSpin_(nullptr),
    stepZSlider_(nullptr), stepZSpin_(nullptr),
    normMinSpin_(nullptr), normMaxSpin_(nullptr),
    commonSlider_(nullptr), commonSpin_(nullptr),
    scaleXSlider_(nullptr), scaleXSpin_(nullptr),
    scaleYSlider_(nullptr), scaleYSpin_(nullptr),
    scaleZSlider_(nullptr), scaleZSpin_(nullptr),
    rotXSlider_(nullptr), rotXSpin_(nullptr),
    rotYSlider_(nullptr), rotYSpin_(nullptr),
    rotZSlider_(nullptr), rotZSpin_(nullptr),
    moveXSlider_(nullptr), moveXSpin_(nullptr),
    moveYSlider_(nullptr), moveYSpin_(nullptr),
    moveZSlider_(nullptr), moveZSpin_(nullptr),
    normBox_(nullptr), scaleBox_(nullptr), rotateBox_(nullptr),
    translateBox_(nullptr), resetBtn_(nullptr),
    syncing_(false),
    contextInitialized_(false)
{
    ui_->setupUi(this);
    bindUi();
    viewport_->setContext(&context_);
    setControlsEnabled(false);

    // Обнуляем контекст, но не инициализируем
    std::memset(&context_, 0, sizeof(AppContext));
}

MainWindow::~MainWindow()
{
    if (contextInitialized_) {
        contextFree(&context_);
    }
    delete ui_;
    ui_ = nullptr;
}

void MainWindow::ensureContextInitialized()
{
    if (contextInitialized_) return;

    // Инициализация через точку входа
    executeCommand(&context_, CMD_INIT, nullptr, 0, 0, 0, 0, 0);
    contextInitialized_ = true;
    viewport_->setContext(&context_);
}

void MainWindow::linkSliderSpin(QSlider *slider, QDoubleSpinBox *spin,
                                double factor, const std::function<void()> &apply)
{
    connect(slider, &QSlider::valueChanged, this,
            [this, spin, factor, apply](int v) {
                if (syncing_) return;
                syncing_ = true;
                spin->setValue(v / factor);
                syncing_ = false;
                apply();
            });

    connect(spin, &QDoubleSpinBox::editingFinished, this,
            [this, slider, spin, factor, apply]() {
                if (syncing_) return;
                syncing_ = true;
                slider->setValue(qRound(spin->value() * factor));
                syncing_ = false;
                apply();
            });
}

void MainWindow::bindRow(QSlider *slider, QDoubleSpinBox *spin,
                         double sliderMin, double sliderMax,
                         int decimals, double factor, double defVal,
                         const std::function<void()> &apply)
{
    slider->setRange(qRound(sliderMin * factor), qRound(sliderMax * factor));
    slider->setMinimumWidth(110);

    spin->setRange(-SPIN_LIM, SPIN_LIM);
    spin->setDecimals(SPIN_DECIMALS);
    spin->setSingleStep(decimals >= 2 ? 0.1 : 1.0);
    spin->setFixedWidth(88);

    syncing_ = true;
    spin->setValue(defVal);
    slider->setValue(qRound(defVal * factor));
    syncing_ = false;

    linkSliderSpin(slider, spin, factor, apply);
}

void MainWindow::bindUi()
{
    viewport_     = ui_->viewport;
    fileEdit_     = ui_->fileEdit;
    normBox_      = ui_->normBox;
    scaleBox_     = ui_->scaleBox;
    rotateBox_    = ui_->rotateBox;
    translateBox_ = ui_->translateBox;
    resetBtn_     = ui_->resetButton;

    stepXSlider_ = ui_->stepXSlider; stepXSpin_ = ui_->stepXSpin;
    stepYSlider_ = ui_->stepYSlider; stepYSpin_ = ui_->stepYSpin;
    stepZSlider_ = ui_->stepZSlider; stepZSpin_ = ui_->stepZSpin;

    commonSlider_ = ui_->commonSlider; commonSpin_ = ui_->commonSpin;
    scaleXSlider_ = ui_->scaleXSlider; scaleXSpin_ = ui_->scaleXSpin;
    scaleYSlider_ = ui_->scaleYSlider; scaleYSpin_ = ui_->scaleYSpin;
    scaleZSlider_ = ui_->scaleZSlider; scaleZSpin_ = ui_->scaleZSpin;

    rotXSlider_ = ui_->rotXSlider; rotXSpin_ = ui_->rotXSpin;
    rotYSlider_ = ui_->rotYSlider; rotYSpin_ = ui_->rotYSpin;
    rotZSlider_ = ui_->rotZSlider; rotZSpin_ = ui_->rotZSpin;

    moveXSlider_ = ui_->moveXSlider; moveXSpin_ = ui_->moveXSpin;
    moveYSlider_ = ui_->moveYSlider; moveYSpin_ = ui_->moveYSpin;
    moveZSlider_ = ui_->moveZSlider; moveZSpin_ = ui_->moveZSpin;

    normMinSpin_ = ui_->normMinSpin;
    normMaxSpin_ = ui_->normMaxSpin;

    bindRow(stepXSlider_, stepXSpin_, 0.01, 50.0, 2, F_STEP, DEF_STEP, [this] { applySteps(); });
    bindRow(stepYSlider_, stepYSpin_, 0.01, 50.0, 2, F_STEP, DEF_STEP, [this] { applySteps(); });
    bindRow(stepZSlider_, stepZSpin_, 0.01, 50.0, 2, F_STEP, DEF_STEP, [this] { applySteps(); });

    bindRow(commonSlider_, commonSpin_, -10.0, 10.0, 2, F_SCALE, 1.0, [this] { applyCommonScale(); });
    bindRow(scaleXSlider_, scaleXSpin_, -10.0, 10.0, 2, F_SCALE, 1.0, [this] { applyAxisScale(); });
    bindRow(scaleYSlider_, scaleYSpin_, -10.0, 10.0, 2, F_SCALE, 1.0, [this] { applyAxisScale(); });
    bindRow(scaleZSlider_, scaleZSpin_, -10.0, 10.0, 2, F_SCALE, 1.0, [this] { applyAxisScale(); });

    bindRow(rotXSlider_, rotXSpin_, -360.0, 360.0, 1, F_ROT, DEF_ROT_X, [this] { applyRotation(); });
    bindRow(rotYSlider_, rotYSpin_, -360.0, 360.0, 1, F_ROT, DEF_ROT_Y, [this] { applyRotation(); });
    bindRow(rotZSlider_, rotZSpin_, -360.0, 360.0, 1, F_ROT, DEF_ROT_Z, [this] { applyRotation(); });

    bindRow(moveXSlider_, moveXSpin_, -100.0, 100.0, 2, F_TRANS, 0.0, [this] { applyTranslation(); });
    bindRow(moveYSlider_, moveYSpin_, -100.0, 100.0, 2, F_TRANS, 0.0, [this] { applyTranslation(); });
    bindRow(moveZSlider_, moveZSpin_, -100.0, 100.0, 2, F_TRANS, 0.0, [this] { applyTranslation(); });

    normMinSpin_->setRange(-SPIN_LIM, SPIN_LIM);
    normMinSpin_->setDecimals(SPIN_DECIMALS);
    normMinSpin_->setFixedWidth(82);
    normMinSpin_->setValue(DEF_NORM_MIN);

    normMaxSpin_->setRange(-SPIN_LIM, SPIN_LIM);
    normMaxSpin_->setDecimals(SPIN_DECIMALS);
    normMaxSpin_->setFixedWidth(82);
    normMaxSpin_->setValue(DEF_NORM_MAX);

    connect(normMinSpin_, &QDoubleSpinBox::editingFinished, this, [this] { applyRange(); });
    connect(normMaxSpin_, &QDoubleSpinBox::editingFinished, this, [this] { applyRange(); });

    connect(ui_->openButton, &QPushButton::clicked, this, &MainWindow::openFile);
    connect(ui_->resetButton, &QPushButton::clicked, this, &MainWindow::resetView);
}

void MainWindow::setSliderRange(QSlider *slider, double mn, double mx, double factor)
{
    syncing_ = true;
    slider->setRange(qRound(mn * factor), qRound(mx * factor));
    syncing_ = false;
}

void MainWindow::setControl(QSlider *slider, QDoubleSpinBox *spin, double factor, double value)
{
    syncing_ = true;
    spin->setValue(value);
    slider->setValue(qRound(value * factor));
    syncing_ = false;
}

QSize MainWindow::canvasSize() const
{
    QSize s = viewport_->size();
    if (s.width() < 2 || s.height() < 2)
        s = QSize(720, 560);
    return s;
}

void MainWindow::openFile()
{
    // Инициализация через точку входа при первом открытии файла
    ensureContextInitialized();

    const QString path = QFileDialog::getOpenFileName(
        this, QStringLiteral("Выберите CSV-файл"),
        QString(), QStringLiteral("CSV-файлы (*.csv *.txt);;Все файлы (*.*)"));
    if (path.isEmpty())
        return;

    const QSize s = canvasSize();
    const QByteArray utf8 = path.toUtf8();

    executeCommand(&context_, CMD_LOAD_FILE, utf8.constData(), 0, 0, 0, s.width(), s.height());
    if (context_.lastError[0]) {
        showError(QStringLiteral("Не удалось загрузить файл"));
        return;
    }

    fileEdit_->setText(path);
    setControlsEnabled(true);

    setControl(moveXSlider_, moveXSpin_, F_TRANS, 0.0);
    setControl(moveYSlider_, moveYSpin_, F_TRANS, 0.0);
    setControl(moveZSlider_, moveZSpin_, F_TRANS, 0.0);

    executeCommand(&context_, CMD_SET_STEPS, "",
                   stepXSpin_->value(), stepYSpin_->value(), stepZSpin_->value(),
                   s.width(), s.height());
    executeCommand(&context_, CMD_SET_RANGE, "",
                   normMinSpin_->value(), normMaxSpin_->value(), 0.0,
                   s.width(), s.height());
    if (context_.lastError[0])
        showError(QStringLiteral("Параметры нормировки"));

    executeCommand(&context_, CMD_SET_ROTATION, "",
                   rotXSpin_->value(), rotYSpin_->value(), rotZSpin_->value(),
                   s.width(), s.height());
    executeCommand(&context_, CMD_SET_SCALE, "",
                   scaleXSpin_->value(), scaleYSpin_->value(), scaleZSpin_->value(),
                   s.width(), s.height());
    executeCommand(&context_, CMD_SET_TRANSLATION, "", 0.0, 0.0, 0.0, s.width(), s.height());
    executeCommand(&context_, CMD_FIT, "", 0.0, 0.0, 0.0, s.width(), s.height());

    const double ext = (context_.radius > 0.0 ? context_.radius : 50.0) * 2.0;
    setSliderRange(moveXSlider_, -ext, ext, F_TRANS);
    setSliderRange(moveYSlider_, -ext, ext, F_TRANS);
    setSliderRange(moveZSlider_, -ext, ext, F_TRANS);

    syncScaleControls();
    viewport_->refresh();
}

void MainWindow::applySteps()
{
    if (!contextInitialized_) return;
    const QSize s = canvasSize();
    executeCommand(&context_, CMD_SET_STEPS, "",
                   stepXSpin_->value(), stepYSpin_->value(), stepZSpin_->value(),
                   s.width(), s.height());
    if (context_.lastError[0]) { showError(QStringLiteral("Некорректный шаг")); return; }
    viewport_->refresh();
}

void MainWindow::applyRange()
{
    if (!contextInitialized_) return;
    const QSize s = canvasSize();
    executeCommand(&context_, CMD_SET_RANGE, "",
                   normMinSpin_->value(), normMaxSpin_->value(), 0.0,
                   s.width(), s.height());
    if (context_.lastError[0]) { showError(QStringLiteral("Некорректный диапазон")); return; }
    viewport_->refresh();
}

void MainWindow::applyAxisScale()
{
    if (!contextInitialized_) return;
    const QSize s = canvasSize();
    executeCommand(&context_, CMD_SET_SCALE, "",
                   scaleXSpin_->value(), scaleYSpin_->value(), scaleZSpin_->value(),
                   s.width(), s.height());
    if (context_.lastError[0]) { showError(QStringLiteral("Масштаб")); return; }
    viewport_->refresh();
}

void MainWindow::applyCommonScale()
{
    if (!contextInitialized_) return;
    const QSize s = canvasSize();
    const double v = commonSpin_->value();
    executeCommand(&context_, CMD_SET_SCALE, "", v, v, v, s.width(), s.height());
    if (context_.lastError[0]) { showError(QStringLiteral("Масштаб")); return; }

    setControl(scaleXSlider_, scaleXSpin_, F_SCALE, v);
    setControl(scaleYSlider_, scaleYSpin_, F_SCALE, v);
    setControl(scaleZSlider_, scaleZSpin_, F_SCALE, v);
    viewport_->refresh();
}

void MainWindow::applyRotation()
{
    if (!contextInitialized_) return;
    const QSize s = canvasSize();
    executeCommand(&context_, CMD_SET_ROTATION, "",
                   rotXSpin_->value(), rotYSpin_->value(), rotZSpin_->value(),
                   s.width(), s.height());
    if (context_.lastError[0]) { showError(QStringLiteral("Поворот")); return; }
    viewport_->refresh();
}

void MainWindow::applyTranslation()
{
    if (!contextInitialized_) return;
    const QSize s = canvasSize();
    executeCommand(&context_, CMD_SET_TRANSLATION, "",
                   moveXSpin_->value(), moveYSpin_->value(), moveZSpin_->value(),
                   s.width(), s.height());
    if (context_.lastError[0]) { showError(QStringLiteral("Перенос")); return; }
    viewport_->refresh();
}

void MainWindow::resetView()
{
    if (!contextInitialized_) return;
    const QSize s = canvasSize();
    executeCommand(&context_, CMD_RESET, "", 0.0, 0.0, 0.0, s.width(), s.height());
    if (context_.lastError[0]) { showError(QStringLiteral("Сброс вида")); return; }

    setControl(rotXSlider_, rotXSpin_, F_ROT, DEF_ROT_X);
    setControl(rotYSlider_, rotYSpin_, F_ROT, DEF_ROT_Y);
    setControl(rotZSlider_, rotZSpin_, F_ROT, DEF_ROT_Z);

    setControl(commonSlider_, commonSpin_, F_SCALE, 1.0);
    setControl(scaleXSlider_, scaleXSpin_, F_SCALE, 1.0);
    setControl(scaleYSlider_, scaleYSpin_, F_SCALE, 1.0);
    setControl(scaleZSlider_, scaleZSpin_, F_SCALE, 1.0);

    setControl(moveXSlider_, moveXSpin_, F_TRANS, 0.0);
    setControl(moveYSlider_, moveYSpin_, F_TRANS, 0.0);
    setControl(moveZSlider_, moveZSpin_, F_TRANS, 0.0);

    viewport_->refresh();
}

void MainWindow::syncScaleControls()
{
    if (!contextInitialized_) return;
    const double sx = context_.params.scaleX;
    const double sy = context_.params.scaleY;
    const double sz = context_.params.scaleZ;
    setControl(scaleXSlider_, scaleXSpin_, F_SCALE, sx);
    setControl(scaleYSlider_, scaleYSpin_, F_SCALE, sy);
    setControl(scaleZSlider_, scaleZSpin_, F_SCALE, sz);
    if (sx == sy && sy == sz)
        setControl(commonSlider_, commonSpin_, F_SCALE, sx);
}

void MainWindow::setControlsEnabled(bool on)
{
    if (normBox_)      normBox_->setEnabled(on);
    if (scaleBox_)     scaleBox_->setEnabled(on);
    if (rotateBox_)    rotateBox_->setEnabled(on);
    if (translateBox_) translateBox_->setEnabled(on);
    if (resetBtn_)     resetBtn_->setEnabled(on);
}

void MainWindow::showError(const QString &title)
{
    const QString msg = context_.lastError[0]
                            ? QString::fromUtf8(context_.lastError)
                            : QStringLiteral("Неизвестная ошибка.");
    QMessageBox::warning(this, title, msg);
}
