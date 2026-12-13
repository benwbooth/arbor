#include "ben_common.hpp"

int64_t drm_backend___drm_i32_sext(int64_t v) {
  BEN_TRACE_FN("drm_backend___drm_i32_sext", "src/drm_backend.ben", 55);
  BEN_TRACE_LINE(56);
  auto u = (v & static_cast<int64_t>(4294967295LL));
  BEN_TRACE_LINE(57);
  if ((u >= static_cast<int64_t>(2147483648LL))) {
    return (u - static_cast<int64_t>(4294967296LL));
  }
  BEN_TRACE_LINE(59);
  return u;
}

int64_t drm_backend___drm_read_u16(int64_t ptr, int64_t off) {
  BEN_TRACE_FN("drm_backend___drm_read_u16", "src/drm_backend.ben", 61);
  BEN_TRACE_LINE(62);
  auto lo = ben::ffi_read_u8(ptr, off);
  auto hi = ben::ffi_read_u8(ptr, (off + static_cast<int64_t>(1LL)));
  return (lo | (hi << static_cast<int64_t>(8LL)));
}

void drm_backend___drm_write_u16(int64_t ptr, int64_t off, int64_t val) {
  BEN_TRACE_FN("drm_backend___drm_write_u16", "src/drm_backend.ben", 67);
  BEN_TRACE_LINE(68);
  {
    ben::ffi_write_u8(ptr, off, (val & static_cast<int64_t>(255LL)));
    ben::ffi_write_u8(ptr, (off + static_cast<int64_t>(1LL)), ((val >> static_cast<int64_t>(8LL)) & static_cast<int64_t>(255LL)));
  }
}

DrmDumbBuf drm_backend___drm_empty_buf() {
  BEN_TRACE_FN("drm_backend___drm_empty_buf", "src/drm_backend.ben", 72);
  BEN_TRACE_LINE(73);
  return DrmDumbBuf{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)};
}

DrmLib drm_backend___drm_load_lib() {
  BEN_TRACE_FN("drm_backend___drm_load_lib", "src/drm_backend.ben", 75);
  BEN_TRACE_LINE(76);
  auto h_libc = ben::ffi_dlopen(ben::String("libc.so.6"));
  auto lib_name = env__get_env_or(ben::String("ARBOR_LIBDRM_PATH"), ben::String("libdrm.so.2"));
  auto h_drm = ben::ffi_dlopen(lib_name);
  if (((h_drm == static_cast<int64_t>(0LL)) && (lib_name != ben::String("libdrm.so.2")))) {
    h_drm = ben::ffi_dlopen(ben::String("libdrm.so.2"));
  }
  return DrmLib{h_drm, h_libc, ben::ffi_dlsym(h_libc, ben::String("open")), ben::ffi_dlsym(h_libc, ben::String("close")), ben::ffi_dlsym(h_libc, ben::String("mmap")), ben::ffi_dlsym(h_libc, ben::String("munmap")), ben::ffi_dlsym(h_libc, ben::String("ioctl")), ben::ffi_dlsym(h_libc, ben::String("access")), ben::ffi_dlsym(h_drm, ben::String("drmIoctl")), ben::ffi_dlsym(h_drm, ben::String("drmModeGetResources")), ben::ffi_dlsym(h_drm, ben::String("drmModeFreeResources")), ben::ffi_dlsym(h_drm, ben::String("drmModeGetConnector")), ben::ffi_dlsym(h_drm, ben::String("drmModeFreeConnector")), ben::ffi_dlsym(h_drm, ben::String("drmModeGetEncoder")), ben::ffi_dlsym(h_drm, ben::String("drmModeFreeEncoder")), ben::ffi_dlsym(h_drm, ben::String("drmModeAddFB")), ben::ffi_dlsym(h_drm, ben::String("drmModeRmFB")), ben::ffi_dlsym(h_drm, ben::String("drmModeSetCrtc")), ben::ffi_dlsym(h_drm, ben::String("drmModeDirtyFB"))};
}

