// The mod's log, libfpv_portal2.log next to the DLLs. The loader starts it
// afresh; the core and libfpv append to it.
#pragma once

namespace fpvlog {

void write(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

}  // namespace fpvlog
