#pragma once
// ════════════════════════════════════════════════════════════════════════════
//  clock_face.h – Analog clock renderer
//
//  Renders an analog clock into frame_buffer each revolution.
//  Call clock_face_render() once per second (or on each revolution) from
//  the main loop.  The function is NOT ISR-safe; call only from loop().
// ════════════════════════════════════════════════════════════════════════════
#include <time.h>

// Render the clock face for the given broken-down time into frame_buffer.
// Clears the buffer first; pass a valid `struct tm` from localtime().
void clock_face_render(const struct tm *t);
