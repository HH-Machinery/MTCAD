# MTCAD  

What is MTCAD? MTCAD (or Multi-threaded Computer Aided Design) is a piece of CAD software aimed at being low resource and high performance. It does this by using ImGui with SDL3 and Vulkan. The Idea is that if you have multiple high complexity bodies, and you extrude a simple cylinder through them. Then if the bodies have a complexity above a certain threshold, it gets assigned a thread. All bodies below that threshold run on the same thread, until that thread hits the threshold, and all other bodies get a different thread, and so on.  

The original idea was for all bodies to have their own thread, but that is unnecessary when the bodies are of low complexity.  

MTCAD is still in early development, so expect missing features and bugs.

Preview image can be seen here:
![Alt text](images/MTCAD-Preview.png)


Modular CAD architecture with:

- `kernel`: C geometric kernel, built as a shared library (`mtkernel.dll` on Windows) using libuv as core library
- `gui`: C++ desktop frontend (`mtcad.exe`) using ImCore + ImGui + Vulkan + SDL3 + STB

## Why this split

Keeping the kernel in C behind a stable C API makes it reusable for:

- desktop GUI apps (What MTCAD is)
- web backends (Kinda like Onshape on the web)
- Server seperation (for running the kernel on a server, and the GUI on a laptop/workstation)
- language bindings later (Python, Rust, etc. although this is last on my TODO list)

## Core project layout

```text
MTCAD/
	CMakeLists.txt
	gui/
		assets/
		src/
			managers/
			runtime/
			tools/
			windows/
			main.cpp
		CMakeLists.txt
	kernel/
		include/mtcad/kernel.h
		src/kernel.c
		CMakeLists.txt
	third_party/
		SDL/
		imgui/
		imgui_toggle/
		imguizmo/
		libuv/
		stb/
	first_party/
		ImCore/
```

## Build Guides

- [Windows build instructions](docs/build/windows.md)
- [Debian build and packaging instructions](docs/build/debian.md)
- [Fedora build and packaging instructions](docs/build/fedora.md)
- [Appimage build and packaging instructions](docs/build/AppImage.md)
  
Follow the build instructions for Fedora if you are using Red Hat Enterprise, CentOS, openSUSE, SUSE Linux Enterprise, AlmaLinux, Oracle Linux, Mageia, OpenMandriva Lx or others that use the .rpm package manager.  

Follow the build instructions for Debian if you are using Ubuntu, Linux Mint or others that use the .deb package format
