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

#ifndef SRC_OJACKINPUT_H_
#define SRC_OJACKINPUT_H_

#include <jack/jack.h>
#include <jack/midiport.h>

#include <cstddef>
#include <cstdint>
#include <functional>

class OJackInput {
public:
    using EventHandler =
        std::function<int(uint8_t* data, size_t size)>;

    OJackInput(jack_client_t* client,
               const char* port_name,
               EventHandler event_handler);

    void Process(jack_nframes_t frame_count);
    jack_port_t* GetPort() const { return m_port; }

private:
    jack_port_t* m_port = nullptr;
    void* m_port_buf = nullptr;
    EventHandler m_event_handler;
};

#endif /* SRC_OJACKINPUT_H_ */
