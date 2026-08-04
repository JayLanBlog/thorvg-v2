source_file = [
    'tvgWgBindGroups.h',
    'tvgWgCommon.h',
    'tvgWgCompositor.h',
    'tvgWgGeometry.h',
    'tvgWgPipelines.h',
    'tvgWgRenderData.h',
    'tvgWgRenderer.h',
    'tvgWgRenderTarget.h',
    'tvgWgRenderTask.h',
    'tvgWgShaderSrc.h',
    'tvgWgShaderTypes.h',
    'tvgWgTextureMgr.h',
    'tvgWgTessellator.h',
    'tvgWgBindGroups.cpp',
    'tvgWgCommon.cpp',
    'tvgWgCompositor.cpp',
    'tvgWgGeometry.cpp',
    'tvgWgPipelines.cpp',
    'tvgWgRenderData.cpp',
    'tvgWgRenderer.cpp',
    'tvgWgRenderTarget.cpp',
    'tvgWgRenderTask.cpp',
    'tvgWgShaderSrc.cpp',
    'tvgWgShaderTypes.cpp',
    'tvgWgTextureMgr.cpp',
    'tvgWgTessellator.cpp'
]

# dawn backend sources
dawn_src = [
    '../dawn/tvgDawnDevice.h',
    '../dawn/tvgDawnDevice.cpp',
    '../dawn/tvgDawnContext.h',
    '../dawn/tvgDawnContext.cpp',
]

wgpu_dep = []
if host_machine.system() != 'emscripten'
    wgpu_native = dependency('wgpu_native', required: false)
    if not wgpu_native.found()
        wgpu_path = get_option('wgpu_native_path')
        if wgpu_path == ''
             # auto-detect: try common locations
             fs = import('fs')
             wgpu_path = 'C:/Users/86178/AppData/Local/Temp/wgpu-native/extracted'
             if not fs.is_dir(wgpu_path)
                 wgpu_path = ''
             endif
         endif
        if wgpu_path != ''
            wgpu_inc = include_directories(wgpu_path / 'include')
            wgpu_lib = meson.get_compiler('cpp').find_library('wgpu_native', dirs: wgpu_path / 'lib', required: false)
            if wgpu_lib.found()
                wgpu_native = declare_dependency(dependencies: wgpu_lib, include_directories: wgpu_inc)
            endif
        endif
    endif
    if host_machine.system() == 'windows'
        wgpu_dep = [wgpu_native, meson.get_compiler('cpp').find_library('ws2_32'), meson.get_compiler('cpp').find_library('ntdll'), meson.get_compiler('cpp').find_library('userenv')]
    else
        wgpu_dep = wgpu_native
    endif
else
    wgpu_dep = []
endif

engine_dep += [declare_dependency(
    dependencies        : wgpu_dep,
    include_directories : include_directories('.', '../gpu', '../dawn'),
    sources : source_file + dawn_src
)]
