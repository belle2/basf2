#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################


def add_stl_simulation(path, digitsName=None):
    """
    Add the STL digitization to the path.

    :param path: The path to add the modules to.
    :param digitsName: Name of the output STLDigits StoreArray, default name if None.
    """

    if digitsName is None:
        digitsName = ''

    path.add_module('STLDigitizer', Digits=digitsName)
