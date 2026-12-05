# Loading

`games/iw6/src/components/gpu_uploads.cpp`, `games/iw6/src/components/fast_files.cpp`,
`games/iw6/src/components/apex.cpp` and `games/iw6/src/components/loading_screen.cpp` remove the PC loading stalls and
accelerate asset decompression, hashing, shader creation and renderer re-initialisation.

- **`RB_ProcessShaderUploads` (`0x140695CC0`) stalls on a D3D11 event query and `Sleep(10)` loop** (`0x140695E2D` to
  `0x140695F50`, `rb_process_shader_uploads_query_wait`) per uploaded techset batch while `DB_SyncShaders`
  (`0x140368510`) waits on the render thread. Skipping that span drops techset upload time from 10–19 s to ~1–2 ms.
- **`ImageCopyUpload` (`0x14062ECA0`) issues a leftover console GPU fence query** (`0x14062EF45` to `0x14062EFE7`,
  `image_copy_upload_gpu_fence`) that `ImageGpuQueryWait` (`0x14062FE80`) later spins on. On PC D3D11
  `UpdateSubresource` copies synchronously and COM reference counting governs buffer lifetime, so skipping the fence
  removes 7–13 s of texture upload stalls.
- **The remote loading-screen render loop starves texture flushes once the frontend frame cap is removed.** While
  `r_remote_screen_update_nesting` (`0x14801C194`) is non-zero, `RB_RenderThread` loops on `SCR_UpdateScreen`
  (`0x140676CE5`) and `DB_WakeStream` (`0x14036F310` at `0x140676CEF`) under critical section 43. With
  `scr_update_screen_frontend_throttle` patched out, the loop runs unconstrained and starves the database thread's
  `ImageFlushWait` (`0x14062FDD0`). Throttling `rb_remote_screen_update_screen` to 16 ms and sleeping 1 ms at
  `rb_remote_screen_update_wake_stream` (where critical section 43 is unlocked) lets image flushes finish in ~0.3 s
  instead of 7–15 s.
- **`db_inflate*` is stock zlib 1.1.4 with three IW6 quirks.** `db_inflateInit2_` (`0x140697CD0`), `db_inflate`
  (`0x140697820`) and `db_inflateEnd` (`0x140697C70`) operate on an `0x58`-byte `ZStream`. IW6 copies `adler` (`+0x4C`)
  into `reserved` (`+0x50`) because `inflate_blocks_reset` resets `adler` to 1 on `Z_STREAM_END`; accepts
  `next_out == nullptr` to discard decompressed bytes while still updating the Adler-32 checksum; and returns `Z_OK`
  instead of `Z_BUF_ERROR` when no progress is made unless `flush == Z_FINISH`. `db_inflateInit2_` is also called
  repeatedly on the same `ZStream` without `db_inflateEnd` during `imagefile*.pak` streaming.
- **`DB_ReadXFile` (`0x140342260`) is the only caller of the virtualised `DB_AuthLoad_Inflate` (`0x140341340`).**
  Loaders such as `Load_XStringCustom` (`0x14036D190`) read one byte at a time, producing ~2 million virtualised calls
  per map on `g_load.stream` (`0x1420486F8`). Buffering `image_copy == 0` reads in 128 KiB chunks—reset when
  `db_inflateInit2_` starts `g_load.stream` (both `DB_InflateInit` and `DB_InflateInitForceNoSecure` reach it) and on
  `image_copy != 0` reads—cuts those transitions by ~200x while preserving every signature and SHA-256 check inside
  `DB_AuthLoad_Inflate`.
- **Fastfile auth blocks hash through LibTomCrypt `sha256_process` (`0x140721610`) and `sha256_compress`
  (`0x1407218C0`).** `Sha256State` is `0x70` bytes (bit `length` at `+0x00`, `state[8]` at `+0x08`, `curlen` at `+0x28`,
  `buf[64]` at `+0x2C`), and `sha256_process` returns `16` when `curlen > 64`. Replacing `sha256_compress` with a
  SHA-NI (`sha` and `sse4.1`) path when supported accelerates 8 KiB block verification bit-identically.
- **D3D11 shader compilation can run in parallel inside `DB_LoadXFile` (`0x140341980`, three arguments).**
  `R_CreateDevice` (`0x1406312B0`) creates `dx_device` with `Flags = 0x80` (not single-threaded), so
  `ID3D11Device::Create{Vertex,Hull,Domain,Pixel}Shader` is thread-safe. Each `R_Create*Shader` (`0x14063CE40`,
  `0x14063CD50`, `0x14063CCF0`, `0x14063CDB0`) has a single caller (`Load_Material*Shader`), which streams the header
  into temporary memory and the bytecode into permanent stream 3, calls `R_Create*Shader`, and immediately links the
  asset through `DB_LinkXAssetEntry1` (`0x140365EC0`, types 7–10). `DB_LinkXAssetEntry1` copies kept shaders into their
  permanent pool entry (writing the permanent pointer to `*asset`, or `nullptr` for duplicates) with null init/move
  callbacks and null-safe release callbacks, so workers can compile kept shaders off-thread and drain before
  `DB_LoadXFile` returns.
- **APEX Core tears down its CUDA/PhysX SDK device on every map load even though `dx_device` survives.** `R_Shutdown`
  (`0x140634280`, with `destroy_window` in `edi` at `0x14063429F`) calls `apex_shutdown` (`0x1401A4FB0`) ->
  `apex_core_shutdown` (`0x1401A4A10`), which destroys `qword_140D8B888` (vtable `+0xD8`) and the sampler
  `qword_140D8B868`, forcing `apex_core_init` (`0x1401A4C90`) to rebuild them for ~275–470 ms on every map change.
  When `destroy_window == 0` and `dx_device` is unchanged, releasing only the 32 per-level instance slots
  (`0x140D8B270`, stride `0x30`, active bitmask `0x140D8B878`, active count `0x140D8B870`, vtable `+0xF8`) and
  clearing the material cache (`0x140191A30`) cuts `APEX_Init` to ~15 ms while keeping full teardown on `vid_restart`
  (`destroy_window != 0`) and process exit.
