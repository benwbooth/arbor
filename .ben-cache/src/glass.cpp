#include "ben_common.hpp"

GlassRegistry glass__glass_registry_new() {
  BEN_TRACE_FN("glass__glass_registry_new", "src/glass.ben", 40);
  BEN_TRACE_LINE(41);
  return GlassRegistry{{}, static_cast<int64_t>(1LL)};
}

bool glass__glass_target_matches(const GlassTarget& a, const GlassTarget& b) {
  BEN_TRACE_FN("glass__glass_target_matches", "src/glass.ben", 43);
  BEN_TRACE_LINE(44);
  return ((((a.namespace_ == b.namespace_) && (a.output == b.output)) && (a.popup == b.popup)) && (a.key == b.key));
}

bool glass__glass_target_applies_to_output(const GlassTarget& t, const ben::String& output_name) {
  BEN_TRACE_FN("glass__glass_target_applies_to_output", "src/glass.ben", 46);
  BEN_TRACE_LINE(47);
  return (t.output.empty() || (t.output == output_name));
}

void glass__glass_registry_set(GlassRegistry& reg, const GlassTarget& target, int64_t surf_w, int64_t surf_h, const ben::Array<GlassShape>& shapes) {
  BEN_TRACE_FN("glass__glass_registry_set", "src/glass.ben", 49);
  BEN_TRACE_LINE(50);
  int64_t found = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(51);
  int64_t i = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(52);
  while ((i < __ben_field_or_len(reg.entries))) {
    if (glass__glass_target_matches(reg.entries[i].target, target)) {
      found = i;
      break;
    }
    i += static_cast<int64_t>(1LL);
  }
  BEN_TRACE_LINE(57);
  auto cid = reg.next_commit;
  BEN_TRACE_LINE(58);
  reg.next_commit += static_cast<int64_t>(1LL);
  BEN_TRACE_LINE(59);
  if (shapes.empty()) {
    if ((found >= static_cast<int64_t>(0LL))) {
      ben::Array<GlassEntry> next_entries;
      int64_t k = static_cast<int64_t>(0LL);
      while ((k < __ben_field_or_len(reg.entries))) {
        if ((k != found)) {
          next_entries.push_back(reg.entries[k]);
        }
        k += static_cast<int64_t>(1LL);
      }
      reg.entries = ben::move(next_entries);
    }
    return;
  }
  BEN_TRACE_LINE(69);
  auto ent = GlassEntry{target, surf_w, surf_h, shapes, ben::move(cid)};
  BEN_TRACE_LINE(70);
  if ((found >= static_cast<int64_t>(0LL))) {
    reg.entries.set(found, ent);
  } else {
    reg.entries.push_back(ben::move(ent));
  }
}

ben::Array<GlassShape> glass__glass_registry_resolve(const GlassRegistry& reg, const ben::String& ns, const ben::String& output_name, bool is_popup) {
  BEN_TRACE_FN("glass__glass_registry_resolve", "src/glass.ben", 75);
  BEN_TRACE_LINE(76);
  ben::Array<GlassShape> out;
  BEN_TRACE_LINE(77);
  { auto __ben_iter = reg.entries;
  for (const auto& e : __ben_iter) {
    if ((((e.target.namespace_ == ns) && (e.target.popup == is_popup)) && glass__glass_target_applies_to_output(e.target, output_name))) {
      { auto __ben_iter = e.shapes;
      for (const auto& s : __ben_iter) {
        out.push_back(s);
      } }
    }
  } }
  BEN_TRACE_LINE(81);
  return out;
}