DrmBackend drm_backend___drm_empty_backend() {
  BEN_TRACE_FN("drm_backend___drm_empty_backend", "src/drm_backend.ben", 104);
  BEN_TRACE_LINE(105);
  return DrmBackend{false, (-static_cast<int64_t>(1LL)), ben::String(""), static_cast<int64_t>(0LL), ben::String("DRM-1"), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(60LL), ben::String(""), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), drm_backend___drm_empty_buf(), drm_backend___drm_empty_buf(), static_cast<int64_t>(0LL), DrmLib{static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), static_cast<int64_t>(0LL)}};
}

ben::String drm_backend___drm_connector_type_name(int64_t ctype) {
  BEN_TRACE_FN("drm_backend___drm_connector_type_name", "src/drm_backend.ben", 131);
  BEN_TRACE_LINE(132);
  if ((ctype == static_cast<int64_t>(1LL))) {
    return ben::String("VGA");
  } else {
    if ((ctype == static_cast<int64_t>(2LL))) {
      return ben::String("DVI-I");
    } else {
      if ((ctype == static_cast<int64_t>(3LL))) {
        return ben::String("DVI-D");
      } else {
        if ((ctype == static_cast<int64_t>(4LL))) {
          return ben::String("DVI-A");
        } else {
          if ((ctype == static_cast<int64_t>(10LL))) {
            return ben::String("DP");
          } else {
            if ((ctype == static_cast<int64_t>(11LL))) {
              return ben::String("HDMI-A");
            } else {
              if ((ctype == static_cast<int64_t>(12LL))) {
                return ben::String("HDMI-B");
              } else {
                if ((ctype == static_cast<int64_t>(14LL))) {
                  return ben::String("eDP");
                } else {
                  if ((ctype == static_cast<int64_t>(15LL))) {
                    return ben::String("Virtual");
                  } else {
                    if ((ctype == static_cast<int64_t>(16LL))) {
                      return ben::String("DSI");
                    }
                  }
                }
              }
            }
          }
        }
      }
    }
  }
  BEN_TRACE_LINE(152);
  return ben::String("DRM");
}

ben::String drm_backend__drm_default_device() {
  BEN_TRACE_FN("drm_backend__drm_default_device", "src/drm_backend.ben", 154);
  BEN_TRACE_LINE(155);
  auto d = env__get_env_or(ben::String("ARBOR_DRM_DEVICE"), ben::String(""));
  BEN_TRACE_LINE(156);
  if ((!d.empty())) {
    return d;
  }
  BEN_TRACE_LINE(158);
  return ben::String("/dev/dri/card0");
}

bool drm_backend__drm_is_available() {
  BEN_TRACE_FN("drm_backend__drm_is_available", "src/drm_backend.ben", 161);
  BEN_TRACE_LINE(162);
  auto path = drm_backend__drm_default_device();
  BEN_TRACE_LINE(163);
  auto ok = false;
  BEN_TRACE_LINE(164);
  {
    auto h_libc = ben::ffi_dlopen(ben::String("libc.so.6"));
    auto fn_access = ben::ffi_dlsym(h_libc, ben::String("access"));
    if ((fn_access != static_cast<int64_t>(0LL))) {
      auto rc = drm_backend___drm_i32_sext(ben::ffi_call2(fn_access, ben::ffi_cstr(path), static_cast<int64_t>(6LL)));
      ok = (rc == static_cast<int64_t>(0LL));
    }
  }
  BEN_TRACE_LINE(171);
  return ok;
}

