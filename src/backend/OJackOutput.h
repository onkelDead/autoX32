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

#ifndef SRC_OJACKOUTPUT_H_
#define SRC_OJACKOUTPUT_H_

#include <jack/jack.h>
#include <jack/midiport.h>

#include <cstddef>
#include <cstdint>

class OJackOutput {
public:
    OJackOutput(jack_client_t* client, const char* port_name);

    bool IsValid() const { return m_port != nullptr; }
    jack_port_t* GetPort() const { return m_port; }
    bool BeginProcess(jack_nframes_t frame_count);
    bool Write(const uint8_t* data,
               size_t size,
               jack_nframes_t time = 0);

private:
    jack_port_t* m_port = nullptr;
    void* m_port_buf = nullptr;
};

#endif /* SRC_OJACKOUTPUT_H_ */
