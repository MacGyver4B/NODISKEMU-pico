NODISKEMU
=========

SD/MMC to IEEE-488 interface/controller
---------------------------------------

Deutsche Fassung: [LIESMICH.md](LIESMICH.md)

Introduction
------------

NODISKEMU is firmware, used in hardware designs like petSD, petSD+ or
Dave Curran's pet microSD that allows the IEEE-488 bus to access
SD cards  - think of it as a CBM 2031 with a modern storage medium instead
of disks. The project was inspired by (and uses a few bits of code from)
MMC2IEC[1] by Lars Pontoppidan and once ran on the same hardware before it
grew too big for the ATmega32 used there.

Currently, the firmware provide good DOS and file-level compatibility with CBM
drives, but much work remains.  Unless specifically noted, anything that tries
to execute code on the device will not work, this includes every software
fastloader.

NODISKEMU is a fork of sd2iec[2] by Ingo Korb (et al.) and is not intended to
be used on devices equipped with a Commodore serial bus, such as MMC2IEC,
SD2IEC or uIEC. Though most code still persists, compilation for these targets
may break at any time or is already broken. You better keep using sd2iec
for those.

1. http://pontoppidan.info/lars/index.php?proj=mmc2iec
2. http://sd2iec.de


Are you kidding me?
-------------------

This actually **IS** a disk emulator, isn't?

NODISKEMU does not emulate any particular vintage Commodore disk drive.
It neither emulates a 6502 CPU nor does it run any Commodore DOS.
It's just a storage solution that is capable to interact on low level
functions such as OPEN or TALK and interprets commands sent to channel 15
in a way similar to other drives.

The deeper meaning of this name is to clarify that there actually are
and ever will be some differences compared to real floppy drives.


Supported cards
---------------
MMC, SD and SDHC cards (resp. microSD/microSDHC cards) are supported,
formatted with either FAT16 or FAT32.

SDXC, microSDXC or ex-FAT won't work.

If your card refuses to work, try to format it with SD Formatter 4.0,
freely available for Windows and Mac from
https://www.sdcard.org/downloads/formatter_4/


Compatibility (IEEE-488)
------------------------

### Known good ###

Devices with IEEE-488 bus are compatible with any CBM/PET computer
equipped with either BASIC 2, BASIC 4 or BSOS.

The CBM-II series are fully supported, however you might want to
upgrade to a recent KERNAL because the older ones contain a couple
of bugs. The PROXA 7000 extension is fully supported.

OS-9 on the SuperPET is reported to boot from the FAT filesystem, but not
from disk images.

### Issues ###

The original PET equipped with BASIC 1 is not compatible because of its
hopelessly broken IEEE routines.

There are known issues with printer interfaces by Ultra Electronic or
several clones of them, including mine.

### Untested ###

Tests are still missing for the Z-RAM card (a Z80 CP/M board)
and the softbox by Small Systems Engineering, Ltd. which is a Z80 CP/M
computer attached to the IEEE-488 bus.


Directories
-----------

petSD's default unit number became 11 in order to avoid any conflicts
with CBM 8296 built-in drives which usually are set to 8. You may even
use a further disk drive as unit 9 without any conflicts to petSD's 11.

Displaying directories works as usual, either the BASIC 2 way with

```
LOAD"$",11
LIST
```

or `CATALOG` for BASIC 4. You can abbreviate to `cA` and specify the
unit address:

```
cAu11
```

There are however some more advanced features:

### Directory filters ###

To show only directories, both =B (CMD-compatible) and =D can be used.
On a real Commodore drive D matches everything.
To include hidden files in the directory, use *=H - on a 1541 this doesn't
do anything. NODISKEMU marks hidden files with an H after the lock mark,
i.e. "PRG<H" or "PRG H". On FAT a file is hidden by the hidden attribute.

### Unclosed files ###

A file that is being written, or that was never closed (power loss,
reset), is listed with a `*` in front of its type ("*SEQ"), like on a
Commodore drive. Opening it for reading gives `60,WRITE FILE OPEN`, the
modify mode (`,M`) reads it anyway. Images keep the mark in the
directory entry as CBM DOS does, on FAT it is the system attribute: set
when the file is opened for writing or appending, removed on CLOSE.
On a PC `attrib -s` removes it. REL files are never marked.

CMD-style "short" and "long" directory listings with timestamps are supported
("$=T"), including timestamp filters. Please read a CMD manual for a complete
description of the syntax, two basic examples are provided here:

Short format:
```
LOAD"$=T",11
LIST
```

Long format:
```
LOAD"$=T:*=L",11
LIST
```

### Partition directory ###

The CMD-style partition directory ($=P) is supported, including filters
($=P:S*). All partitions are listed with type "FAT", although this could
change to "NAT" later for compatibility.

### Printing the directory ###

This example assumes a printer attached as unit 4:

```
LOAD "$",11
OPEN 4,4:CMD 4
LIST
PRINT#4:CLOSE 4
```


Sending Disk Commands
---------------------

BASIC 2 has only a very limited number of disk commands built-in:
`LOAD, SAVE, VERIFY, OPEN, CLOSE, GET#, INPUT#` and `PRINT#`.
For anything else beyond basic loading and saving programs and displaying
the directory, you have to send disk commands to the command channel 15
of the drive.

This can be done in two ways, either by appending the command to the OPEN
command or by sending it separately with the PRINT# command. An an example:

```
OPEN1,11,15,"CD:DIRNAME":CLOSE1
```
This opens the logical channel 1 on device 11 and sends the string `CD:DIRNAME`
to the command channel 15.

BASIC 4 adds some more advanced commands such as `CATALOG`. BASIC parses the
given parameters and builds a command string which is then sent to the command
channel 15, so it's just a more convenient wrapper for sending disk commands
but it doesn't add any DOS functions, they're still all processed inside the
disk drive.

However, even though BASIC 4 knows some more disk commands, they're kind of
limited in their usage. The most advanced and most comfortable way is to use a
so called DOS wedge. It cannot be used inside programs, only in direct mode.

Preceed any disk command with a `@` or a `>`, everything after that will be
sent to the command channel 15, e.g.:

```
@CD:DIRNAME
```

A loadable DOS wedge (as a terminate and stay resident program) is available
from http://petsd.net/wedge.php for CBM/PET computers with BASIC 2 and BASIC 4
and from http://cbm2wedge.sourceforge.net for the CBM-II series.

Better yet, get an updated editor ROM with built-in wedge[1] or upgrade your
CBM 8296 to BSOS[2] to have the wedge available right from the start after
power-on.

1. http://www.6502.org/users/sjgray/projects/editrom
2. https://github.com/Edilbert/BSOS


