#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
Check how STLDigits are merged by the BG overlay: a BG digit is only merged
into a simulated digit on the same pixel, even if the unique channel IDs of two
different pixels collide.
"""

from ROOT import Belle2


def main():
    """Main function to be executed if this script is run to avoid running if it's just imported."""
    # u = 128 on sensor 1 and u = 0 on sensor 2 have the same PXDDigit unique channel ID
    signal = Belle2.STLDigit(Belle2.VxdID(6, 1, 1), 128, 5, 10)
    other_pixel = Belle2.STLDigit(Belle2.VxdID(6, 1, 2), 0, 5, 7)
    assert signal.getUniqueChannelID() == other_pixel.getUniqueChannelID(), \
        'Test assumption broken: the channel IDs of the two pixels do not collide anymore'

    # BG digit on a different pixel with a colliding channel ID: must be appended, not merged
    assert signal.addBGDigit(other_pixel) == Belle2.DigitBase.c_Append
    assert signal.getCharge() == 10

    # BG digit on the same pixel: merged into the simulated digit, charges are added
    same_pixel = Belle2.STLDigit(Belle2.VxdID(6, 1, 1), 128, 5, 7)
    assert signal.addBGDigit(same_pixel) == Belle2.DigitBase.c_DontAppend
    assert signal.getCharge() == 17


if __name__ == '__main__':
    main()
