#include "ODlgRanges.h"

#include <algorithm>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <utility>

namespace {

std::string FormatTimecode(int frame) {
    std::int64_t ticks = frame;
    const bool negative = ticks < 0;
    if (negative) {
        ticks = -ticks;
    }

    const std::int64_t hours = ticks / 432000;
    const std::int64_t minutes = (ticks / 7200) % 60;
    const std::int64_t seconds = (ticks / 120) % 60;
    const std::int64_t frames = (ticks / 4) % 30;

    std::ostringstream timecode;
    if (negative) {
        timecode << '-';
    }
    timecode << std::setfill('0')
        << std::setw(2) << hours << ':'
        << std::setw(2) << minutes << ':'
        << std::setw(2) << seconds << ':'
        << std::setw(2) << frames;
    return timecode.str();
}

bool IsRangeNavigationKey(guint keyval) {
    return keyval == GDK_KEY_Up || keyval == GDK_KEY_Down ||
        keyval == GDK_KEY_KP_Up || keyval == GDK_KEY_KP_Down;
}

}

ODlgRanges::ODlgRanges(Gtk::Window& parent)
    : Gtk::Dialog("Stored ranges", parent, false) {
    set_modal(false);
    set_default_size(360, 300);
    set_resizable(true);
    m_sortButton = add_button("_Sort by start", Gtk::RESPONSE_HELP);
    m_deleteButton = add_button("_Delete", Gtk::RESPONSE_APPLY);
    add_button("_Close", Gtk::RESPONSE_CLOSE);

    m_scrolledWindow.set_policy(Gtk::POLICY_AUTOMATIC, Gtk::POLICY_AUTOMATIC);
    m_scrolledWindow.add(m_list);
    get_content_area()->pack_start(m_scrolledWindow, Gtk::PACK_EXPAND_WIDGET);

    m_list.set_selection_mode(Gtk::SELECTION_SINGLE);
    m_list.set_can_focus(true);
    m_list.add_events(Gdk::BUTTON_PRESS_MASK | Gdk::KEY_PRESS_MASK);
    m_list.signal_row_selected().connect([this](Gtk::ListBoxRow* row) {
        if (m_updatingSelection || !row) {
            return;
        }
        const int index = row->get_index();
        if (index < 0 || static_cast<size_t>(index) >= m_ranges.size()) {
            return;
        }
        m_selectedIndex = static_cast<size_t>(index);
        const time_range& selected = m_ranges[*m_selectedIndex];
        m_rangeSelectedSignal.emit(selected.m_start, selected.m_end);
    });
    m_list.signal_key_press_event().connect([this](GdkEventKey* event) {
        if (get_visible() && IsRangeNavigationKey(event->keyval)) {
            PinDialog();
        }
        return false;
    });
    m_list.signal_button_press_event().connect([this](GdkEventButton* event) {
        Gtk::ListBoxRow* row = m_list.get_row_at_y(static_cast<int>(event->y));
        if (row && !m_editingIndex) {
            const int index = row->get_index();
            if (index >= 0 && m_selectedIndex == static_cast<size_t>(index)) {
                const time_range& selected = m_ranges[*m_selectedIndex];
                m_rangeSelectedSignal.emit(selected.m_start, selected.m_end);
            }
        }
        return false;
    });
    signal_response().connect([this](int response) {
        if (response == Gtk::RESPONSE_HELP) {
            m_sortRequestedSignal.emit();
        } else if (response == Gtk::RESPONSE_APPLY) {
            DeleteSelectedRange();
        } else {
            CloseDialog();
        }
    });
    signal_delete_event().connect(sigc::mem_fun(*this, &ODlgRanges::OnDeleteEvent));
}

void ODlgRanges::Update(const range_dialog_update& update) {
    const bool rangesChanged =
        m_ranges.size() != update.ranges.size() ||
        !std::equal(m_ranges.begin(), m_ranges.end(), update.ranges.begin(),
            [](const time_range& left, const time_range& right) {
                return left.m_start == right.m_start &&
                    left.m_end == right.m_end &&
                    left.m_id == right.m_id;
            });

    if (rangesChanged && m_editingIndex) {
        FinishRename(false);
    }
    m_ranges = update.ranges;
    m_selectedIndex = update.selected_index;
    m_sortButton->set_sensitive(m_ranges.size() > 1);
    m_deleteButton->set_sensitive(m_selectedIndex && *m_selectedIndex < m_ranges.size());
    if (rangesChanged) {
        RebuildRows();
    }
    if (m_selectedIndex && *m_selectedIndex < m_rows.size()) {
        SelectRow(*m_selectedIndex);
    } else {
        m_updatingSelection = true;
        m_list.unselect_all();
        m_updatingSelection = false;
    }

    if (update.show_dialog) {
        if (!get_visible()) {
            m_pinned = false;
            show_all();
            m_list.grab_focus();
        }
        if (update.reset_timeout && !m_pinned) {
            ResetCloseTimeout();
        } else if (!update.reset_timeout) {
            PinDialog();
        }
    }
}