Retrieving the Disk Status
--------------------------

If an error occurs, a red LED of the drive flashes to indicate an error. To
get the error message, you have to retrieve the disk status by reading from
channel 15.

Unfortunately, BASIC 2 has no built-in command for this purpose, so it's
rather cumbersome:

```
10 OPEN1,11,15
20 INPUT#1,E,E$,T,S
30 PRINT E;E$;T;S
40 CLOSE1
```

`INPUT` doesn't work in direct mode, so you'll really have to write a short
program to retrieve and display the disk status.

BASIC 4 does it better, it includes the pseudo variables `ds` and `ds$` which
it updates after disk operations from status channel 15. However, it misses
some changes occasionally so if you depend on really getting the current disk
status you're stuck with the old-fashioned way.

Again, the most comfortable way is to use a DOS wedge. Just hit `@` followed
by RETURN and you'll get always the current disk status.


Long File Names
---------------
Long file names (i.e names not within the 8.3 limits) are supported on
FAT. A name longer than 16 characters is shortened for the Commodore:
it keeps its beginning, a `~` (shown as pi on the PET), the last four
characters before the extension and the extension, e.g.
`Waterloo2-Language-No6702-1.d64` is listed as `Waterlo~02-1.d64`. This
shortened name can be used to open the file; swap lists use it, too.
Up to version 1.3.1 the 8.3 short name (`WATERL~1.D64`) was used
instead. If you use anything but ASCII characters
on the PC or their PETSCII equivalents on the Commodore you may
get strange characters on the other system because the LFN use
Unicode characters on disk, but NODISKEMU parses only the low byte
of each character in the name.


Valid FAT Filenames
-------------------
Valid characters for filenames on the FAT filesystem have an ASCII code
greater or equal 32 (space) and less or equal 126 ('~'). In general,
no control codes are allowed, only 7 bit ASCII characters minus some
special characters. These forbidden characters are:

        " * , / \ : = ? @


Furthermore, neither space nor the full stop ('.') are not allowed as first
or last character of a filename. If a filename contains any illegal
characters, they are written as `{$xx}` with their PETSCII code unless an
x00 file is written, see "XEnum" below.


Changing the Device Address
---------------------------
After power on, the device address gets restored from the EEPROM. If the
device has jumpers or switches to set the address, it will take this
setting if a change is detected compared to the last setting during power-on.

There are up to four ways to change the device address:

1. U0 command (see there)
2. Hardware (jumper or switches)
3. LCD menu system
4. NODISKEMU.CFG, see "Multiple drives" below

Hardware jumpers are only read after power-on, a reset or power
cycle is required to apply any changes.

If there are conflicting situations (e.g. hardware jumpers set to address 10
but address 9 stored in EEPROM), the last change or command sets the address.


EEPROM file system
------------------
**WARNING**: The EEPROM file system is a newly-implemented file system
that may still contain bugs. Do not store data on it that you cannot
afford to lose. Always make sure that you have a backup. Also, the
format may change in later releases, so please expect that the
partition may need to be erased in the future.

Devices running NODISKEMU always have an EEPROM to store the system
configuration, but on some devices this EEPROM is much larger than
required. To utilize the empty space on these devices (currently any
microcontroller with at least 128K of flash), a special EEPROM file
system has been implemented. This can for example be used to store a
small file browser or fast loader so it can be used independent of the
storage medium that is currently inserted.

The EEPROM file system will always register itself on the last
partition number (see "Partitions" below). You can check the list of
partitions ("$=P") to find the current partition number of the EEPROM
file system or use the alias function (see below) to access it.

To simplify calculations, block numbers on the EEPROMFS are calculated
using 256 bytes per block instead of the usual 254 bytes as used by
Commodore drives. Internally, the allocation is even more fine-grained
(using 64 byte sectors), which means that the number of free blocks
shown on an empty file system may be less than the sum of the number
of blocks of all files on a full file system.

The EEPROM file system does not support subdirectories. It can be
formatted using the N: command as usual, but the disk name and ID are
ignored. The capacity of the EEPROM file system varies between
devices: On AVR devices it is 3.25 KBytes and at most 8 files can be
stored on it. On a2iec, the file system can hold 7 KBytes and at most
16 files can be stored on it. The actual number of files that can be
stored depends on the length of the files, longer files need more than
one directory entry.


Partitions
----------

NODISKEMU features a multi-partition support similar to that of the CMD
drives. The partitions (which may be on separate drives for some hardware
configurations) are accessed using the drive number of the commands
sent from the computer and are numbered starting with 1. Partition 0
is a special case: Because most software doesn't support drive numbers
or always sends drive number 0, this partition points to the currently
selected partition. By default, accesses to partition 0 will access
partition 1, this can be changed by sending "CP<num>" over the command
channel with <num> being an ASCII number from 1 to 255. "C<Shift-P"
(0x42 0xd0) works the same, but expects a binary partition number as the
third character of the command.

To allow a "stable" access to the EEPROM file system no matter how
many partitions are currently available, a special character has been
introduced that will always access the EEPROM file system (if
available). When NODISKEMU sees a "!" character where it expects a
partition number and the "!" character is directly followed by a colon
(i.e. "!:"), it will access the EEPROMFS if available. Direct access
using the assigned partition number is of course still
available. Additionally "$!" will always load the directory of the
EEPROM file system partition (if available), similar to "$1" to "$9"
for partitions 1 to 9.


Multiple drives
---------------

With the build option `CONFIG_MULTIDRIVE` (enabled in `config-petSD+`),
a single device can answer on up to 4 bus addresses at the same time.
Each address is either a single drive or a dual drive with drive 0 and
drive 1, like a CBM 4040, 8050 or 8250, so there are up to 8 drives on
one SD card. Each drive points to a directory or to a disk image.

Without a configuration file nothing changes: the device behaves like a
single drive at the address stored in the EEPROM.

### NODISKEMU.CFG ###

The drives are configured in the text file `NODISKEMU.CFG` in the root
directory of the card, one line per drive. Version 1.3.0 read
`PETSD.CFG`; when coming from it, rename the file (the lines work
unchanged). The name can be changed in a build with
`CONFIG_MD_CONFIG_FILE`.

```
# NODISKEMU drives
8:0  = /
8:1  = /GAMES
9:0  = /WORK
10:0 = /CBM8050/DISK1.D80
10:1 = /CBM8050/DISK2.D80
```

Rules:

