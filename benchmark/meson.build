# ThorVG GPU Benchmark - VK vs GL vs SW
project('thorvg-benchmark', 'cpp',
    default_options: ['buildtype=release', 'optimization=3', 'default_library=static'])

# ThorVG
thorvg_inc = include_directories('../inc')
thorvg_lib = meson.get_compiler('cpp').find_library('thorvg-1',
    dirs: meson.current_source_dir() + '/../build_glvk/src')

# SDL2
sdl2_inc = include_directories('C:/Users/86178/SDL2/include')
sdl2_lib = meson.get_compiler('cpp').find_library('SDL2',
    dirs: 'C:/Users/86178/SDL2/lib/x64')

# Vulkan (link only, VkCanvas manages internally)
vk_sdk_dir = 'D:/LenovoSoftstore/Install/VulkanSDK/1.3.283.0'
vk_lib = meson.get_compiler('cpp').find_library('vulkan-1',
    dirs: vk_sdk_dir + '/Lib')

# OpenGL (for glFinish sync)
opengl32_lib = meson.get_compiler('cpp').find_library('opengl32')

# Benchmark executable
benchmark_exe = executable('thorvg_benchmark', 'benchmark.cpp',
    include_directories: [thorvg_inc, sdl2_inc],
    dependencies: [thorvg_lib, sdl2_lib, opengl32_lib],
    cpp_args: ['-DSDL_MAIN_HANDLED', '-DTHORVG_GL_ENGINE_SUPPORT'],
    install: false)

# VK Live Viewer executable
viewer_exe = executable('vk_viewer', 'vk_viewer.cpp',
    include_directories: [thorvg_inc, sdl2_inc],
    dependencies: [thorvg_lib, sdl2_lib, vk_lib, opengl32_lib],
    cpp_args: ['-DSDL_MAIN_HANDLED'],
    install: false)