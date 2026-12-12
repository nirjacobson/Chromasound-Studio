#include "presetswidget.h"

#include <QFile>
#include <QPushButton>
#include <QXmlStreamReader>

#include "ui_presetswidget.h"
#include "commands/addchannelcommand.h"

PresetsWidget::PresetsWidget(QWidget* parent, Application* app)
    : QWidget(parent)
    , ui(new Ui::PresetsWidget)
    , _app(app)
{
    ui->setupUi(this);

    ui->presetsTreeWidget->hideColumn(1);
    loadPresets();

    OPLL::Type opllType = _app->project().opllType();
    QStringList opllInstruments = OPLL::patches(opllType);

    for (int i = 0; i < opllInstruments.count(); i++) {
        QTreeWidgetItem* child = new QTreeWidgetItem(ui->presetsTreeWidget->topLevelItem(0));
        child->setText(0, opllInstruments[i]);
        child->setText(1, QString("Melody/%1").arg(i));
        ui->presetsTreeWidget->topLevelItem(0)->addChild(child);
    }

    QTreeWidgetItem* last = ui->presetsTreeWidget->topLevelItem(ui->presetsTreeWidget->topLevelItemCount() - 1);
    last->setIcon(0, QIcon(":/icons/drum.svg"));
    for (int j = 0; j < last->childCount(); ++j) {
        QTreeWidgetItem* child = last->child(j);
        child->setIcon(0, QIcon(":/icons/drum.svg"));
    }

    connect(ui->sendPushButton, &QPushButton::clicked, this, &PresetsWidget::sendClicked);
}

PresetsWidget::~PresetsWidget()
{
    delete ui;
}

void PresetsWidget::loadPresets()
{
    QFile file(":/toplevel/presetswidget/presets.xml");
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Could not open" << file.fileName() << file.errorString();
        return;
    }

    QXmlStreamReader xml(&file);
    QTreeWidgetItem* parent = ui->presetsTreeWidget->invisibleRootItem();

    while (!xml.atEnd()) {
        xml.readNext();

        const bool folder = xml.name() == QLatin1String("folder");
        if (!folder && xml.name() != QLatin1String("preset")) {
            continue;
        }

        if (xml.isStartElement()) {
            const QXmlStreamAttributes attributes = xml.attributes();

            QTreeWidgetItem* item = new QTreeWidgetItem(parent);
            item->setText(0, attributes.value("name").toString());
            item->setText(1, attributes.value("accessor").toString());

            // Folders can't be selected (and therefore sent) unless marked otherwise
            if (folder && attributes.value("selectable") != QLatin1String("true")) {
                item->setFlags(item->flags() & ~Qt::ItemIsSelectable);
            }

            parent = item;
        } else if (xml.isEndElement()) {
            parent = parent->parent() ? parent->parent() : ui->presetsTreeWidget->invisibleRootItem();
        }
    }

    if (xml.hasError()) {
        qWarning() << "Error reading" << file.fileName() << xml.errorString();
    }
}

void PresetsWidget::sendClicked() {
#ifdef Q_OS_WIN
    QSettings settings(Chromasound_Studio::SettingsFile, QSettings::IniFormat);
#else
    QSettings settings(Chromasound_Studio::Organization, Chromasound_Studio::Application);
#endif
    QString supportPackPath = settings.value(Chromasound_Studio::SupportPackPathKey).toString();

    if (ui->presetsTreeWidget->selectedItems().isEmpty()) {
        return;
    }

    QTreeWidgetItem* selectedItem = ui->presetsTreeWidget->selectedItems().first();

    bool drum = !selectedItem->icon(0).isNull();
    QString instrument = selectedItem->text(0);
    QString accessor = selectedItem->text(1);

    QString container = accessor.left(accessor.indexOf(('/')));
    QString patch = accessor.mid(accessor.indexOf('/')+1);

    Channel* channel = nullptr;
    if (ui->newChannelRadioButton->isChecked()) {
        AddChannelCommand* acc = new AddChannelCommand(_app->window());
        _app->undoStack().push(acc);

        channel = &_app->project().getChannel(_app->project().channelCount()-1);
    } else if (ui->channelSpinBox->value() > _app->project().channelCount()) {
        channel = &_app->project().getChannel(_app->project().channelCount()-1);
    } else {
        channel = &_app->project().getChannel(ui->channelSpinBox->value()-1);
    }

    if (drum) {
        QStringList matchingFiles;
        QDirIterator it(supportPackPath,
                        {"drums.rom"},
                        QDir::Files | QDir::NoDotAndDotDot,
                        QDirIterator::Subdirectories);

        if (!it.hasNext()) {
            return;
        }

        matchingFiles.clear();
        QDirIterator it2(supportPackPath,
                        {"drums.lay"},
                        QDir::Files | QDir::NoDotAndDotDot,
                        QDirIterator::Subdirectories);

        if (!it2.hasNext()) {
            return;
        }

        PCMChannelSettings* newSettings = BSON::decodePCMLayout(it2.next());
        _app->undoStack().push(new SetProjectPCMFileCommand(_app->window(), _app->project(), it.next()));
        _app->undoStack().push(new SetChannelTypeCommand(_app->window(), *channel, Channel::Type::PCM));
        _app->undoStack().push(new SetPCMChannelSettingsCommand(_app->window(), dynamic_cast<PCMChannelSettings&>(channel->settings()), *newSettings));
        _app->undoStack().push(new SetChannelNameCommand(_app->window(), *channel, instrument));
    } else if (container == "Melody") {
        MelodyChannelSettings newSettings;
        newSettings.setPatch(patch.toInt());

        _app->undoStack().push(new SetChannelTypeCommand(_app->window(), *channel, Channel::Type::MELODY));
        _app->undoStack().push(new EditMelodyChannelSettingsCommand(_app->window(), dynamic_cast<MelodyChannelSettings&>(channel->settings()), newSettings));
        _app->undoStack().push(new SetChannelNameCommand(_app->window(), *channel, instrument));
    } else if (container.endsWith(".opm")) {
        QStringList matchingFiles;
        QDirIterator it(supportPackPath,
                        {container},
                        QDir::Files | QDir::NoDotAndDotDot,
                        QDirIterator::Subdirectories);

        if (!it.hasNext()) {
            return;
        }

        auto patches = OPM::parseOPM(it.next());

        _app->undoStack().push(new SetFMChannelCommand(_app->window(), *channel, patches[patch.toStdString()], instrument));
    }
}
