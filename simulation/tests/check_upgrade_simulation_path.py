##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

'''
Check if the path returned by add_simulation for the upgrade scenario with
the VTX and the STL is changed. The test fails if:
- a new module is added to the path
- a new parameter is added to a module
- the default value of a parameter is modified
If the test fails, it's enough to reproduce the logfile and commit it.
'''

import basf2 as b2
import b2test_utils as b2tu
import simulation as si
from geometry import get_components


b2tu.configure_logging_for_tests()

main = b2.Path()
si.add_simulation(main, components=get_components(2004), bkgfiles=['dummy.root'], useVTX=True)
b2.print_path(path=main, defaults=True)
