/*
  Copyright 2026 Detlef Urban <onkel@paraair.de>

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

#include "OJackInput.h"

#include <utility>

OJackInput::OJackInput(jack_client_t* client,
                       const char* port_name,
                       EventHandler event_handler)
    : m_event_handler(std::move(event_handler)) {
    m_port = jack_port_register(client,
                                port_name,
                                JACK_DEFAULT_MIDI_TYPE,
                                JackPortIsInput,
                                0);
}

void OJackInput::Process(jack_nframes_t frame_count) {
    if (m_port == nullptr || !m_event_handler) {
        return;
    }

    m_port_buf = jack_port_get_buffer(m_port, frame_count);
    jack_nframes_t event_count =
        jack_midi_get_event_count(m_port_buf);

    for (jack_nframes_t i = 0; i < event_count; i++) {
        jack_midi_event_t event;
        if (jack_midi_event_get(&event, m_port_buf, i) != 0) {
            continue;
        }
        m_event_handler(reinterpret_cast<uint8_t*>(event.buffer), event.size);
    }
}
