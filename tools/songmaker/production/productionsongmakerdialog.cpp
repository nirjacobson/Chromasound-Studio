#include "productionsongmakerdialog.h"
#include "ui_productionsongmakerdialog.h"
#include "mainwindow.h"

#include <QFile>
#include <QXmlStreamReader>

ProductionSongMakerDialog::ProductionSongMakerDialog(QWidget *parent)
    : QMainWindow(parent)
    , _mainWindow(qobject_cast<MainWindow*>(parent))
    , ui(new Ui::ProductionSongMakerDialog)
    , _claudeMovie(nullptr)
    , _claudeTextAnimator(nullptr)
{
    ui->setupUi(this);

    setAcceptDrops(true);

    _claudeMovie = new QMovie(":/icons/claude-working.webp");
    _claudeMovie->jumpToFrame(0);
    QSize origSize = _claudeMovie->frameRect().size();
    if (!origSize.isValid() || origSize.isEmpty()) {
        origSize = _claudeMovie->currentPixmap().size();
    }
    int targetHeight = ui->progressIconLabel->height();
    if (origSize.height() > 0) {
        QSize targetSize = origSize.scaled(QWIDGETSIZE_MAX, targetHeight, Qt::KeepAspectRatio);
        _claudeMovie->setScaledSize(targetSize);
    }

    ui->progressIconLabel->setMovie(_claudeMovie);
    _claudeTextAnimator = new ProgressWordAnimator(ui->progressTextLabel);

    ui->progressIconLabel->hide();
    ui->progressTextLabel->hide();

    QDirListing octavesDirList(":/unison/progressions/");

    for (const auto &entry : octavesDirList) {
        QString name = entry.fileName().mid(5);
        ui->octavesComboBox->addItem(name);
    }

    ui->upPushButton->setIcon(ui->upPushButton->style()->standardIcon(QStyle::SP_ArrowUp));
    ui->downPushButton->setIcon(ui->downPushButton->style()->standardIcon(QStyle::SP_ArrowDown));
    ui->addPresetPushButton->setIcon(ui->addPresetPushButton->style()->standardIcon(QStyle::SP_ArrowLeft));

    ui->instrumentsTreeWidget->hideColumn(1);
    ui->presetsTreeWidget->hideColumn(1);

#ifdef Q_OS_WIN
    QSettings settings(Chromasound_Studio::SettingsFile, QSettings::IniFormat);
#else
    QSettings settings(Chromasound_Studio::Organization, Chromasound_Studio::Application);
#endif
    QString supportPackPath = settings.value(Chromasound_Studio::SupportPackPathKey).toString();

    if (supportPackPath.isEmpty()) {
        QBoxLayout* parentLayout = qobject_cast<QBoxLayout*>(ui->horizontalLayout_3->parent());
        int index = parentLayout->indexOf(ui->horizontalLayout_3);

        ui->horizontalLayout_3->removeItem(ui->gridLayout_5);
        parentLayout->removeItem(ui->horizontalLayout_3);
        parentLayout->insertLayout(index, ui->gridLayout_5);

        ui->presetsTreeWidget->hide();
        ui->addPresetPushButton->hide();
        delete ui->horizontalLayout_3;
    } else {
        loadPresets();

        OPLL::Type opllType = _mainWindow->app()->project().opllType();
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
            QTreeWidgetItem *child = last->child(j);
            child->setIcon(0, QIcon(":/icons/drum.svg"));
        }
    }

    connect(&_claudeTextTimer, &QTimer::timeout, this, [this]() {
        _claudeTextAnimator->update();
    });

    refresh();

    connect(this, &ProductionSongMakerDialog::finished, this, &ProductionSongMakerDialog::didFinish);

    connect(ui->instrumentsTreeWidget, &QTreeWidget::itemDoubleClicked, this, &ProductionSongMakerDialog::instrumentDoubleClicked);
    connect(ui->instrumentsTreeWidget->selectionModel(), &QItemSelectionModel::selectionChanged, this, &ProductionSongMakerDialog::instrumentSelectionChanged);
    connect(ui->presetsTreeWidget->selectionModel(), &QItemSelectionModel::selectionChanged, this, &ProductionSongMakerDialog::presetSelectionChanged);
    connect(ui->drumPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::drumClicked);
    connect(ui->upPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::upClicked);
    connect(ui->downPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::downClicked);
    connect(ui->addPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::addClicked);
    connect(ui->addPresetPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::addPresetClicked);
    connect(ui->removePushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::removeClicked);
    connect(ui->okPushButton, &QPushButton::clicked, this, &ProductionSongMakerDialog::okClicked);
    connect(ui->menuFile, &QMenu::aboutToShow, this, &ProductionSongMakerDialog::fileMenuAboutToShow);
    connect(ui->actionOpen, &QAction::triggered, this, &ProductionSongMakerDialog::openEnsembleClicked);
    connect(ui->actionSave, &QAction::triggered, this, &ProductionSongMakerDialog::saveEnsembleClicked);
    connect(ui->actionClose, &QAction::triggered, this, &QMainWindow::close);
    ui->menubar->setNativeMenuBar(false);
}

