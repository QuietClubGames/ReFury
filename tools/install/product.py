"""The names the installer and the installed game go by. The one place to change them
(with recomp/runtime/product.h, which holds the same names for the game itself).


Used by make_package.py (Setup.exe, README) and build_from_rom.py (the game's exe name and version details).
"""
PRODUCT = "ReFury"                         # the PC version's own name (chosen by the owner, 2026-11-26): Setup title, shortcuts, install folder
FILE_NAME = "ReFury"                       # the same without spaces, for file names (the exe, the Setup download)
GAME = "Fatal Fury: Wild Ambition"         # the arcade game it runs
EXE = FILE_NAME + ".exe"
VERSION = "0.1.14"
PUBLISHER = "QuietClubGames"
DESCRIPTION = "%s (%s PC port)" % (PRODUCT, GAME)
SETUP_ART_MIRROR = True                    # Setup's picture flipped left-right: Terry faces the panel, and the SNK logo goes under its fade
COPYRIGHT = "%s code: see the licenses folder. %s is a trademark of its owners." % (PRODUCT, GAME)
