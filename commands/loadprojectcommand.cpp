//
// Created by nir on 12/5/26.
//

#include "loadprojectcommand.h"
#include "mainwindow.h"

LoadProjectCommand::LoadProjectCommand(MainWindow *window, Project &project, const QString& projectPath)
    : _mainWindow(window)
    , _project(project)
    , _projectBefore(project)
    , _projectPath(projectPath)
{

}

void LoadProjectCommand::undo() {
    _mainWindow->preLoad();
    _project = _projectBefore;
    _mainWindow->postLoad("Project restored.");
}

void LoadProjectCommand::redo() {
    _mainWindow->preLoad();
    _project = BSON::decode(_projectPath);
    _mainWindow->postLoad(QString("Opened %1.").arg(QFileInfo(_projectPath).fileName()));
}