ProductionSongMakerDialog::~ProductionSongMakerDialog()
{
    delete _claudeTextAnimator;
    delete _claudeMovie;
    delete ui;
}

void ProductionSongMakerDialog::loadPresets()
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

void ProductionSongMakerDialog::refresh() {
#ifdef Q_OS_WIN
    QSettings settings(Chromasound_Studio::SettingsFile, QSettings::IniFormat);
#else
    QSettings settings(Chromasound_Studio::Organization, Chromasound_Studio::Application);
#endif
    QString apiKey = settings.value(Chromasound_Studio::ClaudeAPIKeyKey).toString();

    ui->stackedWidget->setCurrentIndex(!apiKey.isEmpty());
}

void ProductionSongMakerDialog::dragEnterEvent(QDragEnterEvent *event) {
    if (event->mimeData()->hasFormat("text/uri-list")) {
        event->acceptProposedAction();
    }
}

void ProductionSongMakerDialog::dropEvent(QDropEvent *event) {
    QByteArray data = event->mimeData()->data("text/uri-list");
    QString pathsString(data);
    QStringList paths = pathsString.split("\r\n");
    paths.removeDuplicates();
    paths.removeAll("");

    for (QString& str : paths) {
        str = str.mid(QString("file://").length());
        str = str.replace("%20", " ");
#ifdef WIN32
        str = str.startsWith('/') ? str.mid(1) : str.insert(1, ':');
#endif
    }

    QFile file(paths.first());
    QFileInfo fileInfo(file);

    if (fileInfo.suffix() == "ens") {
        load(paths.first());
    }
}

void ProductionSongMakerDialog::closeEvent(QCloseEvent *event) {
    MdiSubWindow* subwindow = dynamic_cast<MdiSubWindow*>(parent());
    subwindow->close();
}

void ProductionSongMakerDialog::load(const QString& path) {
    QFile ensFile(path);

    if (!ensFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw std::runtime_error("Could not open file for reading.");
    }

    QTextStream in(&ensFile);
    QString ensemble = in.readAll();
    QStringList instruments = ensemble.replace("\r", "").split("\n\n");
    for (const QString& instrument : instruments) {
        QStringList instrumentParts = instrument.split("\n");
        bool drum = instrumentParts[0] == "Drum";
        QString name = instrumentParts[drum ? 1 : 0];
        QString accessor = instrumentParts.length() > (drum ? 2 : 1) ? instrumentParts[drum ? 2 : 1] : "";

        QTreeWidgetItem* item = new QTreeWidgetItem(ui->instrumentsTreeWidget);
        if (drum) {
            item->setIcon(0, QIcon(":/icons/drum.svg"));
        }
        item->setText(0, name);
        item->setText(1, accessor);

        ui->instrumentsTreeWidget->addTopLevelItem(item);
    }
}

void ProductionSongMakerDialog::instrumentDoubleClicked(QTreeWidgetItem *item, int column)
{
    ui->instrumentsTreeWidget->editItem(item, column);
}

void ProductionSongMakerDialog::drumClicked() {
    if (!ui->instrumentsTreeWidget->selectedItems().isEmpty()) {
        if (ui->instrumentsTreeWidget->selectedItems().at(0)->icon(0).isNull()) {
            for (auto& item : ui->instrumentsTreeWidget->selectedItems()) {
                item->setIcon(0, QIcon(":/icons/drum.svg"));
            }
        } else {
            for (auto& item : ui->instrumentsTreeWidget->selectedItems()) {
                item->setIcon(0, QIcon());
            }
        }
    }
}

