@echo off
cd /d "%~dp0..\.."
if exist build_vk_test rmdir /s /q build_vk_test
call python -m mesonbuild.mesonmain setup build_vk_test --wipe -Dengines=cpu,wg 2>&1
