# csixtyfour

A C64 emulator featuring a basic but complete 6510 CPU emulation, basic colored VIC-II emulation (40x25 Text Mode), I/O, ROM, and memory emulation, capable of running BASIC.   
  
## Supported Platforms
  
Although the core emulation works on any platform, I chose WinAPI for the graphical interface. Since there is no universal GUI API, I decided to implement the GUI specifically for Windows rather than dealing with X11 or Wayland on Linux, X11 on OpenBSD, FreeBSD, and NetBSD, or AppKit on macOS (which is a nightmare to work with in C).  
  
I'd like to thank Microsoft for making WinAPI usable from C.  
  
If you'd like to contribute, feel free to open a PR to implement support for Linux (X11 or Wayland), OpenBSD (X11), FreeBSD (X11), NetBSD (X11), or macOS (AppKit).  
  
For now, since the graphical interface is only implemented for Windows, I will only be distributing the Windows version.  
  
## Screenshots
  
**Windows:**  
  
<img width="1327" height="811" alt="image" src="https://github.com/user-attachments/assets/bd6d3025-3449-44d0-8ef4-9ca64e853291" />    

Paste code with `CTRL + V `:  
   
```basic
NEW
10 SYS 58692
20 POKE 53281,0
30 FOR X=0 TO 39
40 POKE 1024+X,160:POKE 55296+X,7
50 POKE 1984+X,160:POKE 56256+X,7
60 NEXT
70 FOR Y=1 TO 23
80 POKE 1024+40*Y,160:POKE 55296+40*Y,5
90 POKE 1063+40*Y,160:POKE 55335+40*Y,5
100 X=Y+7
110 POKE 1024+40*Y+X,160:POKE 55296+40*Y+X,2
120 POKE 1062+40*Y-X,160:POKE 55334+40*Y-X,2
130 NEXT
140 GOTO 140
RUN
```  
  
  
**Wine (Unix):** 
   
<img width="1265" height="860" alt="image" src="https://github.com/user-attachments/assets/2f9d4485-5c36-4620-934f-948c01311f56" />  
   
### Machine ROM Software  
basic.bin, kernal.bin and characters.bin: https://www.zimmers.net/anonftp/pub/cbm/firmware/characters/  
  
To combine the ROM files:  
cmd:`copy /b basic.bin+kernal.bin+characters.bin c64.rom`  
unix:`cat basic.bin kernal.bin characters.bin > c64.rom`  
  
### Documents
https://c64os.com/post/6502instructions  
https://www.c64-wiki.com/wiki/Opcode  
https://www.c64-wiki.com/wiki/Kernal#Functions  
https://c64os.com/post/introducingthekernalrom  
https://www.lemon64.com/forum/viewtopic.php?t=69297  
https://mem64.awsm.de/ 
https://www.c64-wiki.com/wiki/CIA  
https://c64os.com/post/howthekeyboardworks
https://en.wikipedia.org/wiki/MOS_Technology_VIC-II
https://github.com/bdgscotland/c64-kb/blob/main/docs/hardware/vic-ii-reference.md
https://www.c64-wiki.com/wiki/Color_RAM
https://www.c64-wiki.com/wiki/Page_208-211
https://www.c64-wiki.com/wiki/VIC#VIC-II
