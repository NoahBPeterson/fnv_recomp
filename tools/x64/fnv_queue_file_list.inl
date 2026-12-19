// PC 0x00446500. Consume nodes as we go. The caller owns the empty head.
#include <string>
void ModelLoader::QueueFileList(BSSimpleList<const char*>* current, IO_TASK_PRIORITY priority,
                                QueuedFile* parent, const char* base)
{
    while (current)
    {
        if (const char* name = current->GetItem())
        {
            if (base)
                EnqueueFile((std::string(base) + name).c_str(), priority, parent);
            else
                EnqueueFile(name, priority, parent);
            delete[] name;
            current->RemoveHead();
        }
        else
            current = current->GetNext();
    }
}