void ProductionSongMakerDialog::upClicked()
{
    if (ui->instrumentsTreeWidget->topLevelItemCount() > 1) {
        int currentRow = ui->instrumentsTreeWidget->currentIndex().row();
        if (currentRow > 0) {
            QTreeWidgetItem* item = ui->instrumentsTreeWidget->takeTopLevelItem(currentRow);
            ui->instrumentsTreeWidget->insertTopLevelItem(currentRow - 1, item);
            QModelIndex index = ui->instrumentsTreeWidget->currentIndex();
            index = index.model()->index(currentRow - 1, index.column(), index.parent());
            ui->instrumentsTreeWidget->setCurrentIndex(index);
        }
    }
}

void ProductionSongMakerDialog::downClicked()
{
    if (ui->instrumentsTreeWidget->topLevelItemCount() > 1) {
        int currentRow = ui->instrumentsTreeWidget->currentIndex().row();
        if (currentRow >= 0 && currentRow < ui->instrumentsTreeWidget->topLevelItemCount() - 1) {
            QTreeWidgetItem* item = ui->instrumentsTreeWidget->takeTopLevelItem(currentRow);
            ui->instrumentsTreeWidget->insertTopLevelItem(currentRow + 1, item);
            QModelIndex index = ui->instrumentsTreeWidget->currentIndex();
            index = index.model()->index(currentRow + 1, index.column(), index.parent());
            ui->instrumentsTreeWidget->setCurrentIndex(index);
        }
    }
}

void ProductionSongMakerDialog::addClicked()
{
    QTreeWidgetItem* newItem = new QTreeWidgetItem(ui->instrumentsTreeWidget);
    newItem->setText(0, "[Instrument name]");
    newItem->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEditable | Qt::ItemIsDragEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
    ui->instrumentsTreeWidget->insertTopLevelItem(ui->instrumentsTreeWidget->topLevelItemCount(), newItem);
}

void ProductionSongMakerDialog::addPresetClicked() {
    for (auto& item : ui->presetsTreeWidget->selectedItems()) {
        QStringList values;
        for (int col = 0; col < item->columnCount(); ++col) {
            values.append(item->text(col));
        }

        QTreeWidgetItem* newItem = new QTreeWidgetItem(ui->instrumentsTreeWidget, values, item->type());
        newItem->setIcon(0, item->icon(0));
        newItem->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEditable | Qt::ItemIsDragEnabled | Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
        ui->instrumentsTreeWidget->addTopLevelItem(newItem);
    }
}

void ProductionSongMakerDialog::instrumentSelectionChanged(const QItemSelection &selected,
    const QItemSelection &deselected) {
    ui->drumPushButton->setDisabled(ui->instrumentsTreeWidget->selectedItems().empty());
}

void ProductionSongMakerDialog::presetSelectionChanged(const QItemSelection &selected, const QItemSelection &deselected) {
    ui->addPresetPushButton->setDisabled(ui->presetsTreeWidget->selectedItems().empty());
}

void ProductionSongMakerDialog::removeClicked()
{
    if (ui->instrumentsTreeWidget->selectedItems().size() == 1) {
        int currentRow = ui->instrumentsTreeWidget->currentIndex().row();
        ui->instrumentsTreeWidget->takeTopLevelItem(currentRow);
    }
}

void ProductionSongMakerDialog::okClicked() {
#ifdef Q_OS_WIN
    QSettings settings(Chromasound_Studio::SettingsFile, QSettings::IniFormat);
#else
    QSettings settings(Chromasound_Studio::Organization, Chromasound_Studio::Application);
#endif
    QString apiKey = settings.value(Chromasound_Studio::ClaudeAPIKeyKey).toString();

    ui->styleComboBox->setDisabled(true);
    ui->genreComboBox->setDisabled(true);
    ui->octavesComboBox->setDisabled(true);
    ui->barsSpinBox->setDisabled(true);
    ui->tempoSpinBox->setDisabled(true);
    ui->instrumentsTreeWidget->setDisabled(true);
    ui->upPushButton->setDisabled(true);
    ui->downPushButton->setDisabled(true);
    ui->addPushButton->setDisabled(true);
    ui->removePushButton->setDisabled(true);
    ui->okPushButton->setDisabled(true);

    _claudeTextAnimator->reset();
    ui->progressIconLabel->show();
    ui->progressTextLabel->show();
    _claudeMovie->start();
    _claudeTextTimer.start(1000/60);

    generate_file(apiKey);
}

