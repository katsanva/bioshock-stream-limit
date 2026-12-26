BioshockStreamLimit
===================

Lets BioShock Remastered stream textures up to 4096 pixels. The game reads every streamed texture
through one 5.6 MB buffer and skips any texture larger than that; this plugin raises the buffer and
its checks to 22 MB when the game starts.

It only helps texture packs whose 4096 textures are streamed, such as the "Expanded Buffer" file of
the HD Texture Pack v1.1. With other textures nothing changes.

Requirements
------------
- BioShock Remastered, Steam "Legacy Edition" build of 2026-12-11. Other builds are detected and left
  alone.
- Ultimate ASI Loader, Win32, renamed to winmm.dll:
  https://github.com/ThirteenAG/Ultimate-ASI-Loader/releases/tag/Win32-latest
  Do not use dinput8.dll or xinput1_3.dll: other BioShock mods already use those names.

Install
-------
1. Put winmm.dll (the ASI loader) into <game>\Build\Final\.
2. Unpack this archive into <game>\. The plugin lands in <game>\Build\Final\plugins\.
   The fomod folder is only for mod managers and can be deleted.
3. Start the game. <game>\Build\Final\plugins\BioshockStreamLimit.log says what the plugin did.

Remove
------
Delete <game>\Build\Final\plugins\BioshockStreamLimit.asi. Nothing else in the game is changed on disk.
