# TCD-Graphics-TheUnboundedWorld
Final project 2026 for Computer Graphics Trinity. On the topic of "The Unbounded World"

```
TCD-Graphics-TheUnboundedWorld
├─ CmakeLists.txt
├─ README.md
├─ assets
│  ├─ models
│  │  ├─ README.md
│  │  └─ bot
│  │     ├─ bot.bin
│  │     └─ bot.gltf
│  └─ textures
├─ external
│  ├─ CMakeLists.txt
│  ├─ glad-3.3
│  │  ├─ CMakeLists.txt
│  │  ├─ include
│  │  │  ├─ KHR
│  │  │  │  └─ khrplatform.h
│  │  │  └─ glad
│  │  │     └─ gl.h
│  │  └─ src
│  │     └─ gl.c
│  ├─ glfw-3.1.2
│  │  ├─ CMake
│  │  │  ├─ MacOSXBundleInfo.plist.in
│  │  │  ├─ amd64-mingw32msvc.cmake
│  │  │  ├─ i586-mingw32msvc.cmake
│  │  │  ├─ i686-pc-mingw32.cmake
│  │  │  ├─ i686-w64-mingw32.cmake
│  │  │  ├─ modules
│  │  │  │  ├─ FindEGL.cmake
│  │  │  │  ├─ FindGLESv1.cmake
│  │  │  │  ├─ FindGLESv2.cmake
│  │  │  │  ├─ FindMir.cmake
│  │  │  │  ├─ FindWayland.cmake
│  │  │  │  └─ FindXKBCommon.cmake
│  │  │  └─ x86_64-w64-mingw32.cmake
│  │  ├─ CMakeLists.txt
│  │  ├─ COPYING.txt
│  │  ├─ README.md
│  │  ├─ cmake_uninstall.cmake.in
│  │  ├─ deps
│  │  │  ├─ EGL
│  │  │  │  └─ eglext.h
│  │  │  ├─ GL
│  │  │  │  ├─ glext.h
│  │  │  │  ├─ glxext.h
│  │  │  │  └─ wglext.h
│  │  │  ├─ KHR
│  │  │  │  └─ khrplatform.h
│  │  │  ├─ getopt.c
│  │  │  ├─ getopt.h
│  │  │  ├─ glad
│  │  │  │  └─ glad.h
│  │  │  ├─ glad.c
│  │  │  ├─ linmath.h
│  │  │  ├─ tinycthread.c
│  │  │  └─ tinycthread.h
│  │  ├─ docs
│  │  │  ├─ CMakeLists.txt
│  │  │  ├─ Doxyfile.in
│  │  │  ├─ DoxygenLayout.xml
│  │  │  ├─ build.dox
│  │  │  ├─ compat.dox
│  │  │  ├─ compile.dox
│  │  │  ├─ context.dox
│  │  │  ├─ extra.css
│  │  │  ├─ extra.less
│  │  │  ├─ footer.html
│  │  │  ├─ header.html
│  │  │  ├─ html
│  │  │  │  ├─ annotated.html
│  │  │  │  ├─ bc_s.png
│  │  │  │  ├─ bdwn.png
│  │  │  │  ├─ bug.html
│  │  │  │  ├─ build.html
│  │  │  │  ├─ build_8dox.html
│  │  │  │  ├─ classes.html
│  │  │  │  ├─ closed.png
│  │  │  │  ├─ compat.html
│  │  │  │  ├─ compat_8dox.html
│  │  │  │  ├─ compile.html
│  │  │  │  ├─ compile_8dox.html
│  │  │  │  ├─ context.html
│  │  │  │  ├─ context_8dox.html
│  │  │  │  ├─ dir_1f77a3d08e1c0316fce488cb6c92b6b9.html
│  │  │  │  ├─ dir_245a62bb4fd08af31b5a80f0986d2d96.html
│  │  │  │  ├─ dir_7c13f3ba402334eef4501b19a9dd996c.html
│  │  │  │  ├─ doxygen.css
│  │  │  │  ├─ doxygen.png
│  │  │  │  ├─ dynsections.js
│  │  │  │  ├─ extra.css
│  │  │  │  ├─ files.html
│  │  │  │  ├─ ftv2blank.png
│  │  │  │  ├─ ftv2doc.png
│  │  │  │  ├─ ftv2folderclosed.png
│  │  │  │  ├─ ftv2folderopen.png
│  │  │  │  ├─ ftv2lastnode.png
│  │  │  │  ├─ ftv2link.png
│  │  │  │  ├─ ftv2mlastnode.png
│  │  │  │  ├─ ftv2mnode.png
│  │  │  │  ├─ ftv2node.png
│  │  │  │  ├─ ftv2plastnode.png
│  │  │  │  ├─ ftv2pnode.png
│  │  │  │  ├─ ftv2splitbar.png
│  │  │  │  ├─ ftv2vertline.png
│  │  │  │  ├─ functions.html
│  │  │  │  ├─ functions_vars.html
│  │  │  │  ├─ glfw3_8h.html
│  │  │  │  ├─ glfw3_8h_source.html
│  │  │  │  ├─ glfw3native_8h.html
│  │  │  │  ├─ glfw3native_8h_source.html
│  │  │  │  ├─ globals.html
│  │  │  │  ├─ globals_b.html
│  │  │  │  ├─ globals_c.html
│  │  │  │  ├─ globals_d.html
│  │  │  │  ├─ globals_defs.html
│  │  │  │  ├─ globals_defs_b.html
│  │  │  │  ├─ globals_defs_c.html
│  │  │  │  ├─ globals_defs_d.html
│  │  │  │  ├─ globals_defs_f.html
│  │  │  │  ├─ globals_defs_g.html
│  │  │  │  ├─ globals_defs_h.html
│  │  │  │  ├─ globals_defs_i.html
│  │  │  │  ├─ globals_defs_j.html
│  │  │  │  ├─ globals_defs_k.html
│  │  │  │  ├─ globals_defs_l.html
│  │  │  │  ├─ globals_defs_m.html
│  │  │  │  ├─ globals_defs_n.html
│  │  │  │  ├─ globals_defs_o.html
│  │  │  │  ├─ globals_defs_p.html
│  │  │  │  ├─ globals_defs_r.html
│  │  │  │  ├─ globals_defs_s.html
│  │  │  │  ├─ globals_defs_v.html
│  │  │  │  ├─ globals_e.html
│  │  │  │  ├─ globals_f.html
│  │  │  │  ├─ globals_func.html
│  │  │  │  ├─ globals_g.html
│  │  │  │  ├─ globals_h.html
│  │  │  │  ├─ globals_i.html
│  │  │  │  ├─ globals_j.html
│  │  │  │  ├─ globals_k.html
│  │  │  │  ├─ globals_l.html
│  │  │  │  ├─ globals_m.html
│  │  │  │  ├─ globals_n.html
│  │  │  │  ├─ globals_o.html
│  │  │  │  ├─ globals_p.html
│  │  │  │  ├─ globals_r.html
│  │  │  │  ├─ globals_s.html
│  │  │  │  ├─ globals_t.html
│  │  │  │  ├─ globals_type.html
│  │  │  │  ├─ globals_v.html
│  │  │  │  ├─ globals_w.html
│  │  │  │  ├─ group__buttons.html
│  │  │  │  ├─ group__context.html
│  │  │  │  ├─ group__errors.html
│  │  │  │  ├─ group__init.html
│  │  │  │  ├─ group__input.html
│  │  │  │  ├─ group__joysticks.html
│  │  │  │  ├─ group__keys.html
│  │  │  │  ├─ group__mods.html
│  │  │  │  ├─ group__monitor.html
│  │  │  │  ├─ group__native.html
│  │  │  │  ├─ group__shapes.html
│  │  │  │  ├─ group__window.html
│  │  │  │  ├─ index.html
│  │  │  │  ├─ input.html
│  │  │  │  ├─ input_8dox.html
│  │  │  │  ├─ intro.html
│  │  │  │  ├─ intro_8dox.html
│  │  │  │  ├─ jquery.js
│  │  │  │  ├─ main_8dox.html
│  │  │  │  ├─ modules.html
│  │  │  │  ├─ monitor.html
│  │  │  │  ├─ monitor_8dox.html
│  │  │  │  ├─ moving.html
│  │  │  │  ├─ moving_8dox.html
│  │  │  │  ├─ nav_f.png
│  │  │  │  ├─ nav_g.png
│  │  │  │  ├─ nav_h.png
│  │  │  │  ├─ news.html
│  │  │  │  ├─ news_8dox.html
│  │  │  │  ├─ open.png
│  │  │  │  ├─ pages.html
│  │  │  │  ├─ quick.html
│  │  │  │  ├─ quick_8dox.html
│  │  │  │  ├─ rift.html
│  │  │  │  ├─ rift_8dox.html
│  │  │  │  ├─ search
│  │  │  │  │  ├─ all_0.html
│  │  │  │  │  ├─ all_0.js
│  │  │  │  │  ├─ all_1.html
│  │  │  │  │  ├─ all_1.js
│  │  │  │  │  ├─ all_2.html
│  │  │  │  │  ├─ all_2.js
│  │  │  │  │  ├─ all_3.html
│  │  │  │  │  ├─ all_3.js
│  │  │  │  │  ├─ all_4.html
│  │  │  │  │  ├─ all_4.js
│  │  │  │  │  ├─ all_5.html
│  │  │  │  │  ├─ all_5.js
│  │  │  │  │  ├─ all_6.html
│  │  │  │  │  ├─ all_6.js
│  │  │  │  │  ├─ all_7.html
│  │  │  │  │  ├─ all_7.js
│  │  │  │  │  ├─ all_8.html
│  │  │  │  │  ├─ all_8.js
│  │  │  │  │  ├─ all_9.html
│  │  │  │  │  ├─ all_9.js
│  │  │  │  │  ├─ all_a.html
│  │  │  │  │  ├─ all_a.js
│  │  │  │  │  ├─ all_b.html
│  │  │  │  │  ├─ all_b.js
│  │  │  │  │  ├─ all_c.html
│  │  │  │  │  ├─ all_c.js
│  │  │  │  │  ├─ all_d.html
│  │  │  │  │  ├─ all_d.js
│  │  │  │  │  ├─ all_e.html
│  │  │  │  │  ├─ all_e.js
│  │  │  │  │  ├─ all_f.html
│  │  │  │  │  ├─ all_f.js
│  │  │  │  │  ├─ classes_0.html
│  │  │  │  │  ├─ classes_0.js
│  │  │  │  │  ├─ close.png
│  │  │  │  │  ├─ defines_0.html
│  │  │  │  │  ├─ defines_0.js
│  │  │  │  │  ├─ files_0.html
│  │  │  │  │  ├─ files_0.js
│  │  │  │  │  ├─ files_1.html
│  │  │  │  │  ├─ files_1.js
│  │  │  │  │  ├─ files_2.html
│  │  │  │  │  ├─ files_2.js
│  │  │  │  │  ├─ files_3.html
│  │  │  │  │  ├─ files_3.js
│  │  │  │  │  ├─ files_4.html
│  │  │  │  │  ├─ files_4.js
│  │  │  │  │  ├─ files_5.html
│  │  │  │  │  ├─ files_5.js
│  │  │  │  │  ├─ files_6.html
│  │  │  │  │  ├─ files_6.js
│  │  │  │  │  ├─ files_7.html
│  │  │  │  │  ├─ files_7.js
│  │  │  │  │  ├─ files_8.html
│  │  │  │  │  ├─ files_8.js
│  │  │  │  │  ├─ functions_0.html
│  │  │  │  │  ├─ functions_0.js
│  │  │  │  │  ├─ groups_0.html
│  │  │  │  │  ├─ groups_0.js
│  │  │  │  │  ├─ groups_1.html
│  │  │  │  │  ├─ groups_1.js
│  │  │  │  │  ├─ groups_2.html
│  │  │  │  │  ├─ groups_2.js
│  │  │  │  │  ├─ groups_3.html
│  │  │  │  │  ├─ groups_3.js
│  │  │  │  │  ├─ groups_4.html
│  │  │  │  │  ├─ groups_4.js
│  │  │  │  │  ├─ groups_5.html
│  │  │  │  │  ├─ groups_5.js
│  │  │  │  │  ├─ groups_6.html
│  │  │  │  │  ├─ groups_6.js
│  │  │  │  │  ├─ groups_7.html
│  │  │  │  │  ├─ groups_7.js
│  │  │  │  │  ├─ groups_8.html
│  │  │  │  │  ├─ groups_8.js
│  │  │  │  │  ├─ mag_sel.png
│  │  │  │  │  ├─ nomatches.html
│  │  │  │  │  ├─ pages_0.html
│  │  │  │  │  ├─ pages_0.js
│  │  │  │  │  ├─ pages_1.html
│  │  │  │  │  ├─ pages_1.js
│  │  │  │  │  ├─ pages_2.html
│  │  │  │  │  ├─ pages_2.js
│  │  │  │  │  ├─ pages_3.html
│  │  │  │  │  ├─ pages_3.js
│  │  │  │  │  ├─ pages_4.html
│  │  │  │  │  ├─ pages_4.js
│  │  │  │  │  ├─ pages_5.html
│  │  │  │  │  ├─ pages_5.js
│  │  │  │  │  ├─ pages_6.html
│  │  │  │  │  ├─ pages_6.js
│  │  │  │  │  ├─ pages_7.html
│  │  │  │  │  ├─ pages_7.js
│  │  │  │  │  ├─ pages_8.html
│  │  │  │  │  ├─ pages_8.js
│  │  │  │  │  ├─ search.css
│  │  │  │  │  ├─ search.js
│  │  │  │  │  ├─ search_l.png
│  │  │  │  │  ├─ search_m.png
│  │  │  │  │  ├─ search_r.png
│  │  │  │  │  ├─ typedefs_0.html
│  │  │  │  │  ├─ typedefs_0.js
│  │  │  │  │  ├─ variables_0.html
│  │  │  │  │  ├─ variables_0.js
│  │  │  │  │  ├─ variables_1.html
│  │  │  │  │  ├─ variables_1.js
│  │  │  │  │  ├─ variables_2.html
│  │  │  │  │  ├─ variables_2.js
│  │  │  │  │  ├─ variables_3.html
│  │  │  │  │  ├─ variables_3.js
│  │  │  │  │  ├─ variables_4.html
│  │  │  │  │  ├─ variables_4.js
│  │  │  │  │  ├─ variables_5.html
│  │  │  │  │  ├─ variables_5.js
│  │  │  │  │  ├─ variables_6.html
│  │  │  │  │  └─ variables_6.js
│  │  │  │  ├─ spaces.svg
│  │  │  │  ├─ structGLFWgammaramp.html
│  │  │  │  ├─ structGLFWimage.html
│  │  │  │  ├─ structGLFWvidmode.html
│  │  │  │  ├─ sync_off.png
│  │  │  │  ├─ sync_on.png
│  │  │  │  ├─ tab_a.png
│  │  │  │  ├─ tab_b.png
│  │  │  │  ├─ tab_h.png
│  │  │  │  ├─ tab_s.png
│  │  │  │  ├─ tabs.css
│  │  │  │  ├─ window.html
│  │  │  │  └─ window_8dox.html
│  │  │  ├─ input.dox
│  │  │  ├─ internal.dox
│  │  │  ├─ intro.dox
│  │  │  ├─ main.dox
│  │  │  ├─ monitor.dox
│  │  │  ├─ moving.dox
│  │  │  ├─ news.dox
│  │  │  ├─ quick.dox
│  │  │  ├─ rift.dox
│  │  │  ├─ spaces.svg
│  │  │  └─ window.dox
│  │  ├─ examples
│  │  │  ├─ CMakeLists.txt
│  │  │  ├─ boing.c
│  │  │  ├─ gears.c
│  │  │  ├─ heightmap.c
│  │  │  ├─ particles.c
│  │  │  ├─ simple.c
│  │  │  ├─ splitview.c
│  │  │  └─ wave.c
│  │  ├─ include
│  │  │  └─ GLFW
│  │  │     ├─ glfw3.h
│  │  │     └─ glfw3native.h
│  │  ├─ src
│  │  │  ├─ CMakeLists.txt
│  │  │  ├─ cocoa_init.m
│  │  │  ├─ cocoa_monitor.m
│  │  │  ├─ cocoa_platform.h
│  │  │  ├─ cocoa_window.m
│  │  │  ├─ context.c
│  │  │  ├─ egl_context.c
│  │  │  ├─ egl_context.h
│  │  │  ├─ glfw3.pc.in
│  │  │  ├─ glfw3Config.cmake.in
│  │  │  ├─ glfw_config.h.in
│  │  │  ├─ glx_context.c
│  │  │  ├─ glx_context.h
│  │  │  ├─ init.c
│  │  │  ├─ input.c
│  │  │  ├─ internal.h
│  │  │  ├─ iokit_joystick.h
│  │  │  ├─ iokit_joystick.m
│  │  │  ├─ linux_joystick.c
│  │  │  ├─ linux_joystick.h
│  │  │  ├─ mach_time.c
│  │  │  ├─ mir_init.c
│  │  │  ├─ mir_monitor.c
│  │  │  ├─ mir_platform.h
│  │  │  ├─ mir_window.c
│  │  │  ├─ monitor.c
│  │  │  ├─ nsgl_context.h
│  │  │  ├─ nsgl_context.m
│  │  │  ├─ posix_time.c
│  │  │  ├─ posix_time.h
│  │  │  ├─ posix_tls.c
│  │  │  ├─ posix_tls.h
│  │  │  ├─ wgl_context.c
│  │  │  ├─ wgl_context.h
│  │  │  ├─ win32_init.c
│  │  │  ├─ win32_monitor.c
│  │  │  ├─ win32_platform.h
│  │  │  ├─ win32_time.c
│  │  │  ├─ win32_tls.c
│  │  │  ├─ win32_tls.h
│  │  │  ├─ win32_window.c
│  │  │  ├─ window.c
│  │  │  ├─ winmm_joystick.c
│  │  │  ├─ winmm_joystick.h
│  │  │  ├─ wl_init.c
│  │  │  ├─ wl_monitor.c
│  │  │  ├─ wl_platform.h
│  │  │  ├─ wl_window.c
│  │  │  ├─ x11_init.c
│  │  │  ├─ x11_monitor.c
│  │  │  ├─ x11_platform.h
│  │  │  ├─ x11_window.c
│  │  │  ├─ xkb_unicode.c
│  │  │  └─ xkb_unicode.h
│  │  └─ tests
│  │     ├─ CMakeLists.txt
│  │     ├─ clipboard.c
│  │     ├─ cursor.c
│  │     ├─ empty.c
│  │     ├─ events.c
│  │     ├─ gamma.c
│  │     ├─ glfwinfo.c
│  │     ├─ iconify.c
│  │     ├─ joysticks.c
│  │     ├─ monitors.c
│  │     ├─ msaa.c
│  │     ├─ reopen.c
│  │     ├─ sharing.c
│  │     ├─ tearing.c
│  │     ├─ threads.c
│  │     ├─ title.c
│  │     └─ windows.c
│  ├─ glm-0.9.7.1
│  │  ├─ CMakeLists.txt
│  │  ├─ cmake
│  │  │  ├─ glmBuildConfig.cmake.in
│  │  │  └─ glmConfig.cmake.in
│  │  ├─ copying.txt
│  │  ├─ doc
│  │  │  ├─ api
│  │  │  │  ├─ a00001.html
│  │  │  │  ├─ a00001_source.html
│  │  │  │  ├─ a00002.html
│  │  │  │  ├─ a00002_source.html
│  │  │  │  ├─ a00003.html
│  │  │  │  ├─ a00003_source.html
│  │  │  │  ├─ a00004.html
│  │  │  │  ├─ a00004_source.html
│  │  │  │  ├─ a00005.html
│  │  │  │  ├─ a00005_source.html
│  │  │  │  ├─ a00006.html
│  │  │  │  ├─ a00006_source.html
│  │  │  │  ├─ a00007.html
│  │  │  │  ├─ a00007_source.html
│  │  │  │  ├─ a00008.html
│  │  │  │  ├─ a00008_source.html
│  │  │  │  ├─ a00009.html
│  │  │  │  ├─ a00009_source.html
│  │  │  │  ├─ a00010.html
│  │  │  │  ├─ a00010_source.html
│  │  │  │  ├─ a00011.html
│  │  │  │  ├─ a00011_source.html
│  │  │  │  ├─ a00012.html
│  │  │  │  ├─ a00012_source.html
│  │  │  │  ├─ a00013.html
│  │  │  │  ├─ a00013_source.html
│  │  │  │  ├─ a00014.html
│  │  │  │  ├─ a00014_source.html
│  │  │  │  ├─ a00015.html
│  │  │  │  ├─ a00015_source.html
│  │  │  │  ├─ a00016.html
│  │  │  │  ├─ a00016_source.html
│  │  │  │  ├─ a00017.html
│  │  │  │  ├─ a00017_source.html
│  │  │  │  ├─ a00018.html
│  │  │  │  ├─ a00018_source.html
│  │  │  │  ├─ a00019.html
│  │  │  │  ├─ a00019_source.html
│  │  │  │  ├─ a00020.html
│  │  │  │  ├─ a00020_source.html
│  │  │  │  ├─ a00021.html
│  │  │  │  ├─ a00021_source.html
│  │  │  │  ├─ a00022.html
│  │  │  │  ├─ a00022_source.html
│  │  │  │  ├─ a00023_source.html
│  │  │  │  ├─ a00024.html
│  │  │  │  ├─ a00024_source.html
│  │  │  │  ├─ a00025.html
│  │  │  │  ├─ a00025_source.html
│  │  │  │  ├─ a00026.html
│  │  │  │  ├─ a00026_source.html
│  │  │  │  ├─ a00027.html
│  │  │  │  ├─ a00027_source.html
│  │  │  │  ├─ a00028.html
│  │  │  │  ├─ a00028_source.html
│  │  │  │  ├─ a00029.html
│  │  │  │  ├─ a00029_source.html
│  │  │  │  ├─ a00030.html
│  │  │  │  ├─ a00030_source.html
│  │  │  │  ├─ a00031.html
│  │  │  │  ├─ a00031_source.html
│  │  │  │  ├─ a00032.html
│  │  │  │  ├─ a00032_source.html
│  │  │  │  ├─ a00033.html
│  │  │  │  ├─ a00033_source.html
│  │  │  │  ├─ a00034.html
│  │  │  │  ├─ a00034_source.html
│  │  │  │  ├─ a00035.html
│  │  │  │  ├─ a00035_source.html
│  │  │  │  ├─ a00036.html
│  │  │  │  ├─ a00036_source.html
│  │  │  │  ├─ a00037.html
│  │  │  │  ├─ a00037_source.html
│  │  │  │  ├─ a00038.html
│  │  │  │  ├─ a00038_source.html
│  │  │  │  ├─ a00039.html
│  │  │  │  ├─ a00039_source.html
│  │  │  │  ├─ a00040.html
│  │  │  │  ├─ a00040_source.html
│  │  │  │  ├─ a00041.html
│  │  │  │  ├─ a00041_source.html
│  │  │  │  ├─ a00042.html
│  │  │  │  ├─ a00042_source.html
│  │  │  │  ├─ a00043.html
│  │  │  │  ├─ a00043_source.html
│  │  │  │  ├─ a00044.html
│  │  │  │  ├─ a00044_source.html
│  │  │  │  ├─ a00045.html
│  │  │  │  ├─ a00045_source.html
│  │  │  │  ├─ a00046.html
│  │  │  │  ├─ a00046_source.html
│  │  │  │  ├─ a00047.html
│  │  │  │  ├─ a00047_source.html
│  │  │  │  ├─ a00048.html
│  │  │  │  ├─ a00048_source.html
│  │  │  │  ├─ a00049.html
│  │  │  │  ├─ a00049_source.html
│  │  │  │  ├─ a00050.html
│  │  │  │  ├─ a00050_source.html
│  │  │  │  ├─ a00051.html
│  │  │  │  ├─ a00051_source.html
│  │  │  │  ├─ a00052_source.html
│  │  │  │  ├─ a00053.html
│  │  │  │  ├─ a00053_source.html
│  │  │  │  ├─ a00054.html
│  │  │  │  ├─ a00054_source.html
│  │  │  │  ├─ a00055.html
│  │  │  │  ├─ a00055_source.html
│  │  │  │  ├─ a00056.html
│  │  │  │  ├─ a00056_source.html
│  │  │  │  ├─ a00057_source.html
│  │  │  │  ├─ a00058.html
│  │  │  │  ├─ a00058_source.html
│  │  │  │  ├─ a00059.html
│  │  │  │  ├─ a00059_source.html
│  │  │  │  ├─ a00060.html
│  │  │  │  ├─ a00060_source.html
│  │  │  │  ├─ a00061.html
│  │  │  │  ├─ a00061_source.html
│  │  │  │  ├─ a00062.html
│  │  │  │  ├─ a00062_source.html
│  │  │  │  ├─ a00063.html
│  │  │  │  ├─ a00063_source.html
│  │  │  │  ├─ a00064.html
│  │  │  │  ├─ a00064_source.html
│  │  │  │  ├─ a00065_source.html
│  │  │  │  ├─ a00066.html
│  │  │  │  ├─ a00066_source.html
│  │  │  │  ├─ a00067.html
│  │  │  │  ├─ a00067_source.html
│  │  │  │  ├─ a00068.html
│  │  │  │  ├─ a00068_source.html
│  │  │  │  ├─ a00069.html
│  │  │  │  ├─ a00069_source.html
│  │  │  │  ├─ a00070.html
│  │  │  │  ├─ a00070_source.html
│  │  │  │  ├─ a00071.html
│  │  │  │  ├─ a00071_source.html
│  │  │  │  ├─ a00072.html
│  │  │  │  ├─ a00072_source.html
│  │  │  │  ├─ a00073.html
│  │  │  │  ├─ a00073_source.html
│  │  │  │  ├─ a00074.html
│  │  │  │  ├─ a00074_source.html
│  │  │  │  ├─ a00075.html
│  │  │  │  ├─ a00075_source.html
│  │  │  │  ├─ a00076.html
│  │  │  │  ├─ a00076_source.html
│  │  │  │  ├─ a00077.html
│  │  │  │  ├─ a00077_source.html
│  │  │  │  ├─ a00078.html
│  │  │  │  ├─ a00078_source.html
│  │  │  │  ├─ a00079.html
│  │  │  │  ├─ a00079_source.html
│  │  │  │  ├─ a00080.html
│  │  │  │  ├─ a00080_source.html
│  │  │  │  ├─ a00081.html
│  │  │  │  ├─ a00081_source.html
│  │  │  │  ├─ a00082.html
│  │  │  │  ├─ a00082_source.html
│  │  │  │  ├─ a00083.html
│  │  │  │  ├─ a00083_source.html
│  │  │  │  ├─ a00084.html
│  │  │  │  ├─ a00084_source.html
│  │  │  │  ├─ a00085.html
│  │  │  │  ├─ a00085_source.html
│  │  │  │  ├─ a00086.html
│  │  │  │  ├─ a00086_source.html
│  │  │  │  ├─ a00087.html
│  │  │  │  ├─ a00087_source.html
│  │  │  │  ├─ a00088.html
│  │  │  │  ├─ a00088_source.html
│  │  │  │  ├─ a00089_source.html
│  │  │  │  ├─ a00090.html
│  │  │  │  ├─ a00090_source.html
│  │  │  │  ├─ a00091.html
│  │  │  │  ├─ a00091_source.html
│  │  │  │  ├─ a00092.html
│  │  │  │  ├─ a00092_source.html
│  │  │  │  ├─ a00093.html
│  │  │  │  ├─ a00093_source.html
│  │  │  │  ├─ a00094.html
│  │  │  │  ├─ a00094_source.html
│  │  │  │  ├─ a00095.html
│  │  │  │  ├─ a00095_source.html
│  │  │  │  ├─ a00096.html
│  │  │  │  ├─ a00096_source.html
│  │  │  │  ├─ a00097.html
│  │  │  │  ├─ a00097_source.html
│  │  │  │  ├─ a00098.html
│  │  │  │  ├─ a00098_source.html
│  │  │  │  ├─ a00099.html
│  │  │  │  ├─ a00099_source.html
│  │  │  │  ├─ a00100.html
│  │  │  │  ├─ a00100_source.html
│  │  │  │  ├─ a00101.html
│  │  │  │  ├─ a00101_source.html
│  │  │  │  ├─ a00102.html
│  │  │  │  ├─ a00102_source.html
│  │  │  │  ├─ a00103.html
│  │  │  │  ├─ a00103_source.html
│  │  │  │  ├─ a00104.html
│  │  │  │  ├─ a00104_source.html
│  │  │  │  ├─ a00105.html
│  │  │  │  ├─ a00105_source.html
│  │  │  │  ├─ a00106.html
│  │  │  │  ├─ a00106_source.html
│  │  │  │  ├─ a00107.html
│  │  │  │  ├─ a00107_source.html
│  │  │  │  ├─ a00108.html
│  │  │  │  ├─ a00108_source.html
│  │  │  │  ├─ a00109.html
│  │  │  │  ├─ a00109_source.html
│  │  │  │  ├─ a00110.html
│  │  │  │  ├─ a00110_source.html
│  │  │  │  ├─ a00111.html
│  │  │  │  ├─ a00111_source.html
│  │  │  │  ├─ a00112.html
│  │  │  │  ├─ a00112_source.html
│  │  │  │  ├─ a00113.html
│  │  │  │  ├─ a00113_source.html
│  │  │  │  ├─ a00114.html
│  │  │  │  ├─ a00114_source.html
│  │  │  │  ├─ a00115.html
│  │  │  │  ├─ a00115_source.html
│  │  │  │  ├─ a00116.html
│  │  │  │  ├─ a00116_source.html
│  │  │  │  ├─ a00117.html
│  │  │  │  ├─ a00117_source.html
│  │  │  │  ├─ a00118.html
│  │  │  │  ├─ a00118_source.html
│  │  │  │  ├─ a00119.html
│  │  │  │  ├─ a00119_source.html
│  │  │  │  ├─ a00120.html
│  │  │  │  ├─ a00120_source.html
│  │  │  │  ├─ a00121.html
│  │  │  │  ├─ a00121_source.html
│  │  │  │  ├─ a00122.html
│  │  │  │  ├─ a00122_source.html
│  │  │  │  ├─ a00123.html
│  │  │  │  ├─ a00123_source.html
│  │  │  │  ├─ a00124.html
│  │  │  │  ├─ a00124_source.html
│  │  │  │  ├─ a00125.html
│  │  │  │  ├─ a00125_source.html
│  │  │  │  ├─ a00126.html
│  │  │  │  ├─ a00126_source.html
│  │  │  │  ├─ a00127.html
│  │  │  │  ├─ a00127_source.html
│  │  │  │  ├─ a00128.html
│  │  │  │  ├─ a00128_source.html
│  │  │  │  ├─ a00129.html
│  │  │  │  ├─ a00129_source.html
│  │  │  │  ├─ a00130.html
│  │  │  │  ├─ a00130_source.html
│  │  │  │  ├─ a00131.html
│  │  │  │  ├─ a00131_source.html
│  │  │  │  ├─ a00132.html
│  │  │  │  ├─ a00132_source.html
│  │  │  │  ├─ a00133.html
│  │  │  │  ├─ a00133_source.html
│  │  │  │  ├─ a00134.html
│  │  │  │  ├─ a00134_source.html
│  │  │  │  ├─ a00135.html
│  │  │  │  ├─ a00135_source.html
│  │  │  │  ├─ a00136.html
│  │  │  │  ├─ a00136_source.html
│  │  │  │  ├─ a00137.html
│  │  │  │  ├─ a00137_source.html
│  │  │  │  ├─ a00138.html
│  │  │  │  ├─ a00138_source.html
│  │  │  │  ├─ a00139.html
│  │  │  │  ├─ a00139_source.html
│  │  │  │  ├─ a00140.html
│  │  │  │  ├─ a00140_source.html
│  │  │  │  ├─ a00141.html
│  │  │  │  ├─ a00141_source.html
│  │  │  │  ├─ a00142.html
│  │  │  │  ├─ a00142_source.html
│  │  │  │  ├─ a00143.html
│  │  │  │  ├─ a00143_source.html
│  │  │  │  ├─ a00144.html
│  │  │  │  ├─ a00144_source.html
│  │  │  │  ├─ a00145.html
│  │  │  │  ├─ a00145_source.html
│  │  │  │  ├─ a00151.html
│  │  │  │  ├─ a00152.html
│  │  │  │  ├─ a00153.html
│  │  │  │  ├─ a00154.html
│  │  │  │  ├─ a00155.html
│  │  │  │  ├─ a00156.html
│  │  │  │  ├─ a00157.html
│  │  │  │  ├─ a00158.html
│  │  │  │  ├─ a00159.html
│  │  │  │  ├─ a00160.html
│  │  │  │  ├─ a00161.html
│  │  │  │  ├─ a00162.html
│  │  │  │  ├─ a00163.html
│  │  │  │  ├─ a00164.html
│  │  │  │  ├─ a00165.html
│  │  │  │  ├─ a00166.html
│  │  │  │  ├─ a00167.html
│  │  │  │  ├─ a00168.html
│  │  │  │  ├─ a00169.html
│  │  │  │  ├─ a00170.html
│  │  │  │  ├─ a00171.html
│  │  │  │  ├─ a00172.html
│  │  │  │  ├─ a00173.html
│  │  │  │  ├─ a00174.html
│  │  │  │  ├─ a00175.html
│  │  │  │  ├─ a00176.html
│  │  │  │  ├─ a00177.html
│  │  │  │  ├─ a00178.html
│  │  │  │  ├─ a00179.html
│  │  │  │  ├─ a00180.html
│  │  │  │  ├─ a00181.html
│  │  │  │  ├─ a00182.html
│  │  │  │  ├─ a00183.html
│  │  │  │  ├─ a00184.html
│  │  │  │  ├─ a00185.html
│  │  │  │  ├─ a00186.html
│  │  │  │  ├─ a00187.html
│  │  │  │  ├─ a00188.html
│  │  │  │  ├─ a00189.html
│  │  │  │  ├─ a00190.html
│  │  │  │  ├─ a00191.html
│  │  │  │  ├─ a00192.html
│  │  │  │  ├─ a00193.html
│  │  │  │  ├─ a00194.html
│  │  │  │  ├─ a00195.html
│  │  │  │  ├─ a00196.html
│  │  │  │  ├─ a00197.html
│  │  │  │  ├─ a00198.html
│  │  │  │  ├─ a00199.html
│  │  │  │  ├─ a00200.html
│  │  │  │  ├─ a00201.html
│  │  │  │  ├─ a00202.html
│  │  │  │  ├─ a00203.html
│  │  │  │  ├─ a00204.html
│  │  │  │  ├─ a00205.html
│  │  │  │  ├─ a00206.html
│  │  │  │  ├─ a00207.html
│  │  │  │  ├─ a00208.html
│  │  │  │  ├─ a00209.html
│  │  │  │  ├─ a00210.html
│  │  │  │  ├─ a00211.html
│  │  │  │  ├─ a00212.html
│  │  │  │  ├─ a00213.html
│  │  │  │  ├─ a00214.html
│  │  │  │  ├─ a00215.html
│  │  │  │  ├─ a00216.html
│  │  │  │  ├─ a00217.html
│  │  │  │  ├─ a00218.html
│  │  │  │  ├─ a00219.html
│  │  │  │  ├─ a00220.html
│  │  │  │  ├─ a00221.html
│  │  │  │  ├─ a00222.html
│  │  │  │  ├─ a00223.html
│  │  │  │  ├─ a00224.html
│  │  │  │  ├─ a00225.html
│  │  │  │  ├─ a00226.html
│  │  │  │  ├─ a00227.html
│  │  │  │  ├─ a00228.html
│  │  │  │  ├─ a00229.html
│  │  │  │  ├─ a00230.html
│  │  │  │  ├─ a00231.html
│  │  │  │  ├─ a00232.html
│  │  │  │  ├─ a00233.html
│  │  │  │  ├─ a00234.html
│  │  │  │  ├─ a00235.html
│  │  │  │  ├─ a00236.html
│  │  │  │  ├─ a00237.html
│  │  │  │  ├─ a00238.html
│  │  │  │  ├─ a00239.html
│  │  │  │  ├─ a00240.html
│  │  │  │  ├─ a00241.html
│  │  │  │  ├─ arrowdown.png
│  │  │  │  ├─ arrowright.png
│  │  │  │  ├─ bc_s.png
│  │  │  │  ├─ bdwn.png
│  │  │  │  ├─ closed.png
│  │  │  │  ├─ dir_1f76e953200861345293ade84ac7fb6c.html
│  │  │  │  ├─ dir_275089585c7fc1b5fd5d7d42c69cb1da.html
│  │  │  │  ├─ dir_577c788b67d63fb3b3b5752bd495d0f2.html
│  │  │  │  ├─ dir_5ce58d942b2d0776e17a9a58abc01e04.html
│  │  │  │  ├─ dir_7b98f88bffbed4b390b5f8f520d9c08e.html
│  │  │  │  ├─ dir_8d176b5b7dd0ae42ea6876078f2bde49.html
│  │  │  │  ├─ dir_9440d7c11b99dcd7e5d369c7cf9802fe.html
│  │  │  │  ├─ dir_e29b03b892e0e25920d021a614d4db9b.html
│  │  │  │  ├─ dir_e529a619cfdec1fa4c331fb042fd332f.html
│  │  │  │  ├─ doc.png
│  │  │  │  ├─ doxygen.css
│  │  │  │  ├─ doxygen.png
│  │  │  │  ├─ dynsections.js
│  │  │  │  ├─ files.html
│  │  │  │  ├─ folderclosed.png
│  │  │  │  ├─ folderopen.png
│  │  │  │  ├─ index.html
│  │  │  │  ├─ jquery.js
│  │  │  │  ├─ logo.png
│  │  │  │  ├─ modules.html
│  │  │  │  ├─ nav_f.png
│  │  │  │  ├─ nav_g.png
│  │  │  │  ├─ nav_h.png
│  │  │  │  ├─ open.png
│  │  │  │  ├─ splitbar.png
│  │  │  │  ├─ sync_off.png
│  │  │  │  ├─ sync_on.png
│  │  │  │  ├─ tab_a.png
│  │  │  │  ├─ tab_b.png
│  │  │  │  ├─ tab_h.png
│  │  │  │  ├─ tab_s.png
│  │  │  │  └─ tabs.css
│  │  │  ├─ glm.docx
│  │  │  ├─ glm.pdf
│  │  │  ├─ logo.png
│  │  │  ├─ man.doxy
│  │  │  ├─ pages.doxy
│  │  │  └─ theme
│  │  │     ├─ doxygen.css
│  │  │     └─ tabs.css
│  │  ├─ glm
│  │  │  ├─ CMakeLists.txt
│  │  │  ├─ common.hpp
│  │  │  ├─ detail
│  │  │  │  ├─ _features.hpp
│  │  │  │  ├─ _fixes.hpp
│  │  │  │  ├─ _noise.hpp
│  │  │  │  ├─ _swizzle.hpp
│  │  │  │  ├─ _swizzle_func.hpp
│  │  │  │  ├─ _vectorize.hpp
│  │  │  │  ├─ dummy.cpp
│  │  │  │  ├─ func_common.hpp
│  │  │  │  ├─ func_common.inl
│  │  │  │  ├─ func_exponential.hpp
│  │  │  │  ├─ func_exponential.inl
│  │  │  │  ├─ func_geometric.hpp
│  │  │  │  ├─ func_geometric.inl
│  │  │  │  ├─ func_integer.hpp
│  │  │  │  ├─ func_integer.inl
│  │  │  │  ├─ func_matrix.hpp
│  │  │  │  ├─ func_matrix.inl
│  │  │  │  ├─ func_packing.hpp
│  │  │  │  ├─ func_packing.inl
│  │  │  │  ├─ func_trigonometric.hpp
│  │  │  │  ├─ func_trigonometric.inl
│  │  │  │  ├─ func_vector_relational.hpp
│  │  │  │  ├─ func_vector_relational.inl
│  │  │  │  ├─ glm.cpp
│  │  │  │  ├─ intrinsic_common.hpp
│  │  │  │  ├─ intrinsic_common.inl
│  │  │  │  ├─ intrinsic_exponential.hpp
│  │  │  │  ├─ intrinsic_exponential.inl
│  │  │  │  ├─ intrinsic_geometric.hpp
│  │  │  │  ├─ intrinsic_geometric.inl
│  │  │  │  ├─ intrinsic_integer.hpp
│  │  │  │  ├─ intrinsic_integer.inl
│  │  │  │  ├─ intrinsic_matrix.hpp
│  │  │  │  ├─ intrinsic_matrix.inl
│  │  │  │  ├─ intrinsic_trigonometric.hpp
│  │  │  │  ├─ intrinsic_trigonometric.inl
│  │  │  │  ├─ intrinsic_vector_relational.hpp
│  │  │  │  ├─ intrinsic_vector_relational.inl
│  │  │  │  ├─ precision.hpp
│  │  │  │  ├─ setup.hpp
│  │  │  │  ├─ type_float.hpp
│  │  │  │  ├─ type_gentype.hpp
│  │  │  │  ├─ type_gentype.inl
│  │  │  │  ├─ type_half.hpp
│  │  │  │  ├─ type_half.inl
│  │  │  │  ├─ type_int.hpp
│  │  │  │  ├─ type_mat.hpp
│  │  │  │  ├─ type_mat.inl
│  │  │  │  ├─ type_mat2x2.hpp
│  │  │  │  ├─ type_mat2x2.inl
│  │  │  │  ├─ type_mat2x3.hpp
│  │  │  │  ├─ type_mat2x3.inl
│  │  │  │  ├─ type_mat2x4.hpp
│  │  │  │  ├─ type_mat2x4.inl
│  │  │  │  ├─ type_mat3x2.hpp
│  │  │  │  ├─ type_mat3x2.inl
│  │  │  │  ├─ type_mat3x3.hpp
│  │  │  │  ├─ type_mat3x3.inl
│  │  │  │  ├─ type_mat3x4.hpp
│  │  │  │  ├─ type_mat3x4.inl
│  │  │  │  ├─ type_mat4x2.hpp
│  │  │  │  ├─ type_mat4x2.inl
│  │  │  │  ├─ type_mat4x3.hpp
│  │  │  │  ├─ type_mat4x3.inl
│  │  │  │  ├─ type_mat4x4.hpp
│  │  │  │  ├─ type_mat4x4.inl
│  │  │  │  ├─ type_vec.hpp
│  │  │  │  ├─ type_vec.inl
│  │  │  │  ├─ type_vec1.hpp
│  │  │  │  ├─ type_vec1.inl
│  │  │  │  ├─ type_vec2.hpp
│  │  │  │  ├─ type_vec2.inl
│  │  │  │  ├─ type_vec3.hpp
│  │  │  │  ├─ type_vec3.inl
│  │  │  │  ├─ type_vec4.hpp
│  │  │  │  ├─ type_vec4.inl
│  │  │  │  ├─ type_vec4_avx.inl
│  │  │  │  ├─ type_vec4_avx2.inl
│  │  │  │  └─ type_vec4_sse2.inl
│  │  │  ├─ exponential.hpp
│  │  │  ├─ ext.hpp
│  │  │  ├─ fwd.hpp
│  │  │  ├─ geometric.hpp
│  │  │  ├─ glm.hpp
│  │  │  ├─ gtc
│  │  │  │  ├─ bitfield.hpp
│  │  │  │  ├─ bitfield.inl
│  │  │  │  ├─ color_space.hpp
│  │  │  │  ├─ color_space.inl
│  │  │  │  ├─ constants.hpp
│  │  │  │  ├─ constants.inl
│  │  │  │  ├─ epsilon.hpp
│  │  │  │  ├─ epsilon.inl
│  │  │  │  ├─ integer.hpp
│  │  │  │  ├─ integer.inl
│  │  │  │  ├─ matrix_access.hpp
│  │  │  │  ├─ matrix_access.inl
│  │  │  │  ├─ matrix_integer.hpp
│  │  │  │  ├─ matrix_inverse.hpp
│  │  │  │  ├─ matrix_inverse.inl
│  │  │  │  ├─ matrix_transform.hpp
│  │  │  │  ├─ matrix_transform.inl
│  │  │  │  ├─ noise.hpp
│  │  │  │  ├─ noise.inl
│  │  │  │  ├─ packing.hpp
│  │  │  │  ├─ packing.inl
│  │  │  │  ├─ quaternion.hpp
│  │  │  │  ├─ quaternion.inl
│  │  │  │  ├─ random.hpp
│  │  │  │  ├─ random.inl
│  │  │  │  ├─ reciprocal.hpp
│  │  │  │  ├─ reciprocal.inl
│  │  │  │  ├─ round.hpp
│  │  │  │  ├─ round.inl
│  │  │  │  ├─ type_precision.hpp
│  │  │  │  ├─ type_precision.inl
│  │  │  │  ├─ type_ptr.hpp
│  │  │  │  ├─ type_ptr.inl
│  │  │  │  ├─ ulp.hpp
│  │  │  │  ├─ ulp.inl
│  │  │  │  ├─ vec1.hpp
│  │  │  │  └─ vec1.inl
│  │  │  ├─ gtx
│  │  │  │  ├─ associated_min_max.hpp
│  │  │  │  ├─ associated_min_max.inl
│  │  │  │  ├─ bit.hpp
│  │  │  │  ├─ bit.inl
│  │  │  │  ├─ closest_point.hpp
│  │  │  │  ├─ closest_point.inl
│  │  │  │  ├─ color_space.hpp
│  │  │  │  ├─ color_space.inl
│  │  │  │  ├─ color_space_YCoCg.hpp
│  │  │  │  ├─ color_space_YCoCg.inl
│  │  │  │  ├─ common.hpp
│  │  │  │  ├─ common.inl
│  │  │  │  ├─ compatibility.hpp
│  │  │  │  ├─ compatibility.inl
│  │  │  │  ├─ component_wise.hpp
│  │  │  │  ├─ component_wise.inl
│  │  │  │  ├─ dual_quaternion.hpp
│  │  │  │  ├─ dual_quaternion.inl
│  │  │  │  ├─ euler_angles.hpp
│  │  │  │  ├─ euler_angles.inl
│  │  │  │  ├─ extend.hpp
│  │  │  │  ├─ extend.inl
│  │  │  │  ├─ extented_min_max.hpp
│  │  │  │  ├─ extented_min_max.inl
│  │  │  │  ├─ fast_exponential.hpp
│  │  │  │  ├─ fast_exponential.inl
│  │  │  │  ├─ fast_square_root.hpp
│  │  │  │  ├─ fast_square_root.inl
│  │  │  │  ├─ fast_trigonometry.hpp
│  │  │  │  ├─ fast_trigonometry.inl
│  │  │  │  ├─ gradient_paint.hpp
│  │  │  │  ├─ gradient_paint.inl
│  │  │  │  ├─ handed_coordinate_space.hpp
│  │  │  │  ├─ handed_coordinate_space.inl
│  │  │  │  ├─ hash.hpp
│  │  │  │  ├─ hash.inl
│  │  │  │  ├─ integer.hpp
│  │  │  │  ├─ integer.inl
│  │  │  │  ├─ intersect.hpp
│  │  │  │  ├─ intersect.inl
│  │  │  │  ├─ io.hpp
│  │  │  │  ├─ io.inl
│  │  │  │  ├─ log_base.hpp
│  │  │  │  ├─ log_base.inl
│  │  │  │  ├─ matrix_cross_product.hpp
│  │  │  │  ├─ matrix_cross_product.inl
│  │  │  │  ├─ matrix_decompose.hpp
│  │  │  │  ├─ matrix_decompose.inl
│  │  │  │  ├─ matrix_interpolation.hpp
│  │  │  │  ├─ matrix_interpolation.inl
│  │  │  │  ├─ matrix_major_storage.hpp
│  │  │  │  ├─ matrix_major_storage.inl
│  │  │  │  ├─ matrix_operation.hpp
│  │  │  │  ├─ matrix_operation.inl
│  │  │  │  ├─ matrix_query.hpp
│  │  │  │  ├─ matrix_query.inl
│  │  │  │  ├─ matrix_transform_2d.hpp
│  │  │  │  ├─ matrix_transform_2d.inl
│  │  │  │  ├─ mixed_product.hpp
│  │  │  │  ├─ mixed_product.inl
│  │  │  │  ├─ norm.hpp
│  │  │  │  ├─ norm.inl
│  │  │  │  ├─ normal.hpp
│  │  │  │  ├─ normal.inl
│  │  │  │  ├─ normalize_dot.hpp
│  │  │  │  ├─ normalize_dot.inl
│  │  │  │  ├─ number_precision.hpp
│  │  │  │  ├─ number_precision.inl
│  │  │  │  ├─ optimum_pow.hpp
│  │  │  │  ├─ optimum_pow.inl
│  │  │  │  ├─ orthonormalize.hpp
│  │  │  │  ├─ orthonormalize.inl
│  │  │  │  ├─ perpendicular.hpp
│  │  │  │  ├─ perpendicular.inl
│  │  │  │  ├─ polar_coordinates.hpp
│  │  │  │  ├─ polar_coordinates.inl
│  │  │  │  ├─ projection.hpp
│  │  │  │  ├─ projection.inl
│  │  │  │  ├─ quaternion.hpp
│  │  │  │  ├─ quaternion.inl
│  │  │  │  ├─ range.hpp
│  │  │  │  ├─ raw_data.hpp
│  │  │  │  ├─ raw_data.inl
│  │  │  │  ├─ rotate_normalized_axis.hpp
│  │  │  │  ├─ rotate_normalized_axis.inl
│  │  │  │  ├─ rotate_vector.hpp
│  │  │  │  ├─ rotate_vector.inl
│  │  │  │  ├─ scalar_multiplication.hpp
│  │  │  │  ├─ scalar_relational.hpp
│  │  │  │  ├─ scalar_relational.inl
│  │  │  │  ├─ simd_mat4.hpp
│  │  │  │  ├─ simd_mat4.inl
│  │  │  │  ├─ simd_quat.hpp
│  │  │  │  ├─ simd_quat.inl
│  │  │  │  ├─ simd_vec4.hpp
│  │  │  │  ├─ simd_vec4.inl
│  │  │  │  ├─ spline.hpp
│  │  │  │  ├─ spline.inl
│  │  │  │  ├─ std_based_type.hpp
│  │  │  │  ├─ std_based_type.inl
│  │  │  │  ├─ string_cast.hpp
│  │  │  │  ├─ string_cast.inl
│  │  │  │  ├─ transform.hpp
│  │  │  │  ├─ transform.inl
│  │  │  │  ├─ transform2.hpp
│  │  │  │  ├─ transform2.inl
│  │  │  │  ├─ type_aligned.hpp
│  │  │  │  ├─ type_aligned.inl
│  │  │  │  ├─ vector_angle.hpp
│  │  │  │  ├─ vector_angle.inl
│  │  │  │  ├─ vector_query.hpp
│  │  │  │  ├─ vector_query.inl
│  │  │  │  ├─ wrap.hpp
│  │  │  │  └─ wrap.inl
│  │  │  ├─ integer.hpp
│  │  │  ├─ mat2x2.hpp
│  │  │  ├─ mat2x3.hpp
│  │  │  ├─ mat2x4.hpp
│  │  │  ├─ mat3x2.hpp
│  │  │  ├─ mat3x3.hpp
│  │  │  ├─ mat3x4.hpp
│  │  │  ├─ mat4x2.hpp
│  │  │  ├─ mat4x3.hpp
│  │  │  ├─ mat4x4.hpp
│  │  │  ├─ matrix.hpp
│  │  │  ├─ packing.hpp
│  │  │  ├─ trigonometric.hpp
│  │  │  ├─ vec2.hpp
│  │  │  ├─ vec3.hpp
│  │  │  ├─ vec4.hpp
│  │  │  └─ vector_relational.hpp
│  │  ├─ readme.md
│  │  ├─ test
│  │  │  ├─ CMakeLists.txt
│  │  │  ├─ bug
│  │  │  │  └─ CMakeLists.txt
│  │  │  ├─ core
│  │  │  │  ├─ CMakeLists.txt
│  │  │  │  ├─ core_func_common.cpp
│  │  │  │  ├─ core_func_exponential.cpp
│  │  │  │  ├─ core_func_geometric.cpp
│  │  │  │  ├─ core_func_integer.cpp
│  │  │  │  ├─ core_func_integer_bit_count.cpp
│  │  │  │  ├─ core_func_integer_find_lsb.cpp
│  │  │  │  ├─ core_func_integer_find_msb.cpp
│  │  │  │  ├─ core_func_matrix.cpp
│  │  │  │  ├─ core_func_noise.cpp
│  │  │  │  ├─ core_func_packing.cpp
│  │  │  │  ├─ core_func_swizzle.cpp
│  │  │  │  ├─ core_func_trigonometric.cpp
│  │  │  │  ├─ core_func_vector_relational.cpp
│  │  │  │  ├─ core_setup_force_cxx98.cpp
│  │  │  │  ├─ core_setup_message.cpp
│  │  │  │  ├─ core_setup_precision.cpp
│  │  │  │  ├─ core_type_cast.cpp
│  │  │  │  ├─ core_type_ctor.cpp
│  │  │  │  ├─ core_type_float.cpp
│  │  │  │  ├─ core_type_int.cpp
│  │  │  │  ├─ core_type_length.cpp
│  │  │  │  ├─ core_type_length_size.cpp
│  │  │  │  ├─ core_type_mat2x2.cpp
│  │  │  │  ├─ core_type_mat2x3.cpp
│  │  │  │  ├─ core_type_mat2x4.cpp
│  │  │  │  ├─ core_type_mat3x2.cpp
│  │  │  │  ├─ core_type_mat3x3.cpp
│  │  │  │  ├─ core_type_mat3x4.cpp
│  │  │  │  ├─ core_type_mat4x2.cpp
│  │  │  │  ├─ core_type_mat4x3.cpp
│  │  │  │  ├─ core_type_mat4x4.cpp
│  │  │  │  ├─ core_type_vec1.cpp
│  │  │  │  ├─ core_type_vec2.cpp
│  │  │  │  ├─ core_type_vec3.cpp
│  │  │  │  └─ core_type_vec4.cpp
│  │  │  ├─ external
│  │  │  │  └─ gli
│  │  │  │     ├─ CMakeLists.txt
│  │  │  │     ├─ core
│  │  │  │     │  ├─ dummy.cpp
│  │  │  │     │  ├─ generate_mipmaps.hpp
│  │  │  │     │  ├─ generate_mipmaps.inl
│  │  │  │     │  ├─ image2d.hpp
│  │  │  │     │  ├─ image2d.inl
│  │  │  │     │  ├─ operation.hpp
│  │  │  │     │  ├─ operation.inl
│  │  │  │     │  ├─ operator.hpp
│  │  │  │     │  ├─ operator.inl
│  │  │  │     │  ├─ shared_array.hpp
│  │  │  │     │  ├─ shared_array.inl
│  │  │  │     │  ├─ shared_ptr.hpp
│  │  │  │     │  ├─ shared_ptr.inl
│  │  │  │     │  ├─ size.hpp
│  │  │  │     │  ├─ size.inl
│  │  │  │     │  ├─ texture2d.hpp
│  │  │  │     │  ├─ texture2d.inl
│  │  │  │     │  ├─ texture2d_array.hpp
│  │  │  │     │  ├─ texture2d_array.inl
│  │  │  │     │  ├─ texture_cube.hpp
│  │  │  │     │  ├─ texture_cube.inl
│  │  │  │     │  ├─ texture_cube_array.hpp
│  │  │  │     │  └─ texture_cube_array.inl
│  │  │  │     ├─ gli.hpp
│  │  │  │     └─ gtx
│  │  │  │        ├─ compression.hpp
│  │  │  │        ├─ compression.inl
│  │  │  │        ├─ fetch.hpp
│  │  │  │        ├─ fetch.inl
│  │  │  │        ├─ gl_texture2d.hpp
│  │  │  │        ├─ gl_texture2d.inl
│  │  │  │        ├─ gradient.hpp
│  │  │  │        ├─ gradient.inl
│  │  │  │        ├─ loader.hpp
│  │  │  │        ├─ loader.inl
│  │  │  │        ├─ loader_dds10.hpp
│  │  │  │        ├─ loader_dds10.inl
│  │  │  │        ├─ loader_dds9.hpp
│  │  │  │        ├─ loader_dds9.inl
│  │  │  │        ├─ loader_tga.hpp
│  │  │  │        ├─ loader_tga.inl
│  │  │  │        ├─ wavelet.hpp
│  │  │  │        └─ wavelet.inl
│  │  │  ├─ glm.cppcheck
│  │  │  ├─ gtc
│  │  │  │  ├─ CMakeLists.txt
│  │  │  │  ├─ gtc_bitfield.cpp
│  │  │  │  ├─ gtc_color_space.cpp
│  │  │  │  ├─ gtc_constants.cpp
│  │  │  │  ├─ gtc_epsilon.cpp
│  │  │  │  ├─ gtc_integer.cpp
│  │  │  │  ├─ gtc_matrix_access.cpp
│  │  │  │  ├─ gtc_matrix_integer.cpp
│  │  │  │  ├─ gtc_matrix_inverse.cpp
│  │  │  │  ├─ gtc_matrix_transform.cpp
│  │  │  │  ├─ gtc_noise.cpp
│  │  │  │  ├─ gtc_packing.cpp
│  │  │  │  ├─ gtc_quaternion.cpp
│  │  │  │  ├─ gtc_random.cpp
│  │  │  │  ├─ gtc_reciprocal.cpp
│  │  │  │  ├─ gtc_round.cpp
│  │  │  │  ├─ gtc_type_precision.cpp
│  │  │  │  ├─ gtc_type_ptr.cpp
│  │  │  │  ├─ gtc_ulp.cpp
│  │  │  │  ├─ gtc_user_defined_types.cpp
│  │  │  │  └─ gtc_vec1.cpp
│  │  │  └─ gtx
│  │  │     ├─ CMakeLists.txt
│  │  │     ├─ gtx_associated_min_max.cpp
│  │  │     ├─ gtx_closest_point.cpp
│  │  │     ├─ gtx_color_space.cpp
│  │  │     ├─ gtx_color_space_YCoCg.cpp
│  │  │     ├─ gtx_common.cpp
│  │  │     ├─ gtx_compatibility.cpp
│  │  │     ├─ gtx_component_wise.cpp
│  │  │     ├─ gtx_dual_quaternion.cpp
│  │  │     ├─ gtx_euler_angle.cpp
│  │  │     ├─ gtx_extend.cpp
│  │  │     ├─ gtx_extented_min_max.cpp
│  │  │     ├─ gtx_fast_exponential.cpp
│  │  │     ├─ gtx_fast_square_root.cpp
│  │  │     ├─ gtx_fast_trigonometry.cpp
│  │  │     ├─ gtx_gradient_paint.cpp
│  │  │     ├─ gtx_handed_coordinate_space.cpp
│  │  │     ├─ gtx_int_10_10_10_2.cpp
│  │  │     ├─ gtx_integer.cpp
│  │  │     ├─ gtx_intersect.cpp
│  │  │     ├─ gtx_io.cpp
│  │  │     ├─ gtx_log_base.cpp
│  │  │     ├─ gtx_matrix_cross_product.cpp
│  │  │     ├─ gtx_matrix_decompose.cpp
│  │  │     ├─ gtx_matrix_interpolation.cpp
│  │  │     ├─ gtx_matrix_major_storage.cpp
│  │  │     ├─ gtx_matrix_operation.cpp
│  │  │     ├─ gtx_matrix_query.cpp
│  │  │     ├─ gtx_matrix_transform_2d.cpp
│  │  │     ├─ gtx_mixed_product.cpp
│  │  │     ├─ gtx_norm.cpp
│  │  │     ├─ gtx_normal.cpp
│  │  │     ├─ gtx_normalize_dot.cpp
│  │  │     ├─ gtx_number_precision.cpp
│  │  │     ├─ gtx_optimum_pow.cpp
│  │  │     ├─ gtx_orthonormalize.cpp
│  │  │     ├─ gtx_perpendicular.cpp
│  │  │     ├─ gtx_polar_coordinates.cpp
│  │  │     ├─ gtx_projection.cpp
│  │  │     ├─ gtx_quaternion.cpp
│  │  │     ├─ gtx_random.cpp
│  │  │     ├─ gtx_range.cpp
│  │  │     ├─ gtx_rotate_normalized_axis.cpp
│  │  │     ├─ gtx_rotate_vector.cpp
│  │  │     ├─ gtx_scalar_multiplication.cpp
│  │  │     ├─ gtx_scalar_relational.cpp
│  │  │     ├─ gtx_simd_mat4.cpp
│  │  │     ├─ gtx_simd_vec4.cpp
│  │  │     ├─ gtx_spline.cpp
│  │  │     ├─ gtx_string_cast.cpp
│  │  │     ├─ gtx_type_aligned.cpp
│  │  │     ├─ gtx_vector_angle.cpp
│  │  │     ├─ gtx_vector_query.cpp
│  │  │     └─ gtx_wrap.cpp
│  │  └─ util
│  │     ├─ autoexp.txt
│  │     ├─ autoexp.vc2010.dat
│  │     ├─ glm.natvis
│  │     └─ usertype.dat
│  └─ stb
│     └─ stb_image.h
├─ shaders
│  ├─ README.md
│  └─ character
│     ├─ bot.frag
│     └─ bot.vert
└─ src
   ├─ app
   │  └─ Config.h
   ├─ camera
   │  ├─ Camera.cpp
   │  └─ Camera.h
   ├─ character
   │  ├─ Character.cpp
   │  └─ Character.h
   ├─ main.cpp
   ├─ raytrace
   │  ├─ RayTracer.cpp
   │  └─ RayTracer.h
   ├─ render
   │  ├─ BloomPass.cpp
   │  ├─ BloomPass.h
   │  ├─ SSAOPass.cpp
   │  ├─ SSAOPass.h
   │  ├─ shader.cpp
   │  ├─ shader.h
   │  └─ third_party_impl.cpp
   └─ world
      ├─ ChunkManager.cpp
      └─ ChunkManager.h

```