void ProductionSongMakerDialog::fileMenuAboutToShow() {
    ui->actionOpen->setVisible(ui->stackedWidget->currentIndex() > 0);
    ui->actionSave->setVisible(ui->stackedWidget->currentIndex() > 0);
    for (QAction *action : ui->menuFile->actions()) {
        if (action->isSeparator()) {
            action->setVisible(ui->stackedWidget->currentIndex() > 0);
            break;
        }
    }
}

void ProductionSongMakerDialog::openEnsembleClicked() {
    QString path = QFileDialog::getOpenFileName(this, tr("Open file"), "", "Ensemble files (*.ens)", nullptr, QFileDialog::DontUseNativeDialog);

    if (!path.isNull()) {
        load(path);
    }
}

void ProductionSongMakerDialog::saveEnsembleClicked() {
    QString path = QFileDialog::getSaveFileName(this, tr("Save ensemble"), QString("%1%2.ens").arg(ui->styleComboBox->currentText()).arg(ui->genreComboBox->currentText()), "Ensembles (*.ens)", nullptr, QFileDialog::DontUseNativeDialog);

    if (!path.isNull()) {
        QStringList drum;
        QStringList instruments;
        QStringList accessors;
        for (int i = 0; i < ui->instrumentsTreeWidget->topLevelItemCount(); ++i) {
            if (QTreeWidgetItem *item = ui->instrumentsTreeWidget->topLevelItem(i)) {
                drum.append(!item->icon(0).isNull() ? "Drum" : "");
                instruments.append(item->text(0));
                accessors.append(item->text(1));
            }
        }

        QFile ensFile(path);
        if (!ensFile.open(QIODevice::WriteOnly | QIODevice::Text)) {
            throw std::runtime_error("Could not open file for writing.");
        }
        QTextStream out(&ensFile);

        for (int i = 0; i < instruments.size(); i++) {
            if (!drum.at(i).isEmpty()) {
                out << drum.at(i) << Qt::endl;
            }
            out << instruments.at(i) << Qt::endl;
            out << accessors.at(i) << Qt::endl;
            if (i < instruments.size() - 1) {
                out << Qt::endl;
            }
        }

        ensFile.close();
    }
}