int64_t drm_backend___drm_do_ioctl(const DrmLib& lib, int64_t fd, int64_t req, int64_t arg) {
  BEN_TRACE_FN("drm_backend___drm_do_ioctl", "src/drm_backend.ben", 173);
  BEN_TRACE_LINE(174);
  {
    if ((lib.fn_drm_ioctl != static_cast<int64_t>(0LL))) {
      return drm_backend___drm_i32_sext(ben::ffi_call3(lib.fn_drm_ioctl, fd, req, arg));
    }
    if ((lib.fn_ioctl != static_cast<int64_t>(0LL))) {
      return drm_backend___drm_i32_sext(ben::ffi_call3(lib.fn_ioctl, fd, req, arg));
    }
  }
  BEN_TRACE_LINE(179);
  return (-static_cast<int64_t>(1LL));
}

DrmDumbBuf drm_backend___drm_create_dumb_buf(const DrmLib& lib, int64_t fd, int64_t w, int64_t h) {
  BEN_TRACE_FN("drm_backend___drm_create_dumb_buf", "src/drm_backend.ben", 181);
  BEN_TRACE_LINE(182);
  auto res = drm_backend___drm_empty_buf();
  BEN_TRACE_LINE(183);
  {
    auto creq = ben::ffi_alloc(static_cast<int64_t>(32LL));
    ben::ffi_memset(creq, static_cast<int64_t>(0LL), static_cast<int64_t>(32LL));
    ben::ffi_write_i32(creq, static_cast<int64_t>(0LL), h);
    ben::ffi_write_i32(creq, static_cast<int64_t>(4LL), w);
    ben::ffi_write_i32(creq, static_cast<int64_t>(8LL), static_cast<int64_t>(32LL));
    ben::ffi_write_i32(creq, static_cast<int64_t>(12LL), static_cast<int64_t>(0LL));
    auto rc1 = drm_backend___drm_do_ioctl(lib, fd, static_cast<int64_t>(3223348402LL), creq);
    if ((rc1 != static_cast<int64_t>(0LL))) {
      ben::ffi_free(creq);
      return res;
    }
    auto handle = ben::ffi_read_u32(creq, static_cast<int64_t>(16LL));
    auto pitch = ben::ffi_read_u32(creq, static_cast<int64_t>(20LL));
    auto size = ben::ffi_read_i64(creq, static_cast<int64_t>(24LL));
    ben::ffi_free(creq);
    auto fb_ptr = ben::ffi_alloc(static_cast<int64_t>(8LL));
    ben::ffi_memset(fb_ptr, static_cast<int64_t>(0LL), static_cast<int64_t>(8LL));
    auto rc2 = drm_backend___drm_i32_sext(ben::ffi_call8(lib.fn_add_fb, fd, w, h, static_cast<int64_t>(24LL), static_cast<int64_t>(32LL), pitch, handle, fb_ptr));
    auto fb_id = ben::ffi_read_u32(fb_ptr, static_cast<int64_t>(0LL));
    ben::ffi_free(fb_ptr);
    if (((rc2 != static_cast<int64_t>(0LL)) || (fb_id == static_cast<int64_t>(0LL)))) {
      return res;
    }
    auto mreq = ben::ffi_alloc(static_cast<int64_t>(16LL));
    ben::ffi_memset(mreq, static_cast<int64_t>(0LL), static_cast<int64_t>(16LL));
    ben::ffi_write_i32(mreq, static_cast<int64_t>(0LL), handle);
    auto rc3 = drm_backend___drm_do_ioctl(lib, fd, static_cast<int64_t>(3222299827LL), mreq);
    auto map_off = ben::ffi_read_i64(mreq, static_cast<int64_t>(8LL));
    ben::ffi_free(mreq);
    if ((rc3 != static_cast<int64_t>(0LL))) {
      (void)(ben::ffi_call2(lib.fn_rm_fb, fd, fb_id));
      return res;
    }
    auto mptr = ben::ffi_call6(lib.fn_mmap, static_cast<int64_t>(0LL), size, static_cast<int64_t>(3LL), static_cast<int64_t>(1LL), fd, map_off);
    if (((mptr == static_cast<int64_t>(0LL)) || (mptr == (-static_cast<int64_t>(1LL))))) {
      (void)(ben::ffi_call2(lib.fn_rm_fb, fd, fb_id));
      return res;
    }
    ben::ffi_memset(mptr, static_cast<int64_t>(0LL), size);
    res = DrmDumbBuf{handle, fb_id, pitch, size, mptr};
  }
  BEN_TRACE_LINE(230);
  return res;
}

