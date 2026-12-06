//
// Created by nir on 12/5/26.
//

#ifndef LOADTEMPLATECOMMAND_H
#define LOADTEMPLATECOMMAND_H

#include <QUndoCommand>

#include "formats/bson.h"
#include "project/project.h"

class MainWindow;

class LoadTemplateCommand : public QUndoCommand {
public:
    LoadTemplateCommand(MainWindow* window, Project& project, const QString& templatePath);

    void undo() override;
    void redo() override;

private:
    MainWindow* _mainWindow;

    Project& _project;
    Project _projectBefore;
    QString _templatePath;

};


#endif //LOADTEMPLATECOMMAND_H
