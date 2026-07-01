#pragma once

#include <string>
#include <vector>
#include <functional>

class History {
public:
    static constexpr size_t MAX_STEPS = 50;

    using SnapshotFunc = std::function<std::string()>;
    using RestoreFunc = std::function<void(const std::string&)>;

    void init(SnapshotFunc snapshot, RestoreFunc restore);

    void saveState();
    void undo();
    void redo();
    bool canUndo() const;
    bool canRedo() const;
    void clear();

private:
    std::vector<std::string> m_undoStack;
    std::vector<std::string> m_redoStack;
    SnapshotFunc m_snapshot;
    RestoreFunc m_restore;
};