- `address:drive = path`, blanks around `:` and `=` are allowed.
- Addresses 4 to 30, drive 0 or 1, at most 4 devices.
- A device needs drive 0, a line for drive 1 makes it a dual drive.
- The path starts at the root directory of the card and names a
  directory or a disk image. Names are written as a PC shows them,
  long names in full, e.g. `/My Collection/Waterloo2-Language-1.d64`.
  Upper and lower case do not matter, the maximum length is 112
  characters. Wildcards are not possible.
- 8.3 short names like `/COLLEC~1` still work, but should not be used:
  they depend on the order in which the files were created and on the
  operating system, so a restored backup of the card can silently point
  to a different directory.
- A path to a file that is neither a directory nor a disk image is
  rejected like a missing path.
- Every line that does not match this pattern is a comment, usually
  starting with `#`. A comment after a path is not possible, it would
  become part of the path.
- If a drive is listed twice, the first line counts.
- The file is read at power-on and after every card change.

If the path of drive 1 does not exist or is rejected, that drive reports
`74,DRIVE NOT READY`. If the path of drive 0 does not exist, the whole
device is missing. If no device is usable, the legacy single drive mode
with the EEPROM address is used.

### Printer ###

A line `<address> = printer:<path>` makes an address a printer whose
output goes into files on the card, e.g. `4 = printer:/PRINT` (IEEE bus;
addresses 4 to 30, a drive at the same address takes precedence). The
directory must exist, otherwise the root directory is used. Like a real
printer it only listens: there is no error channel.

Print jobs are named after the date and time when a clock is fitted
(20261202-193305.PRT), else PRINT001.PRT, PRINT002.PRT, ... A clock
that reports an invalid time is checked again every 10 seconds, so
jobs are named by date as soon as it becomes valid. A new file
is started by an OPEN with a name (`OPEN4,4,0,"TITLE"`, the name is not
printed) and by data after 30 seconds without any. An OPEN without a
name and its CLOSE never reach the bus, so everything else, also after a
CLOSE, is appended to the last file; nothing gets lost when a program
never closes the printer. Two seconds after the last byte the file is
written to the card.

The files hold the bytes as sent (PETSCII with all control codes) with
one escape: 0x00 0x00 is a 0 byte, 0x00 0x60+n means that the following
bytes came on secondary address n (0 upper case/graphics, 7 upper/lower
case on the Commodore printers; no secondary address counts as 0). It is
written at the start of a file and whenever the secondary address
changes. In a directory listing a .PRT file shows as SEQ, so it can be
read back with OPEN ...,S,R; the extension is hidden like .SEQ.

### Drive numbers ###

With `NODISKEMU.CFG` active, the number in front of the colon is the drive
number of the addressed device, not a partition number:

| Command                 | Meaning                                   |
|-------------------------|-------------------------------------------|
| `$`                     | directory of drive 0, then drive 1        |
| `$1`                    | directory of drive 1                      |
| `NAME` (read)           | search drive 0, then drive 1              |
| `NAME` (write)          | drive 0                                   |
| `0:NAME`, `1:NAME`      | drive 0 or drive 1                        |
| `1:NAME` (single drive) | `74,DRIVE NOT READY`                      |

This matches CBM DOS 2 dual drives, so the BASIC 4 commands work as
expected, e.g. `DIRECTORY D1,U8`, `DLOAD"NAME",D1,U8` or
`COPY D0,"OLD" TO D1,"NEW",U8`. The `C` command copies between drive 0
and drive 1 of the same device.

Beyond CBM DOS, any drive of any address in NODISKEMU.CFG can be named as
`address.drive` in front of the colon, wherever a drive number is
allowed: `C11.0:NEW=8.1:OLD` copies between two addresses without the
computer, `LOAD"9.0:PROG",8`, `OPEN 2,8,2,"11.1:DATA,S,R"`, `S`, `R`,
`CD` and `$11.0` (also without colon, like `$1`) work the same way. An
address that is not configured gives 74,DRIVE NOT READY. Errors are
reported on the channel of the address the command was sent to.

`CD`, `MD` and `RD` take the drive number right after the command:
`CD1:GAMES`, `CD1/GAMES/ACTION/`, `CD1//` (root of the card),
`CD1:_` (left arrow, one level up). Without a number they work on drive 0. Each drive
keeps its own current directory until the next card change or reset,
`NODISKEMU.CFG` is not changed by `CD`.

### Changing addresses ###

- `U0>` and `M-W 119` change the address of the addressed device
  (both drives) until the next card change or reset. An address that is
  already taken or outside 4..30 is rejected with `30,SYNTAX ERROR`.
- `XW` stores the settings in the EEPROM as before. With `NODISKEMU.CFG`
  active, it also writes the new address of the addressed device into
  the file. Only the address field of the lines of that device changes,
  everything else stays as it is. The file is written to `NODISKEMU.TMP`
  first and then renamed.

### LCD menu ###

The main menu entry "Configure drives" replaces "Change device number".
It lists all drives and allows to add and remove devices and drive 1,
to change addresses and to choose a directory or disk image with a file
browser, which writes long names in full. "Save and exit" writes
`NODISKEMU.CFG` line by line, own comments and blank lines are kept.
Without `NODISKEMU.CFG`, changing only the address
stores it in the EEPROM as before and no file is created.

With `NODISKEMU.CFG` active, "Browse files" first asks for the drive to
browse.

### Card change ###

After a card change the configuration of the new card is read. A
command that is still pending for an address which does not exist on
the new card is discarded.

### Limitations ###

- All drives share the FAT file system on the card, and the firmware
  does not check whether a file or directory is in use by another
  drive. Do not write to the same disk image from two drives (each
  drive keeps its own copy of the BAM, blocks can be allocated twice).
  Do not scratch, replace (`@:`) or format (`N`) a disk image that
  another drive has mounted, and do not remove (`RD`) a directory that
  another drive uses: this can damage other files and the file system
  of the whole card.
- The status display shows addresses 8 to 11 only, see "Status
  display".
- Fast loaders (IEC only) are untested with more than one drive.
- The disk swap list (`XS`, `AUTOSWAP.LST`, swap buttons) is currently
  disabled in the firmware, with or without multiple drives.


x00 files
---------

P00/S00/U00/R00 files are transparently supported, that means they show
up in the directory listing with their internal file name instead of the
FAT file name. Renaming them only changes the internal name. The XE
command defines if x00 extensions are used when writing files, by
default NODISKEMU doesn't create x00 container files.

Without x00, characters that would be illegal for FAT filenames are
written as `{$xx}` (see "XEnum"). An x00 file is written anyway when the
FAT name of a new file exists already (FAT does not tell A from a).

Parsing of x00 files is always enabled even when writing them is not.

x00 files are recognized by checking both the extension of the file
(P/S/U/R with a two-digit suffix) and the header signature.


