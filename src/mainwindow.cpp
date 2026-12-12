#include "mainwindow.h"
#include "customkeyboarddialog.h"
#include "custominputhandler.h"
#include "ui_mainwindow.h"
#include "hidhelper.h"
#include <hidapi/hidapi.h>
#include <QMessageBox>
#include <QTimer>
#include <QThread>
#include <QStandardPaths>
#include <utility>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    mouseSettings.loadFromFile();

    hid_init();
    ui->setupUi(this);
    
    // Setup button group for static RGB color selection
    staticColorGroup = new QButtonGroup(this);
    staticColorGroup->addButton(ui->rgbStaticRed, 0);
    staticColorGroup->addButton(ui->rgbStaticPurple, 1);
    staticColorGroup->addButton(ui->rgbStaticBlue, 2);
    staticColorGroup->addButton(ui->rgbStaticMagenta, 3);
    
    hid_device *dev = HIDHelper::openMouseInterface(this);
    HIDHelper::applyMouseSettings(dev, mouseSettings); // Apply config on startup, since config is not persistently stored on mouse
    hid_close(dev);

    initUIFields(mouseSettings);
    hid_device *specialInputInterface = HIDHelper::openKeyboardInterface();
    if(specialInputInterface) {
        inputHandlerThread = new QThread();
        MouseInputHandler *im = new MouseInputHandler(specialInputInterface, &mouseSettings);
        im->moveToThread(inputHandlerThread);
        connect(im, &MouseInputHandler::input, this, &MainWindow::handleSpecialInput);
        connect(inputHandlerThread, &QThread::started, im, &MouseInputHandler::run);
        connect(inputHandlerThread, &QThread::finished, im, &MouseInputHandler::deleteLater);
        inputHandlerThread->start();
    }

    rgbPreview.init(ui->rgb_mouse_display, ui->rgb_mouse_base, { ui->rgb_mouse_red, ui->rgb_mouse_purple, ui->rgb_mouse_blue, ui->rgb_mouse_magenta });

    QTimer *eventLoopTimer = new QTimer(this);
    connect(eventLoopTimer, &QTimer::timeout, this, [this]{onEventLoop();}); // Update event loop
    eventLoopTimer->start(1000/30);
}

MainWindow::~MainWindow()
{
    if(inputHandlerThread) {
        inputHandlerThread->requestInterruption();
        inputHandlerThread->quit();
        inputHandlerThread->wait();
    }
    hid_exit();
    delete ui;
}

void MainWindow::onEventLoop() {
    if(ui->tabWidget->currentIndex() == 1) { // Only preview in RGB Tab
        rgbPreview.draw(mouseSettings.rgbMode, mouseSettings.staticRgbColor);
    }
}

void MainWindow::handleSpecialInput(unsigned char type, unsigned char mouseKeyPressed, unsigned char dpi) {
    if(type == 0x06) { // Button Pressed or Released
        if(dpi != 0x80) { // button not released (Pressed)
            mouseSettings.activeDpi = dpi;
            syncStaticColorFromActiveDpi();
            updateDpiUI();
        }
    }
}

void MainWindow::initUIFields(const MouseSettings settings) {
    // RGB
    ui->rgbNone->setChecked(settings.rgbMode == 0x17);
    ui->rgbStatic->setChecked(settings.rgbMode == 0x16);
    ui->rgbSuperFast->setChecked(settings.rgbMode == 0x15);
    ui->rgbFast->setChecked(settings.rgbMode == 0x13);
    ui->rgbSlow->setChecked(settings.rgbMode == 0x10);

    // Static RGB Color
    switch(settings.staticRgbColor) {
        case 0:
            ui->rgbStaticRed->setChecked(true);
            break;
        case 1:
            ui->rgbStaticPurple->setChecked(true);
            break;
        case 2:
            ui->rgbStaticBlue->setChecked(true);
            break;
        case 3:
            ui->rgbStaticMagenta->setChecked(true);
            break;
        default:
            ui->rgbStaticBlue->setChecked(true);
    }

    // DPI
    for(int i = 0; i < settings.DPI_PROFILES; i++) {
        QRadioButton* radio = i == 0 ? ui->dpi1Radio : i == 1 ? ui->dpi2Radio : i == 2 ? ui->dpi3Radio : ui->dpi4Radio;
        QCheckBox* enabled_cb = i == 0 ? ui->dpi1Enabled : i == 1 ? ui->dpi2Enabled : i == 2 ? ui->dpi3Enabled : ui->dpi4Enabled;
        radio->setChecked(i == settings.activeDpi);
        enabled_cb->setChecked(settings.dpiProfiles[i].enabled);
    }

    updateDpiUI();

    // Scroll Mode
    ui->scrollRadio->setChecked(settings.scrollMode == 0x00);
    ui->volumeRadio->setChecked(settings.scrollMode == 0x01);

    // Fire Rate
    ui->fireRateSlider->setValue(settings.fireRate);

    // Bindings
    ui->lmbComboBox->setCurrentIndex(settings.buttons[0].bindedAction);
    ui->mmbComboBox->setCurrentIndex(settings.buttons[1].bindedAction);
    ui->rmbComboBox->setCurrentIndex(settings.buttons[2].bindedAction);
    ui->sfdComboBox->setCurrentIndex(settings.buttons[3].bindedAction);
    ui->sbdComboBox->setCurrentIndex(settings.buttons[4].bindedAction);
    ui->mbdComboBox->setCurrentIndex(settings.buttons[5].bindedAction);
}

