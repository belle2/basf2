#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
Check with decaylanguage-validate package for common mistakes in decfiles
"""

from b2test_utils import check_error_free, require_changes

# The validator is not part of the basf2 externals/tools, so run it from a
# throw-away environment with uvx (uv itself comes from the externals). uv
# caches that environment keyed by the '--from' specification, so both
# invocations below share it. '-q' keeps uv quiet on stderr, which is merged
# into the checked tool output.
# Pin the version so the set of diagnostics applied to the decfiles cannot
# change by itself; bump it deliberately when a new decaylanguage is wanted.
VALIDATE_COMMAND = ["uvx", "-q", "--from", "decaylanguage==1.1.4", "decaylanguage-validate"]
ADDITIONAL_DECAY_MODELS = ["BTO3PI_CPB2"]

if __name__ == "__main__":
    # The check is only worth running when the decfiles could have changed, so
    # skip it otherwise.
    require_changes("decfiles", reason="No files in decfiles/ changed since main, nothing to validate")

    # Run validate on all decfiles where missing CDecay is allowed
    check_error_free(
        VALIDATE_COMMAND,
        "decaylanguage-validate",
        "decfiles",
        toolopts=[
            "--ignore",
            "DLW004",
            "--ignore",
            "DLW010",
            "--ignore",
            "DLW005",
            "--ignore",
            "DLW011",
            "--additional-decay-model",
        ] + ADDITIONAL_DECAY_MODELS,
    )
    # Run validate again in generic decfile where missing CDecay is not allowed
    check_error_free(
        VALIDATE_COMMAND,
        "decaylanguage-validate",
        "decfiles/dec/DECAY_BELLE2.DEC",
    )
