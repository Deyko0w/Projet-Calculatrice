Quick start
===========
run 
  make 
then run 
  ./host_app
arm_app is for the HP Prime G2 target.
Run 
  make wasm 
then 
  ./server 
and connect to http://localhost:8000/wasm_app.html for browser target.
The main source code is main.c, other C files are the SDK/simulator source file and compatibility files.

=========
Introduction
========
This is an SDK for compiling apps for the HP Prime G2 running linux, it can also be used to run simulators on Linux PC or Mac, and for web (the virtual keyboard layout is based on the real HP Prime G2 layout but it could be adapted to other calculators...). This SDK is designed to be somewhat minimal and should work with standard devel toos, I hate to have to download very large SDK that require compiling a lot of specific tools... It's well suited for people used to develop in the commandline Unix environment like I do myself (I'm using emacs as editor and make or shell scripts to build, and gdb inside emacs or with the --tui option to debug)

===========
Required installs
===========
Should be available as packages in standard Linux distributions or on Mac with brew, ask your preferred AI if you need install help:
* Linux PC/Mac target: gcc toolchain, make, gdb, a source code editor
* web target: emscripten
* if you want to build for the HP Prime G2 linux target : on the HP calculator install prinux:
https://www-fourier.univ-grenoble-alpes.fr/~parisse/hpg2/readme.txt
On the linux PC host get the arm-linux-gnueabihf toolchain. Version 10.3 works out of the box with Debian 11.4
UTM Apple Silicon image https://cdimage.debian.org/mirror/cdimage/archive/11.4.0/arm64/iso-cd/debian-11.4.0-arm64-netinst.iso
Intel image https://cdimage.debian.org/mirror/cdimage/archive/11.4.0/amd64/iso-cd/debian-11.4.0-amd64-netinst.iso
Also get
https://www-fourier.univ-grenoble-alpes.fr/~parisse/hpg2/sysroot_arm.zip
and unzip it in your home directory.

The example application is waiting for events (keyboard and mouse) and displaying info about them (on the calculator screen with os_draw_string, and on the console with printf), until you press the Esc key.
If your application is using C++, it may be necessary to call __libc_csu_init(0,0,0) for the arm target at the beginning of the main function in order to call the C++ constructors. 

========
Compilation:
========
make will build host and arm targets
make wasm will build emscripten target.
make host_app will build the host target
make arm_app will build the hpg2 target

======
Running:
======
./host_app will run the host target. If you find the keyboard too large to fit your screen, use compact_keyboard=1 in k_csdk.c
On the HP Prime G2, once prinux is booted, scp arm_app and run to the hpg2, and from a shell type ./arm_app. Some env variables must be set, cf. the run shell script. If the touchscreen does not work, run ts_calibrate.
For the web target, run
./server
this will open a small local web server, then open your web browser at http://localhost:8000/wasm_app.html

=======
Debugging:
=======
The host application target can be debugged with gdb (and gdb interfaces). Once your app works on the host, it should also on the HP Prime G2 linux and on the web, if not you can run gdbserver on the HP and connect with gdb-multiarch, like this
HP:
gdbserver :2000 arm_app
PC:
gdb-multiarch arm_app
gdb console:
set architecture arm
target remote hpg2:2000

=============
Making your own app
=============
Make a copy of the directory and modify main.c/Makefile according to your project.
Files:
k_csdk.c/.h/k_defs.h: the SDK itself is based on the UI of khicas for calculators, historically based on the Casio port.
archive: a shell script to save the sdkg2.zip archive
disasm: disassemble an arm elf file
sdl_emcc.c,library.js/time.js, wasm_app.html: : additionnal file for emscripten web target (1.2 SDL compatibility, ...)
server: run a small web server to test the web target (requires a python install). Not really required if you have access to a web server on Internet.
stb_image_write.h: header file used to save png screen captures

========
SDK API doc:
========
Your main() function should call sdk_init() and sdk_end() to initialize/end SDL. Then the example is based on polling event with the SDL function and calling some functions of the SDK like os_draw_string or os_fill_rect.
No real doc available, see k_csdk.h. Or look at the khicas source (https://www-fourier.univ-grenoble-alpes.fr/~parisse/hpg2/khicasg2.zip), the UI interacting with the SDK is in the files src/kdisplay.cc and src/kadd.cc. The khicas project is build in 2 phases: the library libgiac.a for the 3 targets, and the final link with the k_csdk.c (same as in this SDK)/main.c. 

========
Host and web targets: clipboard, PC keyboard, virtual keyboard layouts
========
Virtual keys in the right column (below the keys of the calculator):
* PNG: screen capture in picNNN.png
* Paste (or Ctrl+V on the PC keyboard): paste the system clipboard. If the app sets
  sdk_paste_handler and it returns non 0, the app inserts the text itself, otherwise
  getkey returns the ASCII chars one by one ('\n' for new lines, '\r' and non ASCII skipped).
* Copy (or Ctrl+C): if the app sets sdk_copy_handler (returns the current selection),
  the text is copied to the system clipboard, otherwise getkey returns KEY_CTRL_CLIP and the app
  should call sdk_clipboard_set(text) itself.
* Kbd: menu to choose the virtual keyboard layout (HP Prime, Numworks, Casio fx-CG50,
  Casio Graph 90+E, TI-84 Plus CE, TI-83 Premium CE), arrows/Enter/Esc or mouse.
  The last menu item hides/shows the virtual keyboard: the window keeps its size, the screen
  gets the free space (LCD_HEIGHT_PX is then a variable, 240 or more, on the host and web
  targets), only the PNG/Paste/Copy/Kbd row remains, getkey returns KEY_CTRL_NOP and the app
  should redraw its whole screen. Do not use LCD_HEIGHT_PX in array sizes or in static
  initializers. The state is saved like the layout.
  At the first start (no saved layout), the menu is shown (default TI-84, Numworks if LANG
  is French), then a message explains how to change it later.
  Choosing a layout while the keyboard is hidden shows it again. The menu is in French if
  sdk_lang_handler (set by the app) returns 1, or without handler if LANG starts with fr.
  The choice is saved in ~/.k_csdk_layout (host) or in the browser localStorage (web).
  The app can call sdk_keyboard_layout()/sdk_set_keyboard_layout(KBD_...).
  Keys tables are in k_csdk.c (numworks_keypad, casio_keypad, ti84_keypad, ti83_keypad): VK_DIRECT keys
  return code[0] (normal), code[1] (shift), code[2] (alpha) without translation.
Clipboard: SDL2 builds use the SDL clipboard, SDL 1.2 host builds call
wl-paste/wl-copy (Wayland), xclip or xsel (X11), powershell.exe/clip.exe (WSL), pbpaste/pbcopy (Mac),
so install xclip (or xsel, wl-clipboard) on Linux. The web target uses navigator.clipboard
and falls back to a text dialog if the browser refuses access.
PC Shift and Ctrl keys: held down they modify the keys typed meanwhile like on a PC
(e.g. French keyboard: Shift held + & returns 1), pressed and released alone they act like
before (Shift: calculator shift for the next key, Ctrl: previous behavior).