void MainWindow::promptCustomBindingDialog(int buttonIndex) {
    MouseSettings::MouseButton &btn = mouseSettings.buttons[buttonIndex];
    CustomKeyboardDialog *dialog = new CustomKeyboardDialog(btn, this);
    dialog->exec();
    delete dialog;
}

void MainWindow::on_rgbSlow_clicked()
{
    mouseSettings.rgbMode = MouseSettings::RGBMode::SLOW;
}

void MainWindow::on_rgbFast_clicked()
{
    mouseSettings.rgbMode = MouseSettings::RGBMode::FAST;
}

void MainWindow::on_rgbSuperFast_clicked()
{
    mouseSettings.rgbMode = MouseSettings::RGBMode::VERY_FAST;
}

void MainWindow::on_rgbStatic_clicked()
{
    selectStaticColor(mouseSettings.staticRgbColor);
}


void MainWindow::on_rgbNone_clicked()
{
    mouseSettings.rgbMode = MouseSettings::RGBMode::OFF;
}

// Picking a static colour swaps the current DPI profile into
// that colour's slot (red=2, purple=3, blue=0, magenta=1), so
// the LED shows the chosen colour at the same cursor speed.
// The DPI tab is refreshed so the new cycle order is visible;
// the swap is saved on Apply like every other setting.
void MainWindow::selectStaticColor(int color)
{
    int targetProfile = MouseSettings::dpiProfileForStaticColor(color);
    if(targetProfile != mouseSettings.activeDpi) {
        std::swap(mouseSettings.dpiProfiles[mouseSettings.activeDpi],
                  mouseSettings.dpiProfiles[targetProfile]);
        mouseSettings.activeDpi = targetProfile;
    }
    mouseSettings.staticRgbColor = MouseSettings::normalizeStaticRgbColor(color);
    mouseSettings.rgbMode = MouseSettings::RGBMode::STATIC;
    ui->rgbStatic->setChecked(true);
    updateDpiUI();
}

// In static mode the colour follows the active DPI profile,
// so a DPI change (GUI radio or the mouse DPI button) also
// changes the static colour. Keep the colour radios and the
// preview in sync with what the LED will actually show.
void MainWindow::syncStaticColorFromActiveDpi()
{
    if(mouseSettings.rgbMode != MouseSettings::RGBMode::STATIC) return;
    mouseSettings.staticRgbColor =
        MouseSettings::staticColorForDpiProfile(mouseSettings.activeDpi);
    if(QAbstractButton *button = staticColorGroup->button(mouseSettings.staticRgbColor)) {
        button->setChecked(true);
    }
}

void MainWindow::on_rgbStaticRed_clicked()
{
    selectStaticColor(staticColorGroup->id(ui->rgbStaticRed));
}

void MainWindow::on_rgbStaticPurple_clicked()
{
    selectStaticColor(staticColorGroup->id(ui->rgbStaticPurple));
}

void MainWindow::on_rgbStaticBlue_clicked()
{
    selectStaticColor(staticColorGroup->id(ui->rgbStaticBlue));
}

void MainWindow::on_rgbStaticMagenta_clicked()
{
    selectStaticColor(staticColorGroup->id(ui->rgbStaticMagenta));
}

void MainWindow::on_applyButton_clicked()
{
    hid_device *dev = HIDHelper::openMouseInterface(this);
    HIDHelper::applyMouseSettings(dev, mouseSettings);
    hid_close(dev);
    mouseSettings.saveToFile();
}

void MainWindow::on_lmbComboBox_activated(int index)
{
    mouseSettings.buttons[0].bindedAction = index;
    if(index == 11) promptCustomBindingDialog(0);
}

void MainWindow::on_mmbComboBox_activated(int index)
{
    mouseSettings.buttons[1].bindedAction = index;
    if(index == 11) promptCustomBindingDialog(1);
}

void MainWindow::on_rmbComboBox_activated(int index)
{
    mouseSettings.buttons[2].bindedAction = index;
    if(index == 11) promptCustomBindingDialog(2);
}

void MainWindow::on_sfdComboBox_activated(int index)
{
    mouseSettings.buttons[3].bindedAction = index;
    if(index == 11) promptCustomBindingDialog(3);
}