void drm_backend___drm_destroy_dumb_buf(const DrmLib& lib, int64_t fd, DrmDumbBuf& b) {
  BEN_TRACE_FN("drm_backend___drm_destroy_dumb_buf", "src/drm_backend.ben", 232);
  BEN_TRACE_LINE(233);
  {
    if ((((b.map_ptr != static_cast<int64_t>(0LL)) && (b.map_ptr != (-static_cast<int64_t>(1LL)))) && (b.size > static_cast<int64_t>(0LL)))) {
      (void)(ben::ffi_call2(lib.fn_munmap, b.map_ptr, b.size));
    }
    if (((b.fb_id != static_cast<int64_t>(0LL)) && (lib.fn_rm_fb != static_cast<int64_t>(0LL)))) {
      (void)(ben::ffi_call2(lib.fn_rm_fb, fd, b.fb_id));
    }
    if ((b.handle != static_cast<int64_t>(0LL))) {
      auto dreq = ben::ffi_alloc(static_cast<int64_t>(8LL));
      ben::ffi_write_i32(dreq, static_cast<int64_t>(0LL), b.handle);
      (void)(drm_backend___drm_do_ioctl(lib, fd, static_cast<int64_t>(3221513396LL), dreq));
      ben::ffi_free(dreq);
    }
  }
  BEN_TRACE_LINE(244);
  b = drm_backend___drm_empty_buf();
}

int64_t drm_backend___drm_find_crtc(const DrmLib& lib, int64_t fd, int64_t res_ptr, int64_t conn_ptr) {
  BEN_TRACE_FN("drm_backend___drm_find_crtc", "src/drm_backend.ben", 246);
  BEN_TRACE_LINE(247);
  auto count_crtcs = ben::ffi_read_i32(res_ptr, static_cast<int64_t>(16LL));
  auto crtcs_ptr = ben::ffi_read_ptr(res_ptr, static_cast<int64_t>(24LL));
  if (((count_crtcs <= static_cast<int64_t>(0LL)) || (crtcs_ptr == static_cast<int64_t>(0LL)))) {
    return static_cast<int64_t>(0LL);
  }
  auto cur_enc_id = ben::ffi_read_u32(conn_ptr, static_cast<int64_t>(4LL));
  if ((cur_enc_id != static_cast<int64_t>(0LL))) {
    auto enc = ben::ffi_call2(lib.fn_get_encoder, fd, cur_enc_id);
    if ((enc != static_cast<int64_t>(0LL))) {
      auto cid = ben::ffi_read_u32(enc, static_cast<int64_t>(8LL));
      (void)(ben::ffi_call1(lib.fn_free_encoder, enc));
      if ((cid != static_cast<int64_t>(0LL))) {
        return cid;
      }
    }
  }
  auto count_encs = ben::ffi_read_i32(conn_ptr, static_cast<int64_t>(72LL));
  auto encs_ptr = ben::ffi_read_ptr(conn_ptr, static_cast<int64_t>(80LL));
  if (((count_encs > static_cast<int64_t>(0LL)) && (encs_ptr != static_cast<int64_t>(0LL)))) {
    int64_t ei = static_cast<int64_t>(0LL);
    while ((ei < count_encs)) {
      auto eid = ben::ffi_read_u32(encs_ptr, (ei * static_cast<int64_t>(4LL)));
      auto enc = ben::ffi_call2(lib.fn_get_encoder, fd, eid);
      if ((enc != static_cast<int64_t>(0LL))) {
        auto poss = ben::ffi_read_u32(enc, static_cast<int64_t>(12LL));
        (void)(ben::ffi_call1(lib.fn_free_encoder, enc));
        int64_t ci = static_cast<int64_t>(0LL);
        while ((ci < count_crtcs)) {
          if (((poss & (static_cast<int64_t>(1LL) << ci)) != static_cast<int64_t>(0LL))) {
            return ben::ffi_read_u32(crtcs_ptr, (ci * static_cast<int64_t>(4LL)));
          }
          ci += static_cast<int64_t>(1LL);
        }
      }
      ei += static_cast<int64_t>(1LL);
    }
  }
  return ben::ffi_read_u32(crtcs_ptr, static_cast<int64_t>(0LL));
}

