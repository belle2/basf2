#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
Test that the RestOfEventBuilder creates a ROE for every particle in the list,
even if some of the Particle objects already have a ROE because they are shared
with another list (e.g. via cutAndCopyList) for which ROEs were built before.
"""

import basf2
import b2test_utils
import modularAnalysis as ma
from ROOT import Belle2


class CheckAllParticlesHaveROE(basf2.Module):
    """Checks that every particle in the list is related to exactly one RestOfEvent"""

    def __init__(self, listName, subsetName):
        """Constructor"""
        super().__init__()
        #: name of the full particle list
        self.listName = listName
        #: name of the subset particle list, for which ROEs are built first
        self.subsetName = subsetName
        #: number of events in which a subset particle precedes a non-subset particle in the full list
        self.nSensitiveEvents = 0

    def event(self):
        """Check the ROE relations of all particles in the full list"""
        plist = Belle2.PyStoreObj(self.listName)
        subset = Belle2.PyStoreObj(self.subsetName)
        roes = Belle2.PyStoreArray('RestOfEvents')

        if plist.getListSize() != roes.getEntries():
            basf2.B2FATAL(f'{plist.getListSize()} particles in {self.listName} but {roes.getEntries()} ROEs')

        subsetIndices = {subset.getParticle(i).getArrayIndex() for i in range(subset.getListSize())}
        seenSubset = False
        for i in range(plist.getListSize()):
            particle = plist.getParticle(i)
            if particle.getRelated('RestOfEvents') is None:
                basf2.B2FATAL(f'Particle {i} in {self.listName} has no ROE')
            inSubset = particle.getArrayIndex() in subsetIndices
            if not inSubset and seenSubset:
                self.nSensitiveEvents += 1
                break
            seenSubset = seenSubset or inSubset

    def terminate(self):
        """Make sure the test actually covered the case of interest"""
        if self.nSensitiveEvents == 0:
            basf2.B2FATAL('No event with a subset particle before a non-subset particle, test is not sensitive')


if __name__ == '__main__':
    with b2test_utils.clean_working_directory():
        main = basf2.create_path()
        inputfile = b2test_utils.require_file('analysis/B0ToPiPiPi0.root', 'validation')
        ma.inputMdst(inputfile, path=main)

        ma.fillParticleList('pi+:all', '', path=main)
        # the subset shares its Particle objects with pi+:all
        ma.cutAndCopyList('pi+:positive', 'pi+:all', 'charge > 0', path=main)

        ma.buildRestOfEvent('pi+:positive', fillWithMostLikely=False, path=main)
        ma.buildRestOfEvent('pi+:all', fillWithMostLikely=False, path=main)

        main.add_module(CheckAllParticlesHaveROE('pi+:all', 'pi+:positive'))

        basf2.process(main, 100)
