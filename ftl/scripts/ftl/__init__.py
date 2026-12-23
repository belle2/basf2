#!/usr/bin/env python3
# -*- coding: utf-8 -*-

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""FTL helpers for simulation / digitization (MR step0)."""

import os
import glob
from basf2 import B2INFO
from basf2.utils import pretty_print_table


def add_ftl_simulation(path, digitsName=None):
    """Add FTL digitizer to the path."""
    if digitsName is None:
        digitsName = ''
    path.add_module('FTLDigitizer', Digits=digitsName)


def is_ftl_used(components=None):
    """True if an FTL geometry component is in the components list."""
    if components is None:
        return False
    return any('FTL' in component for component in components)


def get_upgrade_globaltag():
    """Return upgrade GT from BELLE2_FTL_UPGRADE_GT, or raise if unset."""
    env_name = 'BELLE2_FTL_UPGRADE_GT'
    upgrade_globaltag = os.environ[env_name]
    B2INFO("Using upgrade globaltag {}".format(upgrade_globaltag))
    return upgrade_globaltag


def get_upgrade_background_files(folder=None, output_file_info=True):
    """
    Load background files from BELLE2_FTL_BACKGROUND_DIR (or folder).

    Returns a list suitable for add_simulation(..., bkgfiles=...).
    """
    env_name = 'BELLE2_FTL_BACKGROUND_DIR'

    if folder is None:
        if env_name not in os.environ:
            raise RuntimeError(
                "Environment variable {} for backgound files not set. "
                "Terminanting this script.".format(env_name))
        folder = os.environ[env_name]

    # Special value to run w/o bg files
    if folder == 'NONE' or folder == 'None':
        B2INFO("Background files set to None. No overlay will be done")
        return None

    bg = glob.glob(folder + '/*.root')

    if len(bg) == 0:
        raise RuntimeError(
            "No background files found in folder {} . Terminating this script.".format(folder))

    B2INFO("Background files loaded from folder {}".format(folder))
    bg = sorted(bg)

    if output_file_info:
        bg_sizes = [os.path.getsize(f) for f in bg]
        table_rows = [list(entry) for entry in zip(bg, bg_sizes)]
        table_rows.insert(0, ["- Background file name -", "- file size -"])
        pretty_print_table(table_rows, [0, 0])

    return bg


def get_upgrade_background_mixer_files(folder=None, output_file_info=True):
    """
    Load mixing background files from BELLE2_FTL_BACKGROUND_MIXING_DIR (or folder).
    """
    env_name = 'BELLE2_FTL_BACKGROUND_MIXING_DIR'

    if folder is None:
        if env_name not in os.environ:
            raise RuntimeError(
                "Environment variable {} for backgound files not set. "
                "Terminanting this script.".format(env_name))
        folder = os.environ[env_name]

    bg = glob.glob(folder + '/*.root')

    if len(bg) == 0:
        raise RuntimeError(
            "No background files found in folder {} . Terminating this script.".format(folder))

    B2INFO("Background mixer files loaded from folder {}".format(folder))
    bg = sorted(bg)

    if output_file_info:
        bg_sizes = [os.path.getsize(f) for f in bg]
        table_rows = [list(entry) for entry in zip(bg, bg_sizes)]
        table_rows.insert(0, ["- Background file name -", "- file size -"])
        pretty_print_table(table_rows, [0, 0])

    return bg