DrmBackend drm_backend__drm_init(const ben::String& dev_path_opt) {
  BEN_TRACE_FN("drm_backend__drm_init", "src/drm_backend.ben", 286);
  BEN_TRACE_LINE(287);
  auto out = drm_backend___drm_empty_backend();
  BEN_TRACE_LINE(288);
  auto path = dev_path_opt;
  BEN_TRACE_LINE(289);
  if (path.empty()) {
    path = drm_backend__drm_default_device();
  }
  BEN_TRACE_LINE(291);
  auto lib = drm_backend___drm_load_lib();
  BEN_TRACE_LINE(292);
  if ((((lib.h_drm == static_cast<int64_t>(0LL)) || (lib.fn_get_resources == static_cast<int64_t>(0LL))) || (lib.fn_set_crtc == static_cast<int64_t>(0LL)))) {
    ben::print(ben::String("ERROR arbor-ben/drm: failed to load libdrm.so.2"));
    return out;
  }
  BEN_TRACE_LINE(297);
  auto fd = [&]() { return drm_backend___drm_i32_sext(ben::ffi_call3(lib.fn_open, ben::ffi_cstr(path), static_cast<int64_t>(524290LL), static_cast<int64_t>(0LL)));
}();
  BEN_TRACE_LINE(299);
  if ((fd < static_cast<int64_t>(0LL))) {
    ben::print((ben::String("ERROR arbor-ben/drm: failed to open ") + ben::to_str(path)));
    return out;
  }
  BEN_TRACE_LINE(303);
  auto res_ptr = [&]() { return ben::ffi_call1(lib.fn_get_resources, fd);
}();
  BEN_TRACE_LINE(305);
  if ((res_ptr == static_cast<int64_t>(0LL))) {
    ben::print((ben::String("ERROR arbor-ben/drm: drmModeGetResources failed on ") + ben::to_str(path)));
    {
      (void)(ben::ffi_call1(lib.fn_close, fd));
    }
    return out;
  }
  BEN_TRACE_LINE(311);
  int64_t conn_id = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(312);
  int64_t crtc_id = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(313);
  int64_t mode_w = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(314);
  int64_t mode_h = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(315);
  int64_t mode_vr = static_cast<int64_t>(60LL);
  BEN_TRACE_LINE(316);
  auto mode_name = ben::String("");
  BEN_TRACE_LINE(317);
  auto conn_name = ben::String("DRM-1");
  BEN_TRACE_LINE(318);
  int64_t mode_ptr = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(320);
  {
    auto count_conns = ben::ffi_read_i32(res_ptr, static_cast<int64_t>(32LL));
    auto conns_ptr = ben::ffi_read_ptr(res_ptr, static_cast<int64_t>(40LL));
    int64_t i = static_cast<int64_t>(0LL);
    while (((i < count_conns) && (conn_id == static_cast<int64_t>(0LL)))) {
      auto cid = ben::ffi_read_u32(conns_ptr, (i * static_cast<int64_t>(4LL)));
      auto conn = ben::ffi_call2(lib.fn_get_connector, fd, cid);
      if ((conn != static_cast<int64_t>(0LL))) {
        auto status = ben::ffi_read_u32(conn, static_cast<int64_t>(16LL));
        auto nmodes = ben::ffi_read_i32(conn, static_cast<int64_t>(32LL));
        auto modes_ptr = ben::ffi_read_ptr(conn, static_cast<int64_t>(40LL));
        if ((((status == static_cast<int64_t>(1LL)) && (nmodes > static_cast<int64_t>(0LL))) && (modes_ptr != static_cast<int64_t>(0LL)))) {
          int64_t best_idx = static_cast<int64_t>(0LL);
          int64_t mi = static_cast<int64_t>(0LL);
          while ((mi < nmodes)) {
            auto mbase = (modes_ptr + (mi * static_cast<int64_t>(68LL)));
            auto mtype = ben::ffi_read_u32(mbase, static_cast<int64_t>(32LL));
            if (((mtype & static_cast<int64_t>(8LL)) != static_cast<int64_t>(0LL))) {
              best_idx = mi;
              break;
            }
            mi += static_cast<int64_t>(1LL);
          }
          auto best_src = (modes_ptr + (best_idx * static_cast<int64_t>(68LL)));
          mode_ptr = ben::ffi_alloc(static_cast<int64_t>(68LL));
          ben::ffi_memcpy(mode_ptr, best_src, static_cast<int64_t>(68LL));
          mode_w = drm_backend___drm_read_u16(mode_ptr, static_cast<int64_t>(4LL));
          mode_h = drm_backend___drm_read_u16(mode_ptr, static_cast<int64_t>(14LL));
          mode_vr = ben::ffi_read_u32(mode_ptr, static_cast<int64_t>(24LL));
          if ((mode_vr <= static_cast<int64_t>(0LL))) {
            mode_vr = static_cast<int64_t>(60LL);
          }
          mode_name = ben::ffi_read_cstr((mode_ptr + static_cast<int64_t>(36LL)));
          auto ctype = ben::ffi_read_u32(conn, static_cast<int64_t>(8LL));
          auto ctype_id = ben::ffi_read_u32(conn, static_cast<int64_t>(12LL));
          conn_name = (ben::to_str(drm_backend___drm_connector_type_name(ctype)) + ben::String("-") + ben::to_str(ctype_id));
          conn_id = cid;
          crtc_id = drm_backend___drm_find_crtc(lib, fd, res_ptr, conn);
        }
        (void)(ben::ffi_call1(lib.fn_free_connector, conn));
      }
      i += static_cast<int64_t>(1LL);
    }
    (void)(ben::ffi_call1(lib.fn_free_resources, res_ptr));
  }
  BEN_TRACE_LINE(361);
  if ((((((conn_id == static_cast<int64_t>(0LL)) || (crtc_id == static_cast<int64_t>(0LL))) || (mode_ptr == static_cast<int64_t>(0LL))) || (mode_w <= static_cast<int64_t>(0LL))) || (mode_h <= static_cast<int64_t>(0LL)))) {
    ben::print((ben::String("ERROR arbor-ben/drm: no connected KMS connector/CRTC found on ") + ben::to_str(path)));
    {
      if ((mode_ptr != static_cast<int64_t>(0LL))) {
        ben::ffi_free(mode_ptr);
      }
      (void)(ben::ffi_call1(lib.fn_close, fd));
    }
    return out;
  }
  BEN_TRACE_LINE(369);
  auto b0 = drm_backend___drm_create_dumb_buf(lib, fd, mode_w, mode_h);
  BEN_TRACE_LINE(370);
  auto b1 = drm_backend___drm_create_dumb_buf(lib, fd, mode_w, mode_h);
  BEN_TRACE_LINE(371);
  if (((b0.fb_id == static_cast<int64_t>(0LL)) || (b1.fb_id == static_cast<int64_t>(0LL)))) {
    ben::print((ben::String("ERROR arbor-ben/drm: failed to allocate double-buffered dumb buffers (") + ben::to_str(mode_w) + ben::String("x") + ben::to_str(mode_h) + ben::String(")")));
    drm_backend___drm_destroy_dumb_buf(lib, fd, b0);
    drm_backend___drm_destroy_dumb_buf(lib, fd, b1);
    {
      ben::ffi_free(mode_ptr);
      (void)(ben::ffi_call1(lib.fn_close, fd));
    }
    return out;
  }
  BEN_TRACE_LINE(380);
  auto conn_id_ptr = [&]() { auto p = ben::ffi_alloc(static_cast<int64_t>(8LL));
ben::ffi_write_i32(p, static_cast<int64_t>(0LL), conn_id);
return p;
}();
  BEN_TRACE_LINE(384);
  auto clip_ptr = [&]() { auto p = ben::ffi_alloc(static_cast<int64_t>(8LL));
drm_backend___drm_write_u16(p, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL));
drm_backend___drm_write_u16(p, static_cast<int64_t>(2LL), static_cast<int64_t>(0LL));
drm_backend___drm_write_u16(p, static_cast<int64_t>(4LL), mode_w);
drm_backend___drm_write_u16(p, static_cast<int64_t>(6LL), mode_h);
return p;
}();
  BEN_TRACE_LINE(393);
  auto rc_set = [&]() { return drm_backend___drm_i32_sext(ben::ffi_call8(lib.fn_set_crtc, fd, crtc_id, b0.fb_id, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), conn_id_ptr, static_cast<int64_t>(1LL), mode_ptr));
}();
  BEN_TRACE_LINE(395);
  if ((rc_set != static_cast<int64_t>(0LL))) {
    ben::print((ben::String("ERROR arbor-ben/drm: drmModeSetCrtc failed (rc=") + ben::to_str(rc_set) + ben::String(") on ") + ben::to_str(conn_name) + ben::String(" crtc=") + ben::to_str(crtc_id)));
    drm_backend___drm_destroy_dumb_buf(lib, fd, b0);
    drm_backend___drm_destroy_dumb_buf(lib, fd, b1);
    {
      ben::ffi_free(mode_ptr);
      ben::ffi_free(conn_id_ptr);
      ben::ffi_free(clip_ptr);
      (void)(ben::ffi_call1(lib.fn_close, fd));
    }
    return out;
  }
  BEN_TRACE_LINE(406);
  if ((lib.fn_dirty_fb != static_cast<int64_t>(0LL))) {
    {
      (void)(ben::ffi_call4(lib.fn_dirty_fb, fd, b0.fb_id, clip_ptr, static_cast<int64_t>(1LL)));
    }
  }
  BEN_TRACE_LINE(410);
  ben::print((ben::String("INFO arbor-ben/drm: KMS active on ") + ben::to_str(path) + ben::String(" (") + ben::to_str(conn_name) + ben::String(", crtc=") + ben::to_str(crtc_id) + ben::String(", mode=") + ben::to_str(mode_name) + ben::String(" ") + ben::to_str(mode_w) + ben::String("x") + ben::to_str(mode_h) + ben::String("@") + ben::to_str(mode_vr) + ben::String("Hz, double-buffered pitch=") + ben::to_str(b0.pitch) + ben::String(")")));
  BEN_TRACE_LINE(412);
  return DrmBackend{true, ben::move(fd), ben::move(path), conn_id, ben::move(conn_name), crtc_id, mode_w, mode_h, mode_vr, ben::move(mode_name), mode_ptr, ben::move(conn_id_ptr), ben::move(clip_ptr), ben::move(b0), ben::move(b1), static_cast<int64_t>(0LL), ben::move(lib)};
}

