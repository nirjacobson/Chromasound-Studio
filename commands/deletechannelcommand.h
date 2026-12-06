#ifndef DELETECHANNELCOMMAND_H
#define DELETECHANNELCOMMAND_H

#include <QUndoCommand>

#include "project/channel/channel.h"

class MainWindow;

class DeleteChannelCommand : public QUndoCommand
{
    public:
        DeleteChannelCommand(MainWindow* window, const int index);

        // QUndoCommand interface
        void undo();
        void redo();

    private:
        MainWindow* _mainWindow;
        int _index;

        Channel _deletedChannel;
};

#endif // DELETECHANNELCOMMAND_H
