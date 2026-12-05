#ifndef ODLGRANGES_H
#define ODLGRANGES_H

#include <optional>
#include <string>
#include <vector>

#include <gtkmm.h>

#include "OTypes.h"

class ODlgRanges : public Gtk::Dialog {
public:
    explicit ODlgRanges(Gtk::Window& parent);

    void Update(const range_dialog_update& update);
    void StartRename();
    void DeleteSelectedRange();
    void CloseDialog();

    sigc::signal<void, int, int>& signal_range_selected() {
        return m_rangeSelectedSignal;
    }

    sigc::signal<void, int, int, std::string>& signal_range_renamed() {
        return m_rangeRenamedSignal;
    }

    sigc::signal<void, int, int>& signal_range_deleted() {
        return m_rangeDeletedSignal;
    }

    sigc::signal<void>& signal_sort_requested() {
        return m_sortRequestedSignal;
    }

protected:
    bool on_key_press_event(GdkEventKey* key_event) override;

private:
    struct RangeRow {
        Gtk::ListBoxRow* row;
        Gtk::Label* label;
        Gtk::Entry* entry;
    };

    Gtk::ScrolledWindow m_scrolledWindow;
    Gtk::ListBox m_list;
    Gtk::Widget* m_sortButton = nullptr;
    Gtk::Widget* m_deleteButton = nullptr;
    std::vector<RangeRow> m_rows;
    std::vector<time_range> m_ranges;
    std::optional<size_t> m_selectedIndex;
    std::optional<size_t> m_editingIndex;
    sigc::connection m_closeTimeout;
    sigc::signal<void, int, int> m_rangeSelectedSignal;
    sigc::signal<void, int, int, std::string> m_rangeRenamedSignal;
    sigc::signal<void, int, int> m_rangeDeletedSignal;
    sigc::signal<void> m_sortRequestedSignal;
    bool m_updatingSelection = false;
    bool m_pinned = false;

    void RebuildRows();
    void SelectRow(size_t index);
    void FinishRename(bool commit);
    void PinDialog();
    void ResetCloseTimeout();
    bool OnCloseTimeout();
    bool OnDeleteEvent(GdkEventAny* event);
    std::string FormatRange(const time_range& range) const;
};

#endif
