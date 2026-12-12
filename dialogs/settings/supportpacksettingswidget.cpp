#include "supportpacksettingswidget.h"

#include <QPushButton>

#include "ui_supportpacksettingswidget.h"

SupportPackSettingsWidget::SupportPackSettingsWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::SupportPackSettingsWidget)
{
    ui->setupUi(this);

#ifdef Q_OS_WIN
    QSettings settings(Chromasound_Studio::SettingsFile, QSettings::IniFormat);
#else
    QSettings settings(Chromasound_Studio::Organization, Chromasound_Studio::Application);
#endif
    QString path = settings.value(Chromasound_Studio::SupportPackPathKey).toString();

    ui->pathLineEdit->setText(path);

    connect(ui->browsePushButton, &QPushButton::clicked, this, &SupportPackSettingsWidget::browseClicked);
}

SupportPackSettingsWidget::~SupportPackSettingsWidget()
{
    delete ui;
}

QString SupportPackSettingsWidget::path() const {
    return ui->pathLineEdit->text();
}

void SupportPackSettingsWidget::browseClicked() {
    QString path = QFileDialog::getExistingDirectory(
        this,
        tr("Select Directory"),
        QDir::homePath(),
        QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks | QFileDialog::DontUseNativeDialog
    );

    if (!path.isEmpty()) {
        ui->pathLineEdit->setText(path);
    }
}