void ODlgRanges::StartRename() {
    if (!get_visible() || !m_selectedIndex ||
        *m_selectedIndex >= m_rows.size() || m_editingIndex) {
        return;
    }

    PinDialog();
    m_editingIndex = *m_selectedIndex;
    RangeRow& row = m_rows[*m_editingIndex];
    row.label->hide();
    row.entry->set_text(m_ranges[*m_editingIndex].m_id);
    row.entry->show();
    row.entry->grab_focus();
    row.entry->select_region(0, -1);
}

void ODlgRanges::DeleteSelectedRange() {
    if (!m_selectedIndex || *m_selectedIndex >= m_ranges.size()) {
        return;
    }

    if (m_editingIndex) {
        FinishRename(false);
    }
    const time_range& selected = m_ranges[*m_selectedIndex];
    m_rangeDeletedSignal.emit(selected.m_start, selected.m_end);
}

void ODlgRanges::CloseDialog() {
    m_closeTimeout.disconnect();
    m_pinned = false;
    if (m_editingIndex) {
        FinishRename(false);
    }
    hide();
}

bool ODlgRanges::on_key_press_event(GdkEventKey* key_event) {
    if (get_visible() && IsRangeNavigationKey(key_event->keyval)) {
        PinDialog();
        return Gtk::Dialog::on_key_press_event(key_event);
    }
    if (key_event->keyval == GDK_KEY_F2) {
        StartRename();
        return true;
    }
    if (key_event->keyval == GDK_KEY_Escape && m_editingIndex) {
        FinishRename(false);
        return true;
    }
    return Gtk::Dialog::on_key_press_event(key_event);
}

void ODlgRanges::RebuildRows() {
    const std::vector<Gtk::Widget*> children = m_list.get_children();
    for (Gtk::Widget* child : children) {
        m_list.remove(*child);
    }
    m_rows.clear();

    for (size_t i = 0; i < m_ranges.size(); ++i) {
        auto* row = Gtk::manage(new Gtk::ListBoxRow());
        auto* content = Gtk::manage(new Gtk::Box(Gtk::ORIENTATION_HORIZONTAL, 8));
        auto* label = Gtk::manage(new Gtk::Label(FormatRange(m_ranges[i])));
        auto* entry = Gtk::manage(new Gtk::Entry());

        label->set_xalign(0.0f);
        label->set_hexpand(true);
        entry->set_hexpand(true);
        entry->set_no_show_all(true);
        content->pack_start(*label, Gtk::PACK_EXPAND_WIDGET);
        content->pack_start(*entry, Gtk::PACK_EXPAND_WIDGET);
        row->add(*content);
        m_list.add(*row);
        m_rows.push_back({row, label, entry});

        entry->signal_activate().connect([this]() {
            FinishRename(true);
        });
        entry->signal_key_press_event().connect([this](GdkEventKey* event) {
            if (event->keyval == GDK_KEY_Escape && m_editingIndex) {
                FinishRename(false);
                return true;
            }
            return false;
        });

        row->show_all();
        entry->hide();
    }
}

void ODlgRanges::SelectRow(size_t index) {
    if (index >= m_rows.size()) {
        return;
    }
    m_updatingSelection = true;
    m_list.select_row(*m_rows[index].row);
    m_updatingSelection = false;
}

void ODlgRanges::FinishRename(bool commit) {
    if (!m_editingIndex || *m_editingIndex >= m_rows.size()) {
        m_editingIndex.reset();
        return;
    }

    const size_t index = *m_editingIndex;
    RangeRow& row = m_rows[index];
    std::string id = row.entry->get_text();
    m_editingIndex.reset();
    row.entry->hide();
    row.label->show();

    if (commit) {
        const time_range& renamed = m_ranges[index];
        m_rangeRenamedSignal.emit(renamed.m_start, renamed.m_end, std::move(id));
    }
}

void ODlgRanges::PinDialog() {
    m_pinned = true;
    m_closeTimeout.disconnect();
}

void ODlgRanges::ResetCloseTimeout() {
    m_closeTimeout.disconnect();
    m_closeTimeout = Glib::signal_timeout().connect(
        sigc::mem_fun(*this, &ODlgRanges::OnCloseTimeout), 2000);
}

bool ODlgRanges::OnCloseTimeout() {
    m_closeTimeout.disconnect();
    m_pinned = false;
    hide();
    return false;
}

bool ODlgRanges::OnDeleteEvent(GdkEventAny*) {
    CloseDialog();
    return true;
}

std::string ODlgRanges::FormatRange(const time_range& range) const {
    return range.m_id + "    " + FormatTimecode(range.m_start) +
        " - " + FormatTimecode(range.m_end);
}