Disk Images
-----------

Disk images are recognized by their file extension and their file size:

        Extension  Drive                    Size (with error info)
        .D64/.D41  1541, 2031, 4040         174848 (175531)
        .D67       2040/3040 (DOS 1)        176640
        .D71       1571                     349696 (351062)
        .D80       8050                     533248 (535331)
        .D81       1581                     819200
        .D82       8250, SFD-1001           1066496 (1070662)
        .DNP       CMD native partition     a multiple of 65536

`HEADER"NAME.D64",Ixx` (`N:NAME.D64,xx`) on a FAT drive creates a new,
formatted image (see "N"); images of the D9060/D9090 hard disks (.D60,
.D90) can be created that way but not mounted yet. If the image has an
error info block appended it will be used to simulate read errors.
Writing to a sector with an error will always work, but it will not
clear the indicated error. D81 images with error info blocks are not
supported.

Warning: There is at least one program out there (DirMaster v2.1/Style by
THE WIZ) which generates broken DNP files. The usual symptom is that
moving from a subdirectory that was created with this program back to
its parent directory using CD:_ (left arrow) sets the current directory
not to the parent directory, but to an incorrect sector instead. A
workaround for this problem in NODISKEMU would require an unreasonable
amount of system resources, so it is recommended to avoid creating
subdirectories with this version of DirMaster. It is possible to fix
this problem using a hex editor, but the exact process is beyond the scope
of this document.

REL files
---------

REL (relative) files work as on the Commodore drives, in disk images as
well as on FAT: create one with its record length
(`DOPEN#2,"NAME",L64` or `OPEN2,8,2,"0:NAME,L,"+CHR$(64)`), choose a
record with `RECORD#` (the `P` command), then read and write records.

In disk images NODISKEMU follows the DOS of the drive type:

- D64/D41, D71 and D80 as the 1541/4040, 1571 and 8050: side sectors
  only, at most 720 data blocks per file.
- D81 and D82 as the 1581 and 8250: with a super side sector, so a file
  can fill the whole disk.
- D67 (DOS 1) has no REL files, and DNP images do not support them.

Reading follows what is on the disk, so a REL file from any of these
drives can be read. `C` copies REL files record by record (see "C"),
and `V` checks and repairs them (see "V").

On FAT a REL file is stored as `name[rsNN].rel` (default), with the
record length NN as a decimal number in the name and the records
without any header, one after the other. CIT writes and reads the same
format (see "CIT"), so you can copy a REL file between the card and a
disk image on a PC. Example: a file "KUNDEN" with 64 byte records is
`kunden[rs64].rel` on the card and shows up as `"KUNDEN" REL` in the
directory. With XE1 or XE2 it is an R00 file instead, with the record
length in the x00 header (`kunden.r00`). Like the drives, a new or grown
file is filled with empty records ($FF) up to the end of its last 254
byte block. Old files `NAME.REL` with the record length in their first
byte can still be read.


CIT
---

CIT (Commodore Image Tools, program name `cit`) by Stefan (natas,
MacGyver4B) creates, looks into, converts and repairs Commodore disk
images on a PC: D64, D67, D71, D80, D81, D82 and more. It runs on
Windows, Linux and macOS, and in a browser without installation:

- Source and description: https://github.com/MacGyver4B/CIT
  (MIT license; Linux and macOS: `make`)
- Windows: `cit.exe` from the releases of that repository
- Browser: https://macgyver4b.github.io/CIT/

NODISKEMU and CIT follow the same rules: `V` validates an image as
`cit --repair` does (`cit --check` only reports), and REL files on FAT
use the same names (`name[rsNN].rel`). So you can check or repair an
image on the PC, or move files between the card and an image, without
loss.


X-IMG disk imager
-----------------

With `CONFIG_XIMG` (enabled in `config-petSD+`) a whole disk is copied
between a CBM drive on the IEEE bus (4040, 8050, 8250, SFD-1001) and an
image on the card (D64, D80, D82), in both directions; the hard disks
D9060 and D9090 are backed up as D60/D90. The PET stays the
bus controller and runs `tools/ximg/ximg4.prg`; the track data go from
the floppy to the card directly. See `tools/ximg/README.md` (German) for
the program and the `X-IMG:` commands. So far tested in VICE with true
drive emulation only.


Large buffers
-------------

