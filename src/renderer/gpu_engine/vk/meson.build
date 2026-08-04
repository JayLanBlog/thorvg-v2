source_file = [
    'tvgVkDevice.h',
    'tvgVkDevice.cpp',
    'tvgVkRenderer.h',
    'tvgVkRenderer.cpp',
    'tvgVkShaderSrc.h',
    'tvgVkShaderSrcGenerated.h',
]

# Try pkg-config first, fallback to manual Vulkan SDK path
vk_dep = dependency('vulkan', required: false)

if not vk_dep.found()
    vk_sdk_dir = 'D:/LenovoSoftstore/Install/VulkanSDK/1.3.283.0'
    vk_lib = meson.get_compiler('cpp').find_library('vulkan-1', dirs: vk_sdk_dir / 'Lib')
    vk_dep = declare_dependency(
        include_directories: include_directories(vk_sdk_dir / 'Include'),
        dependencies: vk_lib,
    )
endif

engine_dep += [declare_dependency(
    dependencies        : vk_dep,
    include_directories : include_directories('.', '../gpu', '../..', '../../../common'),
    sources : source_file
)]

# 骨架测试 (手动执行，不自动运行)
test_vk_skeleton = executable('test_vk_skeleton',
    'test_vk_skeleton.cpp',
    'tvgVkDevice.cpp',
    dependencies: [vk_dep],
    include_directories: include_directories('.', '../gpu', '../..', '../../../common'),
    build_by_default: false
)