void ProductionSongMakerDialog::didFinish(bool success) {
    if (success) {
        QString filePath = QDir::temp().absoluteFilePath(QString("%1%2_%3bpm.mid")
                .arg(ui->styleComboBox->currentText())
                .arg(ui->genreComboBox->currentText())
                .arg(QString::number(ui->tempoSpinBox->value()))
                .replace("/", ""));

        LoadMultiTrackMIDICommand* loadCommand = new LoadMultiTrackMIDICommand(_mainWindow, filePath);
        _mainWindow->app()->undoStack().push(loadCommand);

#ifdef Q_OS_WIN
        QSettings settings(Chromasound_Studio::SettingsFile, QSettings::IniFormat);
#else
        QSettings settings(Chromasound_Studio::Organization, Chromasound_Studio::Application);
#endif
        QString supportPackPath = settings.value(Chromasound_Studio::SupportPackPathKey).toString();

        if (supportPackPath.isEmpty()) {
            return;
        }

        bool loadedPCMROM = false;

        for (int i = 0; i < ui->instrumentsTreeWidget->topLevelItemCount(); i++) {
            QTreeWidgetItem* item = ui->instrumentsTreeWidget->topLevelItem(i);
            QString accessor = item->text(1);
            if (item->icon(0).isNull() && accessor.isEmpty()) {
                continue;
            }

            QString container = accessor.left(accessor.indexOf(('/')));
            QString patch = accessor.mid(accessor.indexOf('/')+1);

            Channel& channel = _mainWindow->app()->project().getChannel(i);

            if (!item->icon(0).isNull()) {
                if (!loadedPCMROM) {
                    QStringList matchingFiles;
                    QDirIterator it(supportPackPath,
                                    {"drums.rom"},
                                    QDir::Files | QDir::NoDotAndDotDot,
                                    QDirIterator::Subdirectories);

                    if (!it.hasNext()) {
                        continue;
                    }

                    _mainWindow->app()->undoStack().push(new SetProjectPCMFileCommand(_mainWindow, _mainWindow->app()->project(), it.next()));

                    loadedPCMROM = true;
                }

                QStringList matchingFiles;
                QDirIterator it(supportPackPath,
                                {"drums.lay"},
                                QDir::Files | QDir::NoDotAndDotDot,
                                QDirIterator::Subdirectories);

                if (!it.hasNext()) {
                    continue;
                }

                PCMChannelSettings* newSettings = BSON::decodePCMLayout(it.next());
                _mainWindow->app()->undoStack().push(new SetChannelTypeCommand(_mainWindow, channel, Channel::Type::PCM));
                _mainWindow->app()->undoStack().push(new SetPCMChannelSettingsCommand(_mainWindow, dynamic_cast<PCMChannelSettings&>(channel.settings()), *newSettings));
                delete newSettings;
            } else if (container == "Melody") {
                MelodyChannelSettings newSettings;
                newSettings.setPatch(patch.toInt());

                _mainWindow->app()->undoStack().push(new SetChannelTypeCommand(_mainWindow, channel, Channel::Type::MELODY));
                _mainWindow->app()->undoStack().push(new EditMelodyChannelSettingsCommand(_mainWindow, dynamic_cast<MelodyChannelSettings&>(channel.settings()), newSettings));
            } else if (container.endsWith(".opm")) {
                QStringList matchingFiles;
                QDirIterator it(supportPackPath,
                                {container},
                                QDir::Files | QDir::NoDotAndDotDot,
                                QDirIterator::Subdirectories);

                if (!it.hasNext()) {
                    continue;
                }

                auto patches = OPM::parseOPM(it.next());

                _mainWindow->app()->undoStack().push(new SetFMChannelCommand(_mainWindow, channel, patches[patch.toStdString()], channel.name()));
            }
        }

        _mainWindow->setStatusMessage("Enjoy!");
    }

    _claudeTextTimer.stop();
    _claudeMovie->stop();

    ui->progressTextLabel->hide();
    ui->progressIconLabel->hide();

    ui->styleComboBox->setEnabled(true);
    ui->genreComboBox->setEnabled(true);
    ui->octavesComboBox->setEnabled(true);
    ui->barsSpinBox->setEnabled(true);
    ui->tempoSpinBox->setEnabled(true);
    ui->instrumentsTreeWidget->setEnabled(true);
    ui->upPushButton->setEnabled(true);
    ui->downPushButton->setEnabled(true);
    ui->addPushButton->setEnabled(true);
    ui->removePushButton->setEnabled(true);
    ui->okPushButton->setEnabled(true);
}

QString ProductionSongMakerDialog::extract_file_id(const QJsonDocument &message) {
    const QJsonArray& contentArray = message["content"].toArray();

    for (const auto& block : contentArray) {
        if (block.toObject()["type"].toString() == "bash_code_execution_tool_result") {
            const QJsonObject& innerContent = block.toObject()["content"].toObject();
            if (innerContent["type"].toString() == "bash_code_execution_result" &&
                innerContent["content"].isArray()) {
                for (const auto& outputItem : innerContent["content"].toArray()) {
                    if (outputItem.toObject().contains("file_id")) {
                        return outputItem.toObject()["file_id"].toString();
                    }
                }
            }
        }
    }

    return "";
}

