#include "claudesettingswidget.h"
#include "ui_claudesettingswidget.h"

ClaudeSettingsWidget::ClaudeSettingsWidget(QWidget* parent)
    : QWidget(parent)
    , ui(new Ui::ClaudeSettingsWidget)
{
    ui->setupUi(this);

#ifdef Q_OS_WIN
    QSettings settings(Chromasound_Studio::SettingsFile, QSettings::IniFormat);
#else
    QSettings settings(Chromasound_Studio::Organization, Chromasound_Studio::Application);
#endif
    QString apiKey = settings.value(Chromasound_Studio::ClaudeAPIKeyKey).toString();

    ui->apiKeyTextEdit->setPlainText(apiKey);
}

QString ClaudeSettingsWidget::apiKey() const {
    return ui->apiKeyTextEdit->toPlainText();
}

ClaudeSettingsWidget::~ClaudeSettingsWidget()
{
    delete ui;
}
