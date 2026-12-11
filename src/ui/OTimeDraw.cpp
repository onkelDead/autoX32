/*
 Copyright 2020 Detlef Urban <onkel@paraair.de>

 Permission to use, copy, modify, and/or distribute this software for any
 purpose with or without fee is hereby granted, provided that the above
 copyright notice and this permission notice appear in all copies.

 THIS SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <sstream>

#include "OTimeDraw.h"
#include "OTypes.h"

namespace {

constexpr std::int64_t kFramesPerSecond = 120;
constexpr int kLabelGap = 12;

std::int64_t SelectTickIntervalSeconds(double desired_seconds) {
    const double maximum_seconds =
            static_cast<double>(std::numeric_limits<std::int64_t>::max() / kFramesPerSecond);
    if (!std::isfinite(desired_seconds) || desired_seconds >= maximum_seconds) {
        return static_cast<std::int64_t>(maximum_seconds);
    }

    desired_seconds = std::max(1.0, desired_seconds);
    const double magnitude = std::pow(10.0, std::floor(std::log10(desired_seconds)));
    const double normalized = desired_seconds / magnitude;
    const double multiplier = normalized <= 1.0 ? 1.0 :
            (normalized <= 2.0 ? 2.0 : (normalized <= 5.0 ? 5.0 : 10.0));
    const double interval_seconds = multiplier * magnitude;
    if (interval_seconds >= maximum_seconds) {
        return static_cast<std::int64_t>(maximum_seconds);
    }

    return std::max<std::int64_t>(1, static_cast<std::int64_t>(interval_seconds));
}

std::string FormatRulerTime(std::int64_t frame) {
    const bool negative = frame < 0;
    const std::int64_t total_seconds =
            (negative ? -frame : frame) / kFramesPerSecond;
    const std::int64_t hours = total_seconds / 3600;
    const int minutes = (total_seconds / 60) % 60;
    const int seconds = total_seconds % 60;

    std::ostringstream text;
    if (negative) {
        text << '-';
    }
    text << std::setfill('0') << std::setw(2) << hours
            << ':' << std::setw(2) << minutes
            << ':' << std::setw(2) << seconds;
    return text.str();
}

}

OTimeDraw::OTimeDraw(IOMainWnd* wnd) {

    set_has_window(true);
    set_name("o-timeline");

    m_mainWnd = wnd;

    menu_popup_start.set_label("Set loop start");
    menu_popup.append(menu_popup_start);
    menu_popup_end.set_label("Set loop end");
    menu_popup.append(menu_popup_end);

    menu_popup_start.signal_activate().connect(
            sigc::mem_fun(this, &OTimeDraw::on_menu_popup_start));
    menu_popup_end.signal_activate().connect(
            sigc::mem_fun(this, &OTimeDraw::on_menu_popup_end));

}

OTimeDraw::~OTimeDraw() {

}

bool OTimeDraw::on_draw(const Cairo::RefPtr<Cairo::Context> &cr) {
    const Gtk::Allocation allocation = get_allocation();
    auto refStyleContext = get_style_context();

    int height = allocation.get_height();
    int q = height / 4;
    m_view_width = allocation.get_width();

    int m_current_time = m_mainWnd->GetPosFrame();

    gint pos = (m_current_time - m_daw_time->m_viewstart) * m_daw_time->scale;

    pos = (m_range->m_loopstart - m_daw_time->m_viewstart) * m_daw_time->scale;
    cr->set_source_rgb(.0, .8, 0);
    cr->move_to(pos, height / 2);
    cr->line_to(pos+8, height / 2 + q);
    cr->line_to(pos, height);
    cr->line_to(pos, height / 2);
    cr->stroke();

    pos = (m_range->m_loopend - m_daw_time->m_viewstart) * m_daw_time->scale;
    cr->move_to(pos, height / 2);
    cr->line_to(pos-8, height / 2 + q);
    cr->line_to(pos, height);
    cr->line_to(pos, height / 2);
    cr->stroke();

    const std::int64_t view_start = m_daw_time->m_viewstart;
    const std::int64_t view_end = m_daw_time->m_viewend;
    if (m_view_width > 0 && view_end > view_start &&
            m_daw_time->scale > 0 && std::isfinite(m_daw_time->scale)) {
        Pango::FontDescription font;
        font.set_size(7 * Pango::SCALE);
        font.set_family("Sans");
        font.set_weight(Pango::WEIGHT_NORMAL);

        const std::int64_t max_frame = std::max(
                view_start < 0 ? -view_start : view_start,
                view_end < 0 ? -view_end : view_end);
        const std::string sample = FormatRulerTime(view_start < 0 ? -max_frame : max_frame);
        auto sample_layout = create_pango_layout(sample);
        sample_layout->set_font_description(font);

        int label_width;
        int label_height;
        sample_layout->get_pixel_size(label_width, label_height);

        const double visible_seconds =
                static_cast<double>(view_end - view_start) / kFramesPerSecond;
        const double labels_that_fit =
                static_cast<double>(m_view_width) / (label_width + kLabelGap);
        const double desired_interval_seconds = visible_seconds / labels_that_fit;
        const std::int64_t interval_frames =
                SelectTickIntervalSeconds(desired_interval_seconds) * kFramesPerSecond;

        std::int64_t tick_index = view_start / interval_frames;
        if (view_start % interval_frames > 0) {
            ++tick_index;
        }
        std::int64_t tick_frame = tick_index * interval_frames;
        int previous_label_right = -kLabelGap;

        while (tick_frame <= view_end) {
            const double tick_position =
                    static_cast<double>(tick_frame - view_start) * m_daw_time->scale;
            if (tick_position > m_view_width) {
                break;
            }

            const int tick_x = static_cast<int>(std::lround(tick_position));
            cr->set_source_rgb(.6, .6, .6);
            cr->move_to(tick_x, height / 2);
            cr->line_to(tick_x, height);
            cr->stroke();

            const std::string label = FormatRulerTime(tick_frame);
            auto layout = create_pango_layout(label);
            layout->set_font_description(font);
            layout->get_pixel_size(label_width, label_height);

            int label_x = tick_x;
            if (label_x + label_width > m_view_width) {
                label_x = m_view_width - label_width;
            }
            if (label_x >= 0 && label_x >= previous_label_right + kLabelGap) {
                const std::int64_t absolute_tick_frame =
                        tick_frame < 0 ? -tick_frame : tick_frame;
                const std::int64_t tick_seconds = absolute_tick_frame / kFramesPerSecond;
                if (tick_seconds % (5 * 60) == 0) {
                    cr->set_source_rgb(1., 1., 0.);
                } else if (tick_seconds % 60 == 0) {
                    cr->set_source_rgb(1., 1., 1.);
                } else {
                    cr->set_source_rgb(.5, .5, .5);
                }
                cr->move_to(label_x, 0);
                layout->show_in_cairo_context(cr);
                previous_label_right = label_x + label_width;
            }

            if (tick_frame > std::numeric_limits<std::int64_t>::max() - interval_frames) {
                break;
            }
            tick_frame += interval_frames;
        }
    }

    return true;
}

void OTimeDraw::GetFrameString(int frame, char* t) {
    int mm = frame % 120;
    int sec = (frame / 120) % 60;
    int min = (frame / 7200) % 60;
    int hour = (frame / 432000);
    sprintf(t, "%02d:%02d:%02d:%02d", hour, min, sec, mm);
}

void OTimeDraw::SetMaxFrames(gint max_frames) {
    m_daw_time->m_maxframes = max_frames;
    if (m_range->m_loopend == -1) {
        m_range->m_loopend = max_frames;
    }
    m_daw_time->m_viewend = max_frames;
}

bool OTimeDraw::on_button_press_event(GdkEventButton *event) {
    if (event->button == 3) {
        menu_popup.show_all();
        menu_popup.popup(3, event->time);
        return true;
    }
    m_click_frame = event->x / m_daw_time->scale + m_daw_time->m_viewstart;
    signal_pos_changed.emit();
    return true;
}

void OTimeDraw::on_menu_popup_start() {
    m_range->m_loopstart = m_mainWnd->GetPosFrame();
    m_range->m_dirty = true;
    queue_draw();
}

void OTimeDraw::on_menu_popup_end() {
    m_range->m_loopend = m_mainWnd->GetPosFrame();
    m_range->m_dirty = true;
    queue_draw();
}

void OTimeDraw::EnableZoom(bool val) {
    m_zoom = val;
}

void OTimeDraw::SetLoopStart() {
    m_range->m_loopstart = m_mainWnd->GetPosFrame();
    m_range->m_dirty = true;
    queue_draw();
}

int OTimeDraw::GetLoopStart() {
    return m_range->m_loopstart;
}

void OTimeDraw::SetLoopEnd() {
    m_range->m_loopend = m_mainWnd->GetPosFrame();
    m_range->m_dirty = true;
    queue_draw();
}

int OTimeDraw::GetLoopEnd() {
    return m_range->m_loopend;
}

void OTimeDraw::SetDawTime(daw_time *dt) {
    m_daw_time = dt;
}

void OTimeDraw::SetRange(daw_range *range) {
    m_range = range;
}

void OTimeDraw::SetZoomLoop() {
    m_daw_time->m_viewstart = m_range->m_loopstart;
    m_daw_time->m_viewend = m_range->m_loopend;
    signal_zoom_changed.emit();

    std::cout << "OTimeDraw::SetZoomLoop: start:" << m_range->m_loopstart << ", end:" << m_range->m_loopend << std::endl;
    
}

void OTimeDraw::SetSignalZoomChange(IOTimeView *t) {
    signal_zoom_changed.connect(
            sigc::mem_fun(*t, &IOTimeView::on_timedraw_zoom_changed));
}

void OTimeDraw::SetSignalPosChange(IOTimeView *t) {
    signal_pos_changed.connect(
            sigc::mem_fun(*t, &IOTimeView::on_timedraw_pos_changed));
}

int OTimeDraw::GetClickFrame() {
    return m_click_frame;
}

void OTimeDraw::ZoomIn() {
    int s = m_daw_time->m_viewend - m_daw_time->m_viewstart;
    m_daw_time->m_viewstart += (s/5);
    m_daw_time->m_viewend -= (s/5);
}

void OTimeDraw::ZoomOut() {
    if (m_daw_time->m_maxframes <= 0 ||
            m_daw_time->m_viewend <= m_daw_time->m_viewstart) {
        return;
    }

    const std::int64_t start = m_daw_time->m_viewstart;
    const std::int64_t end = m_daw_time->m_viewend;
    const std::int64_t delta = (end - start) / 5;
    const std::int64_t project_end = m_daw_time->m_maxframes;

    const std::int64_t bounded_start =
            std::clamp(start - delta, std::int64_t{0}, project_end);
    const std::int64_t bounded_end =
            std::clamp(end + delta, std::int64_t{0}, project_end);
    if (bounded_end <= bounded_start) {
        m_daw_time->m_viewstart = 0;
        m_daw_time->m_viewend = m_daw_time->m_maxframes;
        return;
    }

    m_daw_time->m_viewstart = static_cast<int>(bounded_start);
    m_daw_time->m_viewend = static_cast<int>(bounded_end);
}

void OTimeDraw::ZoomLeft() {
    int s = m_daw_time->m_viewend - m_daw_time->m_viewstart;
    m_daw_time->m_viewstart -= (s/5);
    m_daw_time->m_viewend -= (s/5);
}

void OTimeDraw::ZoomRight() {
    int s = m_daw_time->m_viewend - m_daw_time->m_viewstart;
    m_daw_time->m_viewstart += (s/5);
    m_daw_time->m_viewend += (s/5);    
}
