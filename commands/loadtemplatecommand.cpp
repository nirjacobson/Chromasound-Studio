//
// Created by nir on 12/5/26.
//

#include "loadtemplatecommand.h"
#include "mainwindow.h"

LoadTemplateCommand::LoadTemplateCommand(MainWindow* window, Project& project, const QString& templatePath)
    : _mainWindow(window)
    , _project(project)
    , _projectBefore(project)
    , _templatePath(templatePath)
{

}

void LoadTemplateCommand::undo() {
    _mainWindow->preLoad();
    _project = _projectBefore;
    _mainWindow->postLoad("Project restored.");
}

void LoadTemplateCommand::redo() {
    _mainWindow->preLoad();

    QFile file(_templatePath);
    file.open(QIODevice::ReadOnly);

    QByteArray bytes(file.readAll());

    QFile tempFile(QDir::temp().absoluteFilePath("file.tmp"));
    tempFile.open(QIODevice::WriteOnly);
    tempFile.write(bytes);
    tempFile.flush();
    tempFile.close();

    _project = BSON::decode(QDir::temp().absoluteFilePath("file.tmp"));
    _mainWindow->postLoad("Template loaded.");

    tempFile.remove();
}
