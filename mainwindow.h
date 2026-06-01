#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <functional>
#include "app_context.h"

namespace Ui { class MainWindow; }

class QLineEdit;
class QDoubleSpinBox;
class QSlider;
class QGroupBox;
class Viewport;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void bindUi();
    void bindRow(QSlider *slider, QDoubleSpinBox *spin,
                 double sliderMin, double sliderMax,
                 int decimals, double factor, double defVal,
                 const std::function<void()> &apply);
    void linkSliderSpin(QSlider *slider, QDoubleSpinBox *spin,
                        double factor, const std::function<void()> &apply);
    void setSliderRange(QSlider *slider, double mn, double mx, double factor);
    void setControl(QSlider *slider, QDoubleSpinBox *spin, double factor, double value);

    void ensureContextInitialized();
    void openFile();
    void applySteps();
    void applyRange();
    void applyAxisScale();
    void applyCommonScale();
    void applyRotation();
    void applyTranslation();
    void resetView();

    void syncScaleControls();
    void setControlsEnabled(bool on);
    void showError(const QString &title);
    QSize canvasSize() const;

    Ui::MainWindow *ui_;
    AppContext context_;
    Viewport *viewport_;

    QLineEdit *fileEdit_;

    QSlider *stepXSlider_;    QDoubleSpinBox *stepXSpin_;
    QSlider *stepYSlider_;    QDoubleSpinBox *stepYSpin_;
    QSlider *stepZSlider_;    QDoubleSpinBox *stepZSpin_;
    QDoubleSpinBox *normMinSpin_;
    QDoubleSpinBox *normMaxSpin_;

    QSlider *commonSlider_;   QDoubleSpinBox *commonSpin_;
    QSlider *scaleXSlider_;   QDoubleSpinBox *scaleXSpin_;
    QSlider *scaleYSlider_;   QDoubleSpinBox *scaleYSpin_;
    QSlider *scaleZSlider_;   QDoubleSpinBox *scaleZSpin_;

    QSlider *rotXSlider_;     QDoubleSpinBox *rotXSpin_;
    QSlider *rotYSlider_;     QDoubleSpinBox *rotYSpin_;
    QSlider *rotZSlider_;     QDoubleSpinBox *rotZSpin_;

    QSlider *moveXSlider_;    QDoubleSpinBox *moveXSpin_;
    QSlider *moveYSlider_;    QDoubleSpinBox *moveYSpin_;
    QSlider *moveZSlider_;    QDoubleSpinBox *moveZSpin_;

    QGroupBox *normBox_;
    QGroupBox *scaleBox_;
    QGroupBox *rotateBox_;
    QGroupBox *translateBox_;
    QWidget   *resetBtn_;

    bool syncing_;
    bool contextInitialized_;
};

#endif