void MainWindow::on_sbdComboBox_activated(int index)
{
    mouseSettings.buttons[4].bindedAction = index;
    if(index == 11) promptCustomBindingDialog(4);
}

void MainWindow::on_mbdComboBox_activated(int index)
{
    mouseSettings.buttons[5].bindedAction = index;
    if(index == 11) promptCustomBindingDialog(5);
}

void MainWindow::on_flashRGBButton_clicked()
{
    // Start flashing
    for(int i = 0; i < 30; i++) {
        QTimer::singleShot(i * 100, this, [this, i]{
            hid_device *dev = HIDHelper::openMouseInterface(this);
            HIDHelper::sendMouseReport(dev, HIDHelper::RGB, 0x7f, i % 2 != 0 ? mouseSettings.rgbMode : 0x17);
            hid_close(dev);
        });
    }
}

void MainWindow::updateDpiUI() {
    for(int i = 0; i < mouseSettings.DPI_PROFILES; i++) {
        QRadioButton* radio = i == 0 ? ui->dpi1Radio : i == 1 ? ui->dpi2Radio : i == 2 ? ui->dpi3Radio : ui->dpi4Radio;
        QCheckBox* enabled_cb = i == 0 ? ui->dpi1Enabled : i == 1 ? ui->dpi2Enabled : i == 2 ? ui->dpi3Enabled : ui->dpi4Enabled;
        QLabel* label = i == 0 ? ui->dpi1Value : i == 1 ? ui->dpi2Value : i == 2 ? ui->dpi3Value : ui->dpi4Value;
        radio->setChecked(i == mouseSettings.activeDpi);
        enabled_cb->setChecked(mouseSettings.dpiProfiles[i].enabled);
        label->setText(QString::number(mouseSettings.dpiProfiles[i].getReadableDPI()));
    }

    ui->dpiSlider->setValue(mouseSettings.getActiveDpiProfile().dpiValue);
}


void MainWindow::on_dpi1Radio_clicked()
{
    mouseSettings.activeDpi = 0;
    syncStaticColorFromActiveDpi();
    updateDpiUI();
}


void MainWindow::on_dpi2Radio_clicked()
{
    mouseSettings.activeDpi = 1;
    syncStaticColorFromActiveDpi();
    updateDpiUI();
}


void MainWindow::on_dpi3Radio_clicked()
{
    mouseSettings.activeDpi = 2;
    syncStaticColorFromActiveDpi();
    updateDpiUI();
}


void MainWindow::on_dpi4Radio_clicked()
{
    mouseSettings.activeDpi = 3;
    syncStaticColorFromActiveDpi();
    updateDpiUI();
}


void MainWindow::on_dpiSlider_valueChanged(int value)
{
    mouseSettings.dpiProfiles[mouseSettings.activeDpi].dpiValue = value;
    updateDpiUI();
}


void MainWindow::on_fireRateSlider_valueChanged(int value)
{
    mouseSettings.fireRate = value;
    double fireRatePercentage = value / 255.0;
    if(fireRatePercentage < 0.5) {
        ui->fireRateLabel->setText(tr("Every %1ms").arg(QString::number(fireRatePercentage * 2000, 'f', 0)));
    } else {
        ui->fireRateLabel->setText(tr("Every %1s").arg(QString::number(fireRatePercentage * 2, 'f', 2)));
    }
}

void MainWindow::on_dpi1Enabled_stateChanged(int arg1)
{
    mouseSettings.dpiProfiles[0].enabled = arg1 == Qt::Checked;
}


void MainWindow::on_dpi2Enabled_stateChanged(int arg1)
{
    mouseSettings.dpiProfiles[1].enabled = arg1 == Qt::Checked;
}


void MainWindow::on_dpi3Enabled_stateChanged(int arg1)
{
    mouseSettings.dpiProfiles[2].enabled = arg1 == Qt::Checked;
}


void MainWindow::on_dpi4Enabled_stateChanged(int arg1)
{
    mouseSettings.dpiProfiles[3].enabled = arg1 == Qt::Checked;
}


void MainWindow::on_resetButton_clicked()
{
    MouseSettings freshMouseSettings = MouseSettings();
    initUIFields(freshMouseSettings);

    hid_device *dev = HIDHelper::openMouseInterface(this);
    HIDHelper::applyMouseSettings(dev, freshMouseSettings);
    hid_close(dev);

    freshMouseSettings.saveToFile();
    mouseSettings.loadFromFile();
}

void MainWindow::on_scrollRadio_clicked(bool checked)
{
    if(checked) {
        mouseSettings.scrollMode = 0x00;
    }
}


void MainWindow::on_volumeRadio_clicked(bool checked)
{
    if(checked) {
        mouseSettings.scrollMode = 0x01;
    }
}