bool drm_backend__drm_present(DrmBackend& drm, int64_t src_pixels, int64_t src_w, int64_t src_h) {
  BEN_TRACE_FN("drm_backend__drm_present", "src/drm_backend.ben", 433);
  BEN_TRACE_LINE(434);
  if (((((!drm.active) || (src_pixels == static_cast<int64_t>(0LL))) || (src_w <= static_cast<int64_t>(0LL))) || (src_h <= static_cast<int64_t>(0LL)))) {
    return false;
  }
  BEN_TRACE_LINE(436);
  auto next_idx = (static_cast<int64_t>(1LL) - drm.front_idx);
  BEN_TRACE_LINE(437);
  auto dst = drm.buf0;
  BEN_TRACE_LINE(438);
  if ((next_idx == static_cast<int64_t>(1LL))) {
    dst = drm.buf1;
  }
  BEN_TRACE_LINE(440);
  if (((dst.map_ptr == static_cast<int64_t>(0LL)) || (dst.fb_id == static_cast<int64_t>(0LL)))) {
    return false;
  }
  BEN_TRACE_LINE(443);
  {
    if ((((src_w == drm.width) && (src_h == drm.height)) && (dst.pitch == (drm.width * static_cast<int64_t>(4LL))))) {
      ben::ffi_memcpy(dst.map_ptr, src_pixels, (drm.height * dst.pitch));
    } else {
      auto copy_w = src_w;
      if ((copy_w > drm.width)) {
        copy_w = drm.width;
      }
      auto copy_h = src_h;
      if ((copy_h > drm.height)) {
        copy_h = drm.height;
      }
      auto row_bytes = (copy_w * static_cast<int64_t>(4LL));
      auto src_stride = (src_w * static_cast<int64_t>(4LL));
      int64_t y = static_cast<int64_t>(0LL);
      while ((y < copy_h)) {
        ben::ffi_memcpy((dst.map_ptr + (y * dst.pitch)), (src_pixels + (y * src_stride)), row_bytes);
        y += static_cast<int64_t>(1LL);
      }
    }
    auto rc = drm_backend___drm_i32_sext(ben::ffi_call8(drm.lib.fn_set_crtc, drm.fd, drm.crtc_id, dst.fb_id, static_cast<int64_t>(0LL), static_cast<int64_t>(0LL), drm.conn_id_ptr, static_cast<int64_t>(1LL), drm.mode_ptr));
    if ((drm.lib.fn_dirty_fb != static_cast<int64_t>(0LL))) {
      (void)(ben::ffi_call4(drm.lib.fn_dirty_fb, drm.fd, dst.fb_id, drm.clip_ptr, static_cast<int64_t>(1LL)));
    }
    if ((rc == static_cast<int64_t>(0LL))) {
      drm.front_idx = next_idx;
      return true;
    }
  }
  BEN_TRACE_LINE(466);
  return false;
}

