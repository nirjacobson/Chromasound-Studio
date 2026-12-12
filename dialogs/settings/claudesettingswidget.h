#ifndef CLAUDESETTINGSWIDGET_H
#define CLAUDESETTINGSWIDGET_H

#include <QWidget>
#include <QSettings>

#include "Chromasound_Studio.h"

namespace Ui {
class ClaudeSettingsWidget;
}

class ClaudeSettingsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ClaudeSettingsWidget(QWidget* parent = nullptr);
    ~ClaudeSettingsWidget();

    QString apiKey() const;

private:
    Ui::ClaudeSettingsWidget* ui;
};

#endif // CLAUDESETTINGSWIDGET_H
