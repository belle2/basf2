#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
Check the analysis package for common spelling mistakes using codespell.
"""

from b2test_utils import check_codespell, require_changes

if __name__ == "__main__":
    # The check is only worth running when the analysis package could have changed
    require_changes("analysis")

    check_codespell("analysis", toolopts=["--config", "analysis/.codespellrc"])
