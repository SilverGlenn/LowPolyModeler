#include "history.hpp"

void History::init(SnapshotFunc snapshot, RestoreFunc restore) {
    m_snapshot = snapshot;
    m_restore = restore;
}

void History::saveState() {
    if (!m_snapshot) return;
    std::string snap = m_snapshot();
    m_undoStack.push_back(snap);
    if (m_undoStack.size() > MAX_STEPS) {
        m_undoStack.erase(m_undoStack.begin());
    }
    m_redoStack.clear();
}

void History::undo() {
    if (m_undoStack.empty() || !m_restore || !m_snapshot) return;

    // Save current state to redo stack
    m_redoStack.push_back(m_snapshot());

    std::string snap = m_undoStack.back();
    m_undoStack.pop_back();
    m_restore(snap);
}

void History::redo() {
    if (m_redoStack.empty() || !m_restore || !m_snapshot) return;

    m_undoStack.push_back(m_snapshot());

    std::string snap = m_redoStack.back();
    m_redoStack.pop_back();
    m_restore(snap);
}

bool History::canUndo() const { return !m_undoStack.empty(); }
bool History::canRedo() const { return !m_redoStack.empty(); }

void History::clear() {
    m_undoStack.clear();
    m_redoStack.clear();
}