void ProductionSongMakerDialog::generate_file(const QString &apiKey) {
    QFile promptFile(":/prompts/makesong.txt");

    if (!promptFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        throw std::runtime_error("Could not open file for reading.");
    }

    QTextStream in(&promptFile);
    QString prompt = in.readAll();

    QStringList instruments;
    QStringList percussion;
    for (int i = 0; i < ui->instrumentsTreeWidget->topLevelItemCount(); ++i) {
        if (QTreeWidgetItem *item = ui->instrumentsTreeWidget->topLevelItem(i)) {
            instruments.append(item->text(0));
            if (!item->icon(0).isNull()) {
                percussion.append(item->text(0));
            }
        }
    }

    prompt = prompt.replace("$STYLE", ui->styleComboBox->currentText())
        .replace("$GENRE", ui->genreComboBox->currentText())
        .replace("$OCTAVES", ui->octavesComboBox->currentText())
        .replace("$INSTRUMENTS", instruments.join(", "))
        .replace("$PERCUSSION", percussion.join(", "))
        .replace("$BARS", QString::number(ui->barsSpinBox->value()))
        .replace("$TEMPO", QString::number(ui->tempoSpinBox->value()))
        .replace("$SHOULD_ENDING", ui->loopCheckBox->isChecked() ? "should not" : "should")
        .replace("$CAN_LOOP", ui->loopCheckBox->isChecked() ? "can" : "cannot")
        .replace("\n", " ");

    auto* manager = new QNetworkAccessManager();

    QUrl url("https://api.anthropic.com/v1/messages");
    QNetworkRequest request(url);
    request.setRawHeader("x-api-key", apiKey.toStdString().c_str());
    request.setRawHeader("anthropic-version", "2026-10-21");
    request.setRawHeader("content-type", "application/json");

    QJsonObject json;
    json["model"] = "claude-opus-5-5";
    json["max_tokens"] = 65536;

    QJsonObject outputConfig;
    outputConfig["effort"] = "high";
    json["output_config"] = outputConfig;

    QJsonObject userMessage;
    userMessage["role"] = "user";
    userMessage["content"] = prompt.toStdString().c_str();

    QJsonArray messages;
    messages.append(userMessage);
    json["messages"] = messages;

    QJsonObject codeExecTool;
    codeExecTool["type"] = "code_execution_20260521";
    codeExecTool["name"] = "code_execution";

    QJsonArray tools;
    tools.append(codeExecTool);
    json["tools"] = tools;

    QByteArray payload = QJsonDocument(json).toJson(QJsonDocument::Compact);

    QNetworkReply* reply = manager->post(request, payload);

    QObject::connect(reply, &QNetworkReply::finished,[this, reply, manager, apiKey] {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray responseData = reply->readAll();
            QJsonDocument responseDoc = QJsonDocument::fromJson(responseData);
            QString fileId = extract_file_id(responseDoc);

            download_file(apiKey, fileId);
        } else {
            QMessageBox::critical(this, tr("Error"),
                tr("An error occurred while asking Claude to generate the song."));
            emit finished(false);
        }


        reply->deleteLater();
        manager->deleteLater();
    });
}

void ProductionSongMakerDialog::download_file(const QString &apiKey, const QString &fileId) {
    if (fileId.isEmpty()) {
        QMessageBox::critical(this, tr("Error"),
            tr("For some reason, Claude did not generate the song. Please try again."));
        emit finished(false);
        return;
    }

    auto* manager = new QNetworkAccessManager();

    QUrl url("https://api.anthropic.com/v1/files/" + fileId + "/content");
    QNetworkRequest request(url);
    request.setRawHeader("x-api-key", apiKey.toStdString().c_str());
    request.setRawHeader("anthropic-version", "2026-10-21");
    request.setRawHeader("Accept", "application/octet-stream");

    QString filePath = QDir::temp().absoluteFilePath(QString("%1%2_%3bpm.mid")
            .arg(ui->styleComboBox->currentText())
            .arg(ui->genreComboBox->currentText())
            .arg(QString::number(ui->tempoSpinBox->value()))
            .replace("/", ""));

    QFile* file = new QFile(filePath);
    if (!file->open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, tr("Error"),
            tr("An error occurred while trying to create the song file locally."));
        emit finished(false);
        return;
    }

    QNetworkReply* reply = manager->get(request);

    QObject::connect(reply, &QNetworkReply::readyRead, [reply, file]() {
        if (file->isOpen()) {
            file->write(reply->readAll());
        }
    });

    QObject::connect(reply, &QNetworkReply::finished, [this, reply, file]() {
        if (reply->error() == QNetworkReply::NoError) {
            file->flush();
            file->close();
        } else {
            QMessageBox::critical(this, tr("Error"),
                tr("An error occurred while trying to download the song from Claude."));
            file->close();
            file->remove();
        }

        emit finished(reply->error() == QNetworkReply::NoError);

        file->deleteLater();
        reply->deleteLater();
    });

}
