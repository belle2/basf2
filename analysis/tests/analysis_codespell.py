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

import os
import subprocess

from b2test_utils import check_error_free, is_ci, skip_test

# Codespell is not part of the basf2 externals/tools, so run it from a
# throw-away environment with uvx (uv itself comes from the externals). uv
# caches that environment keyed by the '--from' specification. '-q' keeps uv
# quiet on stderr, which is merged into the checked tool output.
# Pin the version so the dictionary applied to the analysis package cannot
# change by itself; bump it deliberately when a new codespell is wanted.
CODESPELL_COMMAND = ["uvx", "-q", "--from", "codespell==2.4.3", "codespell"]


def changed_analysis_files():
    """Return the files in ``analysis/`` which the current branch changed with
    respect to the branch it is going to be merged into.

    That is the merge request target branch for merge request pipelines, and
    ``main`` otherwise.

    Returns:
        A list of paths, or ``None`` if the changes cannot be determined, for
        example in a central release, or if there is no ``origin/<target>``
        reference to compare against.
    """
    directory = os.environ.get("BELLE2_LOCAL_DIR")
    if not directory:
        return None
    target = os.environ.get("CI_MERGE_REQUEST_TARGET_BRANCH_NAME", "main")
    try:
        # '...' makes git compare against the merge base with the target branch,
        # so changes which only happened in the target branch are not reported
        changed = subprocess.run(["git", "-C", directory, "diff", "--name-only",
                                  f"origin/{target}...HEAD", "--", "analysis"],
                                 check=True, capture_output=True, text=True).stdout
    except (OSError, subprocess.CalledProcessError):
        return None
    return changed.split()


if __name__ == "__main__":
    # The check is only worth running when the analysis package could have
    # changed, so skip it otherwise. When running locally always do the check,
    # and do it too if the changes cannot be determined: never silently skip
    # because of missing git information.
    if is_ci() and changed_analysis_files() == []:
        skip_test("No files in analysis/ changed since main, nothing to check")

    check_error_free(
        CODESPELL_COMMAND,
        "codespell",
        "analysis",
        toolopts=["--config", "analysis/.codespellrc"],
    )
