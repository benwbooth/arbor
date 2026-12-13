#include "ben_common.hpp"

bool FontLoader__is_ready(const FontLoader& self) {
  BEN_TRACE_FN("FontLoader__is_ready", "/home/ben/src/benos/benlang/stdlib/ui_canvas.ben", 1148);
  BEN_TRACE_LINE(1149);
  return ((Lib__is_loaded(self.ft) && (self.fn_ft_init != static_cast<int64_t>(0LL))) && (self.fn_ft_new_face != static_cast<int64_t>(0LL)));
}