To support commands which directly access the storage devices support
for larger buffers was added. A large buffer can be allocated by
opening a file named "##<d>" (exactly three characters" with <d> replaced
by a single digit specifying the number of 256-byte buffers to be
chained into one large buffer - e.g. "##2" for a 512 byte buffer,
"##4" for 1024 bytes etc. Unlike a standard buffer where the read/write
pointer is set to byte 1, a large buffer will start with the r/w pointer
pointing to byte 0 because that seems to be more sensible to the author.

If there aren't enough free buffers to support the size you requested
a 70,NO CHANNEL message is set in the error channel and no file is
opened. If the file name isn't exactly three bytes long a standard
buffer ("#") will be allocated instead for compatibility.

The B-P command supports a third parameter that holds the high byte
of the buffer position, For example, "B-P 9 4 1" positions to byte
260 (1\*256+4) of the buffer on secondary address 9.


LCD file browser
----------------

The LCD file browser uses available sector buffers to cache directory entries.
Even one free buffer is sufficient. If a directory is larger than the cache,
continue with NEXT or PREV to load the adjacent entries automatically.
"Reading..." indicates a reload; this rescans the directory to preserve
directory/image/name sorting on FAT. Disk images retain their native order.
Browser buffers are released before changing directories or mounting images.

Pressing SELECT on a regular file closes the entire menu and returns to the
status screen, on both FAT and inside disk images. Selecting a directory or
disk image enters it as usual. "Return to main menu" still returns to the
main menu.

Holding SELECT for about a second leaves the menu at once, from the file
browser and from the main menu. On a directory or disk image it first
enters it, as a short press does. A short press is acted on when the
button is released, so it can be told apart from a long one. A directory
chosen this way is used until the next card change or restart,
`NODISKEMU.CFG` is not changed.

Names are shown as the PET lists them: in capitals, or in mixed case for
names with shifted letters (mixed-case names from a PC). Backslash, up
arrow, left arrow and pi get their own characters, any other graphics
character shows as a checkered block. Long names are shortened to 16
characters as in the directory (see "Long File Names"); when a line stays
highlighted for a second, the full name (up to 40 characters) scrolls
through it.

Holding PREV or NEXT accelerates navigation after two and four seconds,
with repeat intervals of 150, 80 and 40 ms. Releasing the key or changing
direction restarts the initial speed.


Status display
--------------

On a 20x4 display the status screen shows the drives of addresses 8 to 11,
one per line. The last column holds the bus name (IEEE or IEC) written
vertically, the column before it a small mark for the kind of drive:

        #08                I
        #09                E
        #10:1 T018 S00    4E
        #11:0/ARBEIT      FE

- `#10:1` is address and drive. The `#` turns into a bar while the
  computer accesses that drive and stays for one second after the last
  access, so it works as an activity light per drive.
- The small mark in the second last column (drawn smaller than the
  other characters) is F for a FAT directory, P for a DNP image, or the
  last digit of the Commodore drive of a disk image: 4 for D64 (4040,
  1541; also D41 and D67), 7 for D71 (1571), 0 for D80 (8050), 1 for
  D81 (1581), 2 for D82 (8250). Addresses without a drive of this
  device have no mark.
- For a disk image the line shows track and sector, for a FAT drive the
  directory. Long paths, the name of an open file and error texts scroll
  through the line.
- An address without a drive of this device is left to the IEEE bus. If
  another drive answers there, the line shows what the computer does
  with it: the bytes of its OPEN and of channel 15 are read along,
  strictly passively.

The view has room for four addresses only: drives at address 12 and above
and the printer (see "Printer") work, but do not show up. Smaller
displays keep the previous status screen.


Diagnostics
-----------

Because some SD slots seem to suffer from bad/unreliable card detect
switches a test mode for this has been implemented on the units that
have SD card support. To enable this test mode, hold down the PREV
button during power-up.

Devices with built-in LCD support (read: petSD+) will show their
diagnostics on the display if the menu system is enabled (see also:
XM command).

On petSD+, keep PREV held until the startup check has
completed to enter diagnostics, or NEXT to adjust LCD contrast.

The further notes apply only for devices without built-in LCD support
(read: old petSD and pet microSD):

The red (dirty) LED will reflect the card detect status - if the LED
is on the card detect switch is closed. Please note that this does not
indicate successful communication with the card but merely that the
mechanical switch in the SD card slot is closed.

On units with two NODISKEMU-controlled LEDs, the green (busy) LED will
indicate the state of the write protect switch - if the LED is lit,
the write protection is on. Due to the way the write protect notch
works on SD cards, the indication is only valid when the card is fully
inserted into the slot.

To exit from the diagnostic mode, power-cycle the device or push the
NEXT button once.


Other important notes
---------------------

- When you hold down the disk change (forward) button during power
  on the software will use default values instead of those stored
  in the EEPROM. (TODO: currently deactivated)
- File overwrite (@foo) is implemented by deleting the file first.
- File sizes in the directory are in blocks (of 254 bytes), but
  the blocks free message actually reports free clusters. It is
  a compromise of compatibility, accuracy and code size.
- If known, the low byte of the next line link pointer of the directory
  listing will be set to (filesize MOD 254)+2, so you can calculate the
  true size of the file if required. The 2 is added so it can never be
  mistaken for an end marker (0) or for the default value (1, used by at
  least the 1541 and 1571 disk drives).
- If your hardware supports more than one SD card, changing either one
  will reset the current partition to 1 and the current directory of
  all partitions to the root drive. Doing this just for the card that
  was changed would cause lots of problems if the number of partitions
  on the previous and the newly inserted cards are different.
- If you are the author of a program that needs to detect NODISKEMU for
  some reason, DO NOT use M-R for this purpose. Use the UI command
  instead and check the message you get for "nodiskemu" instead.


Reference of Disk Commands
--------------------------

### B-A/B-F ###

        B-A: drive track sector
        B-F: drive track sector

Allocate or free a block in the BAM of a mounted image, as a Commodore
drive does: B-A allocates the block if it is free, otherwise it
allocates nothing and reports `65,NO BLOCK` with the next free block
(later on the same track, then the following tracks), or
`65,NO BLOCK,00,00` when the disk is full. B-F never reports an error.
A FAT directory has no blocks to allocate: B-A reports
`65,NO BLOCK,00,00` there, B-F does nothing.


### B-P ##

        B-P: channel position

Set the Buffer-Pointer associated with the given channel to a new value.
`B-P: 2 1` sets channel 2 pointer to the beginning of the data area in the
direct access buffer.


### B-R/B-W ###

        B-R: channel drive track sector
        B-W: channel drive track sector

Reads and writes blocks the clumsy way. Use U1/U2 instead for new programs.


### C ###

File copy command, should be CMD compatible. The syntax is

        C[partition][path]:targetname=[[partition][path]:]sourcename[,[[p][p]:]sourcename...]

You can use this command to copy multiple files into a single target
file in which case all source files will be appended into the target
file. Parsing restarts for every source file name which means that
every source name is assumed to be relative to the current directory.
You can use wildcards in the source names, but only the first
file matching will be copied.

Copying REL files should work, but isn't tested well. Mixing REL and
non-REL files in an append operation isn't supported.

With drive numbers only, as on the Commodore dual drives (BASIC 4.0:
COPY D0 TO D1 sends "C1=0"), all files of a drive are copied, keeping
their names: "C1=0" or, between any two drives, "C11.0=8.1".
Subdirectories are left out. A name pattern and type filter as with
LOAD"$" limit the copy to the matching files: "C1=0:LOG*=S" (all SEQ
files starting with LOG), "C9.1=9.0:GAME" (one file, same name);
62,FILE NOT FOUND if none matches. "$0:LOG*=S" (see "$") tells
beforehand how many that are. A name that is already on the target ends
the copy with 63,FILE EXISTS (the files before it are copied); the same
drive on both sides gives 64,FILE TYPE MISMATCH.


### CD ###

CD (change directory) is used to select the current directory and to
mount or unmount disk images. Subdirectory access is compatible to the
syntax used by the CMD drives, although drive/partition numbers are
completely ignored.

Quick syntax overview:

Command        | Remarks
---------------|------------------------------------------------------------
`CD:_`         |changes into the parent dir (_ is the left arrow on the PET)
`CD_`          |ditto
`CD:foo`       |changes into foo
`CD/foo`       |ditto
`CD//foo`      |changes into \foo
`CD/foo/:bar`  |changes into foo\bar
`CD/foo/bar`   |ditto

You can use wildcards anywhere in the path. To change into an disk
image the image file must be the last component in the path, either
after a slash or a colon character.

To mount/unmount image files, change into them as if they were a directory
and use CD:_ (left arrow on the PET) to leave.
Please note that image files are detected by file extension and file size
and there is no reliable way to see if a file is a valid image file.

### CP, C\<Shift-P> ###

This changes the current partition, see "Partitions" above for details.

### D ###

Duplicate, as on the Commodore dual drives (BASIC 4.0: BACKUP D0 TO D1
sends "D1=0"): copies a whole disk image sector by sector onto another
image of the same type and size, "D1=0" from drive 0 to drive 1 or,
between any two drives, "D11.0=8.1" (see "Drive numbers").
The target is overwritten completely, including its name and ID.

Errors: 31,SYNTAX ERROR without "=", 74,DRIVE NOT READY for a drive that
is not there, 64,FILE TYPE MISMATCH unless both drives hold images of
the same type and size (a FAT directory cannot be duplicated, use C),
26,WRITE PROTECT ON for a read-only target image.

The direct sector access of earlier versions (DI, DR, DW on raw
storage sectors) has been removed.

### $ ###

Counts directory entries and reports the free space without loading
a directory, so a BASIC program in memory stays:

        PRINT#15,"$9.0:LOG*=S":INPUT#15,E,E$,T,S

The syntax is that of LOAD"$...": drive, name pattern, type filter
(=P, =S, =U, =R, =C, =D). E$ is the "BLOCKS FREE" line of the
directory, VAL(E$) the number of blocks; T*256+S is the number of
matching entries (hidden ones not counted), so "$:NAME" tells if a
file is there. Example: "00,661 BLOCKS FREE.,00,03".

On a FAT drive with more than 65535 blocks free the number stays at
65535 and the share free is added, in the directory as well:
"65535 BLOCKS FREE. 97.32%".


### G-P ###

Get partition info, see CMD FD/HD manual for details. The reported
information is partially faked, feedback is welcome.


### MD ###

Makes (creates) a directory. MD uses a syntax similar to CD and
will create the directory listed after the colon (:) relative to
any directory listed before it.

`MD/foo/:bar` creates bar in foo

`MD//foo/:bar` creates bar in \foo


### M-R, M-W, M-E ###

When no file is set up using XR, M-R will check a small internal
table of common drive-detection addresses and return data that
forces most of the supported fast loaders into a compatible mode
(e.g. 1541 mode for Dreamload and ULoad Model 3, disabled
fastloader for Action Replay 6). If the address is not
recognized, more-or-less random data will be returned.

  Unfortunately GEOS reads rather large parts of the drive ROM
using M-R to detect the drive, which cannot be reasonably added
into the internal table. To enable the GEOS drive detection to
work properly with NODISKEMU and to allow switching between
1541/71/81 modes, file-based M-R emulation has been implemented.
If a file has been set up as M-R data source using the XR
command, its contents will be returned for M-R commands that try
to read an address in the range of $8000-$ffff. The ROM file
should be a copy of the ROM contents of a 1541/71/81 drive (any
headers will be skipped automatically), its name must be 16
characters or less. When an M-R command is received, the file
will be searched in three locations on the storage medium:

1. in the current directory of the current partition
2. in the root directory of the current partition
3. in the root directory of the first partition

The internal emulation table will be used if the file wasn't found
in any of those locations or an error occurred while reading
it. Please be aware that the ROM file is ONLY used for M-R
commands. Except for some very specific situations where drive
detection fails (e.g. GEOS) it will probably decrease compatibility
of NODISKEMU because most of the implemented fast loaders will only
recognize the 1541 variation of the loader.

Memory writing knows about the address used for changing the device
address on a 1541 and will change the address of NODISKEMU to the
requested value. It will also check if the transmitted data
corresponds to any of the known software fastloaders so the correct
emulation code can be used when M-E is called.


### N ###

New (format) a disk image. The corresponding BASIC 4 command is
`HEADER`.

`N:name,id` formats the mounted disk image (`N:name` without an id
only clears the directory). This command will be ignored for DNP images
unless the current directory is the root directory of the DNP image.

`N:NAME.EXT,id` with the extension of a disk image creates a new image
file and formats it; the disk name is the file name without the
extension. Known types: D64 (D41), D67, D71, D81, D80, D82 and the hard
disks D60 (D9060) and D90 (D9090). The id is required, an existing file
gives `63,FILE EXISTS`.

- On a FAT directory the image is created there and not mounted:
  a program that sends this usually wants to handle that itself.
- On a drive with a mounted image the new file is created next to it
  and replaces it, like a fresh disk inserted and formatted.

Floppy images get a full format (every block cleared). The hard disk
images only get their structure (quick format), and they can't be
mounted yet: on a drive with a mounted image `N:` then reports
`79,IMAGE FILE INVALID` and leaves the drive in the directory of the
new file.


### P ###

Positioning doesn't just work for REL files but also for regular
files on a FAT partition. When used for regular files the format
is `"P"+chr$(channel)+chr$(lo)+chr$(midlo)+chr$(midhi)+chr$(hi)`
which will seek to the 0-based offset `hi*2^24+midhi*65536+256*midlo+lo`
in the file. If you send less than four bytes for the offset, the
missing bytes are assumed to be zero.


### R ###

Renames a file. Notice that the new name comes first!

        R:NEWNAME=OLDNAME

Renaming files should work the same as it does on CMD drives, although
the errors flagged for invalid characters in the name may differ.


### RD ###

RD (remove directory) can only remove subdirectories of the current directory.

`RD:foo` deletes foo


### S ###

Scratches (deletes) a file.

`S:DELETEME,METOO` deletes `DELETEME` and `METOO`.

Name matching is fully supported, directories are ignored.
Scratching of multiple files separated by , is also supported with no
limit to the number of files except for the maximum command line length
(usually 100 to 120 characters).


### T-R and T-W ###

If your hardware features RTC support the commands T-R (time read) and T-W
(time write) are available. If the RTC isn't present, both commands return
30,SYNTAX ERROR,00,00; if the RTC is present but not set correctly T-R will
return 31,SYNTAX ERROR,00,00.

Both commands expect a fourth character that specifies the time format
to be used. T-W expects that the new time follows that character
with no space or other characters in between. For the A, B and D
formats, the expected input format is exactly the same as returned
by T-R with the same format character; for the I format the day of
week is ignored and calculated based on the date instead.

The possible formats are:

- "A"SCII: "SUN. 01/20/08 01:23:45 PM"+CHR$(13)
  The day-of-week string can be any of "SUN.", "MON.", "TUES", "WED.",
  "THUR", "FRI.", "SAT.". The year field is modulo 100.

- "B"CD or "D"ecimal:
   Both these formats use 9 bytes to specify the time. For BCD everything
   is BCD-encoded, for Decimal the numbers are sent/parsed as-is.

Byte        | Value
------------|----------------------------------------------------------------
           0| Day of the week (0 for Sunday)
           1| Year (modulo 100 for BCD; -1900 for Decimal, i.e. 108 for 2008)
           2| Month (1-based)
           3| Day (1-based)
           4| Hour   (1-12)
           5| Minute (0-59)
           6| Second (0-59)
           7| AM/PM-Flag (0 is AM, everything else is PM)
           8| CHR$(13)


When the time is set a year less than 80 is interpreted as 20xx.
Years after 2099 are not supported. T-W rejects out-of-range years with
31,SYNTAX ERROR,00,00.

- "I"SO 8601 subset: "2008-01-20T13:23:45 SUN"+CHR$(13)
  This format complies with ISO 8601 and adds a day of week
  abbreviation using the same table as the A format, but omitting
  the fourth character. When it is used with T-W, anything beyond
  the seconds field is ignored and the day of week is calculated
  based on the specified date. The year must always be specified
  including the century if this format is used to set the time.
  The supported ISO year range is 1980 through 2099.
  To save space, NODISKEMU only accepts this particular date/time
  representation when setting the time with T-WI and no other ISO
  8601-compliant representation.


### U0 ###

  Device address changing with "U0>"+chr$(new address) is supported,
  other U0 commands are currently not implemented.


### U1/U2 ###

Block reading and writing is fully supported while a disk image is mounted.

`U1 channel drive track sector` reads a block,
`U2 channel drive track sector` writes a block


### UI/UJ ###

Soft/Hard reset - UI just sets the "73,..." message on the error channel,
UJ closes all active buffers but doesn't reset the current directory,
mounted image, swap list or anything else.


### U < Shift-J > ###

Real hard reset - this command causes a restart of the AVR processor
(skipping the bootloader if installed). < Shift-J > is character code 202.


### V ###

Validate a mounted disk image (D64/D41, D67, D71, D81, D80, D82; DNP not
yet): the BAM is built anew from the directory, as a Commodore drive does,
with these differences:

- A bad link, a loop or a chain that runs into another file's blocks is
  cut: the last good block gets the link 0/$FF and the block count of the
  entry is corrected. The file that comes first in the directory keeps
  shared blocks. A file without a block of its own stays in the directory
  as DEL pointing to the header, as a hint.
- A loop or a bad link in the directory itself ends the directory there.
- An unclosed file (`*`) is closed if its chain is complete, every block
  is allocated in the old BAM and no closed file has the same name (an
  interrupted `@:` replace); otherwise it is deleted, as CBM DOS always
  does.
- Separator lines (pointing to 0/0 or to the header) and 1581 partitions
  (a range of blocks) are kept.
- REL files: if the data chain and the side sectors are sound, both are
  kept. Broken side sectors are built anew from the data chain (with a
  super side sector on D81/D82); a broken data chain is linked anew in
  the order of sound side sectors. If both are broken, the data stays as
  a USR file and the side sectors as a DEL file of the same name, so
  nothing is lost.

These are the rules of CIT (`cit --repair`, see "CIT"), so an image
validated here and one repaired with CIT come out the same. Still to
come: DNP images and unclosed files on FAT.


X: Extended commands
--------------------

### XEnum ###

Sets the "file extension mode". This setting controls if
files on FAT are written with an x00 header and extension or not.
Possible values for num are:


        0: Never write x00 format files (SEQ/USR/REL with extension, default)
        1: Write x00 format files for SEQ/USR/REL, but not for PRG
        2: Always write x00 format files
        3: Use SEQ/USR/REL file extensions, no x00 header
        4: Same as 3, but also for PRG

If you set mode 3 or 4, extension hiding is automatically enabled.
This setting can be saved in the EEPROM using XW, the default
value is 0 with extension hiding (XE+): a PRG file keeps its plain name,
SEQ, USR and REL files get their type in the FAT name and show up with
that type. An x00 file (mode 2) keeps the full CBM name, its type and the
record length in its header. A setting already stored in the EEPROM
stays.

Without x00 (modes 0, 3, 4 and PRG in mode 1) the CBM name is written as
a FAT name: unshifted letters as a-z, shifted ones as A-Z, every
character without an exact counterpart as `{$xx}` with its PETSCII code
(graphics, Shift-Space, pound, arrows, `" * , / : < = > ? \ |`, `[` and a
blank or dot at the start or end), never as a similar looking character.
SEQ and USR get `.SEQ`/`.USR`, REL files `name[rsNN].rel`, PRG `.PRG` in
mode 4. Reading turns `{$xx}` back into the same bytes, so a file moves
between card, PC and CIT without loss. Shifted letters in a name that
FAT keeps as 8.3 only (no long name) are written as `{$xx}` too, since
8.3 names lose upper/lower case. If the FAT name exists already (FAT
does not tell A from a), that file is written as x00.

For compatibility with existing programs that write D64 files,
PRG files that have D64, D41, D71, D81, D80, D82 or DNP as an extension
will always be written without an x00 header and without
any additional PRG file extension.


### XE+ / XE- ###
Enable/disable extension hiding. If enabled, files in FAT with
a PRG/SEQ/USR/REL extension will have their extension removed
and the file type changed to the type specified by the file
extension - e.g. APPLICATION.PRG will become a PRG file named
"APPLICATION", "README.SEQ" will become a SEQ file named "README".
This flag can be saved in the EEPROM using XW, the default
value is enabled (+); up to version 1.3.1 it was disabled. With it
disabled, a SEQ file written in mode 0 as NAME.SEQ shows up as a PRG
file named "NAME.SEQ".


### XInum ###
Switches the display mode for disk images.
num can be 0, in which case the file will be shown
with its normal type in the directory or 1 which will show all
mountable files as DIRectory entries (but they can still be
accessed as files too) or 2 in which case they will show up
twice - once with its normal type and once as directory.
The default value is 0 and this setting can be stored
permanently using XW.

It may be useful to set it to 1 or 2 when using software that
was originally written for CMD devices and which wouldn't
recognize disk images files as mountable on its own.
However, due to limitations of the current implementation of
the CD command such software may still fail to mount a disk
image with this option enabled.


### X\*+ / X\*-  ###
Enable/disable 1581-style * matching. If enabled, characters
after a * will be matched against the end of the file name.
If disabled, any characters after a * will be ignored.
This flag can be saved in the EEPROM using XW, the default value
is enabled (+).


###XDdrv=val ###
Configure drives.  On ATA-based units or units with multiple
drive types, this command can be used to enable or reorder
the drives.  drv is the drive slot (0-7), while val is one
of:

                0: Master ATA device
                1: Slave ATA device
                4: Primary SD/MMC device
                5: Secondary SD/MMC device
                6: (reserved)
               15: no device

Note that only devices supported by the specific hardware
can be selected.  Unsupported device types will return an
error if requested.  Also, note that you cannot select a device
in multiple drive slots.  Finally, while it is possible to
re-order ATA devices using this functionality, it is strongly
discouraged.  Use the master/slave jumpers on the ATA devices
instead.  To reset the drive configuration, set all drive slots
to "no device".  This value can be permanently saved in the
EEPROM using XW.


### XD? ###

View the current drive configuration.  Example result:
`03,D:00=04:01=00:02=01,10,01`  The track indicates the
current device address, while the sector indicates extended
drive configuration status information.

### XM+ / XM- ###
Enable/disable the LCD menu system, only available on some devices. If
disabled, signal lines used for buttons may get used to read the device
address from DIP switches. This command automatically saves the settings
into the EEPROM and restarts the device to apply them. The default value
is enabled (+).


### X ###
X without any following characters reports the current state
of all extended parameters via the error channel, similar
to DolphinDOS. Example result: "03,J-:C152:E01+:B+:*+,08,00"
The track indicates the current device address.


### XS:name ###

Set up a swap list. Lines starting with a semicolon (`;`) are comments
and are skipped when parsing the list.


### XS ###
Disable swap list


### XR:name ###
Set the file used for file-based M-R emulation.


### XR ###
Disable file-based M-R emulation.

See "M-R, M-W, M-E" above. This setting can be
permanently saved in the EEPROM using XW.


### XW ###

Store configuration to EEPROM

This commands stores the current configuration in the EEPROM.
It will automatically be read when the AVR is reset, so
any changes you made will persist even after turning off
the hardware.

The stored configuration include the extension mode,
drive configuration and the current device address.
If you have changed the device address by software,
NODISKEMU will power up with that address unless
you have changed the device address jumpers (if available) to
a different setting than the one active at the time the
configuration was saved. You can think of this feature as
changing the meaning of one specific setting of the jumpers
to a different address if this sounds logical enough to you.

With a NODISKEMU.CFG active, XW also writes the new address of the
addressed device into that file, see "Multiple drives".

The "hardware overrides software overrides hardware" priority
was chosen to allow accessing NODISKEMU even when it is soft-
configured for a device number that is already taken by
another device on the bus without having to remove that
device to reconfigure NODISKEMU (e.g. when using a C128D).

### X? ###
Extended version query


This commands returns the extended version string which
consists of the version, the processor type set at build time
and the suffix of the configuration file (usually corresponds
to the short name of the hardware NODISKEMU was compiled for).


Version numbers
---------------

Releases have an even minor version number (1.2.0, 1.4.0, ...). An odd
minor version number marks a pre-release of the next even one: 1.3.0,
1.3.1, 1.3.2, ... are release candidates for 1.4.0.

The bootloader takes a firmware file from the card only if it carries a
suitable version number. A release carries its own version number, a
release candidate (and any other pre-release build) carries version 0.
At start-up the bootloader compares the file on the card with the
firmware in the flash:

- A release is installed if it is newer than the firmware in the flash,
  or if the flash holds a version 0 firmware.
- A version 0 firmware is installed whenever it differs from the
  firmware in the flash.

So you can always go from a release to a release candidate and back.
This is also the way back to an older release, using only an SD card:

1. Put a release candidate on the card and switch the device on: it is
   installed, as it has version 0.
2. Delete it from the card, put the older release on the card and switch
   it on again: it is installed, as the flash now holds version 0.
3. Delete the binary from the card.

Always delete the binary from the card after updating: a release
candidate left on the card is installed again at the next start as soon
as a different firmware is in the flash.


Pre-built binaries
------------------

The development sources are compiled for all supported hardware
variants once a day if there are any changes. These binaries are
available from http://petsd.net/nightlies.php?lang=en including instructions
for updating.


Compilation notes
-----------------
NODISKEMU requires avr-libc version 1.8.x.

NODISKEMU is set up to be compiled in multiple configurations, controlled by
configuration files. By default the Makefile looks for a file named
'config', but you can override it by providing the name on the make
command line with "make CONFIG=filename[,filename...]", e.g.:

        make CONFIG=configs/config-petSD+

The AVRDUDE settings use the Atmel ISP mkII programmer as default.
If you're using another programmer, you'd have to change the settings
in `scripts/avr/variables.mk`, section *Programming Options (avrdude)*.

To initially set or fix your fuses (required only once), run the Makefile's
fuses target, e.g.:

        make CONFIG=configs/config-petSD+ fuses

To program your firmware, run the Makefile's program target, e.g.:

        make CONFIG=configs/config-petSD+ program

An example configuration file named "config-example" is provided with
the source code, as well as abridged files corresponding to the
release binaries. If you want to compile NODISKEMU for a custom hardware
you may have to edit arch-config.h too to change the port definitions.


Onboard LCD and OLED displays
----------------------------

The same firmware supports HD44780-compatible character LCDs and WS0010
character OLEDs on the existing 4-bit display connection. No display-type
configuration is required. The initialization sequence restores the bus
alignment after a processor reset, including an interrupted byte transfer.
It waits 500 ms for display power stabilization before sending commands.

The WS0010 power-on/character-mode command is also a valid cursor movement
on an HD44780; the following display clear restores its address and shift.
Controller behavior is covered by `testcode/lcd-init/test_init.py`; physical
display modules still require hardware verification.


Copyright
---------

Copyright (C) 2007-2026  Ingo Korb <ingo@akana.de>

Copyright (C) 2015-2026 Nils Eilers <nils.eilers@gmx.de>

NODISKEMU is a fork of sd2iec by Ingo Korb (et al.), http://sd2iec.de

Parts based on code from others, see comments in main.c for details.

- JiffyDos send based on code by M.Kiesel
- Fat LFN support and lots of other ideas+code by Jim Brain
- Final Cartridge III fastloader support by Thomas Giesel
- IEEE488 support by Nils Eilers

Free software under GPL version 2 ONLY, see comments in main.c and
COPYING for details.


Deprecation notices
-------------------
The following feature(s) will or may be removed in the future:

- partition support

#### M2I support ####
M2I support has been redundant since the introduction of transparent
P00 support. To continue to use your M2I-format software, convert
your files to P00 format (e.g. with m2itopc64.c) and set your device
to extension mode 2 (XE2). I'm not aware of any M2I files to be used
with a PET so this shouldn't hurt anybody.

#### Partition support ####
Commodore's hard drives didn't support them, Windows is unable to cope
with multiple partitions on a single SD card and they're conflicting with
support for multiple drives per disk unit.

Further Reading
---------------

- https://en.wikipedia.org/wiki/Commodore_DOS
- http://lmgtfy.com/?q=commodore+dos+floppy+manual+8050