void drm_backend__drm_shutdown(DrmBackend& drm) {
  BEN_TRACE_FN("drm_backend__drm_shutdown", "src/drm_backend.ben", 469);
  BEN_TRACE_LINE(470);
  if ((!drm.active)) {
    return;
  }
  BEN_TRACE_LINE(472);
  drm_backend___drm_destroy_dumb_buf(drm.lib, drm.fd, drm.buf0);
  BEN_TRACE_LINE(473);
  drm_backend___drm_destroy_dumb_buf(drm.lib, drm.fd, drm.buf1);
  BEN_TRACE_LINE(474);
  {
    if ((drm.mode_ptr != static_cast<int64_t>(0LL))) {
      ben::ffi_free(drm.mode_ptr);
    }
    if ((drm.conn_id_ptr != static_cast<int64_t>(0LL))) {
      ben::ffi_free(drm.conn_id_ptr);
    }
    if ((drm.clip_ptr != static_cast<int64_t>(0LL))) {
      ben::ffi_free(drm.clip_ptr);
    }
    if ((drm.fd >= static_cast<int64_t>(0LL))) {
      (void)(ben::ffi_call1(drm.lib.fn_close, drm.fd));
    }
  }
  BEN_TRACE_LINE(483);
  drm.active = false;
  BEN_TRACE_LINE(484);
  drm.fd = (-static_cast<int64_t>(1LL));
  BEN_TRACE_LINE(485);
  drm.mode_ptr = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(486);
  drm.conn_id_ptr = static_cast<int64_t>(0LL);
  BEN_TRACE_LINE(487);
  drm.clip_ptr = static_cast<int64_t>(0LL);
}

