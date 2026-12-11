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

#include "OJackOutput.h"

#include <cstring>

OJackOutput::OJackOutput(jack_client_t* client, const char* port_name)
    : m_port(jack_port_register(client,
                                port_name,
                                JACK_DEFAULT_MIDI_TYPE,
                                JackPortIsOutput,
                                0)) {}

bool OJackOutput::BeginProcess(jack_nframes_t frame_count) {
    m_port_buf = nullptr;
    if (!m_port) {
        return false;
    }

    m_port_buf = jack_port_get_buffer(m_port, frame_count);
    if (!m_port_buf) {
        return false;
    }

    jack_midi_clear_buffer(m_port_buf);
    return true;
}

bool OJackOutput::Write(const uint8_t* data,
                        size_t size,
                        jack_nframes_t time) {
    if (!m_port_buf || !data || size == 0) {
        return false;
    }

    jack_midi_data_t* event =
        jack_midi_event_reserve(m_port_buf, time, size);
    if (!event) {
        return false;
    }

    std::memcpy(event, data, size);
    return true;
}
