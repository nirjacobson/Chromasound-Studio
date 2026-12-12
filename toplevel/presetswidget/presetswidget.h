#ifndef PRESETSWIDGET_H
#define PRESETSWIDGET_H

#include <QWidget>
#include <QTreeWidgetItem>
#include <QDirIterator>

#include "application.h"
#include "formats/bson.h"
#include "formats/opm.h"
#include "commands/setprojectpcmfilecommand.h"
#include "commands/setchanneltypecommand.h"
#include "commands/setpcmchannelsettingscommand.h"
#include "commands/editmelodychannelsettingscommand.h"
#include "commands/composite/setfmchannelcommand.h"

namespace Ui {
class PresetsWidget;
}

class PresetsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit PresetsWidget(QWidget *parent = nullptr, Application* app = nullptr);
    ~PresetsWidget();

private:
    Ui::PresetsWidget *ui;
    Application* _app;

    void loadPresets();

private slots:
    void sendClicked();
};

#endif // PRESETSWIDGET_H
