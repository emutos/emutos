EmuTOS - PRG versions

These special versions allow EmuTOS to be loaded from the filesystem
(floppy or hard disk) without needing to replace the system ROM.
This is the simplest way to test EmuTOS on real hardware.
The drawback is less available RAM compared to ROM versions.

emutos.prg - Multilanguage
emutosbr.prg  - Brazilian Portuguese (PAL)
emutosca.prg - Catalan (PAL)
emutoscz.prg - Czech (PAL)
emutosde.prg - German (PAL)
emutoses.prg - Spanish (PAL)
emutosfi.prg - Finnish (PAL)
emutosfr.prg - French (PAL)
emutosgr.prg - Greek (PAL)
emutoshu.prg - Hungarian (PAL)
emutosit.prg - Italian (PAL)
emutosnl.prg - Dutch (PAL)
emutosno.prg - Norwegian (PAL)
emutospl.prg - Polish (PAL)
emutosro.prg - Romanian (PAL)
emutosru.prg - Russian (PAL)
emutosse.prg - Swedish (PAL)
emutossg.prg - Swiss German (PAL)
emutostr.prg - Turkish (PAL)
emutosuk.prg - English (PAL)
emutosus.prg - English (NTSC)

The following optional files are also supplied:
emuicon.rsc - contains additional icons for the desktop
emuicon.def - definition file for the above

Note that the emuicon.rsc file format differs from deskicon.rsc used by later
versions of the Atari TOS desktop.

Notes:
- these versions are compatible with any Atari hardware (except the FireBee)
- TT and Falcon 030 are supported
- on the ST(e)/MegaST(e) you can also use the smaller PRG256 versions
- the language of the Norwegian/Swedish versions is English; however the
  keyboard layouts are Norwegian/Swedish
- when using these versions with a Magnum ST/STE alt-RAM card, the Magnum
  driver for TOS must not have been loaded before running emutos*.prg

For the multilanguage version, the default language is English.
It can be changed by setting the NVRAM appropriately.

These special versions have been built using:
make allprg

