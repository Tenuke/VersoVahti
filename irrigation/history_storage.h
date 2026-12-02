#pragma once
#include <stddef.h>
#include <stdio.h>

// The injected I/O adapter makes the exact production transaction testable.
// A temporary file is not committed history. Never unlink the old destination
// on rename failure: LittleFS supports replacement by a single rename.
template <typename IO>
bool historyWriteBatch(IO& io, const char* temporary, const char* destination,
                       const void* data, size_t size) {
  auto file = io.open(temporary);
  if (!file) return false;
  bool ok = io.write(file, data, size) == size;
  if (ok) ok = io.flush(file) == 0;
  if (ok) ok = io.sync(file) == 0;
  // Always release the handle, including after a short write or sync failure.
  if (io.close(file) != 0) ok = false;
  return ok && io.rename(temporary, destination) == 0;
}

template <typename IO>
bool historyClearFiles(IO& io, unsigned slots) {
  bool ok = true;
  for (unsigned i = 0; i < slots; ++i) {
    char path[48];
    snprintf(path, sizeof(path), "/littlefs/vh%03u.bin", i);
    if (io.remove(path) != 0 && !io.missing()) ok = false;
    io.pause();
  }
  if (io.remove("/littlefs/vh.tmp") != 0 && !io.missing()) ok = false;
  return ok;
}
