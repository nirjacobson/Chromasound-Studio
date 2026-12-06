//
// Created by nir on 12/5/26.
//

#ifndef LOADPROJECTCOMMAND_H
#define LOADPROJECTCOMMAND_H

#include <QUndoCommand>

#include "formats/bson.h"
#include "project/project.h"

class MainWindow;

class LoadProjectCommand : public QUndoCommand {
public:
    LoadProjectCommand(MainWindow* window, Project& project, const QString& projectPath);

    void undo() override;
    void redo() override;

private:
    MainWindow* _mainWindow;

    Project& _project;
    Project _projectBefore;
    QString _projectPath;

};


#endif //LOADPROJECTCOMMAND_H
