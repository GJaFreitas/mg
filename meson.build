project('multi threaded grep', 'c', version: '0.0.1',
  default_options: [
    'warning_level=2',
    'buildtype=debug'
  ]
)

cc = meson.get_compiler('c')
ignore_override_warnings = cc.get_supported_arguments([
    '-Wno-override-init',         # GCC
    '-Wno-initializer-overrides'  # Clang
])
add_project_arguments(ignore_override_warnings, language: 'c')

# ── Dependencies and linker flags ─────────────────────────────────────



# ── Sources and includes ──────────────────────────────────────────────

inc_dirs = include_directories(
  'third_party',
  'src/base',
  'src/linux',
  'src/linux/base',
  'src/mg',
)

base_srcs = files(
  'src/base/base_arena.c',
  'src/base/base_core.c',
  'src/base/base_entry_point.c',
  'src/base/base_file.c',
  'src/base/base_heap.c',
  'src/base/base_log.c',
  'src/base/base_math.c',
  'src/base/base_str.c',
  'src/base/base_thread.c',
  'src/base/base_thread_ctx.c',
  'src/base/base_vec.c',
  'src/base/base_program_ctx.c',
)

linux_srcs = files(
  'src/linux/base/linux_base.c',
)

host_sources = files(
  'src/mg/entry_point.c',
  'src/mg/patterns.c',
  'src/mg/mg.c',
  'src/mg/pattern_matching.c',
)

# ── Executable ────────────────────────────────────────────────────────

executable('mg',
  [base_srcs, linux_srcs, host_sources],
  include_directories: [inc_dirs],
  dependencies: [],
  install: true,
  install_dir: 'my/special/dir',
)
