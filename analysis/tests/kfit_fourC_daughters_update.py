#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
Check that the daughters updated by the KFit fourC and massfourC fits sum up to the fitted
mother, also if the momenta of the final-state particles are scaled (as done for example by
scaleTrackMomenta or correctEnergyBias).
"""

import unittest
import basf2
import b2test_utils
import modularAnalysis as ma
import vertex
from ROOT import Belle2


#: momentum scaling factor applied to the muons
MUON_SCALE = 1.01
#: momentum scaling factor applied to the photons
PHOTON_SCALE = 1.02
#: allowed difference (GeV) between a particle and the sum of its daughters; even without scaling
#: they differ slightly, since the charged daughters are not transported to the fitted vertex
TOLERANCE = 1e-3


class ScalePhotons(basf2.Module):
    """Set a momentum scaling factor for all photons of a list"""

    def __init__(self, listName, scale):
        """Constructor"""
        super().__init__()
        #: name of the photon list
        self.listName = listName
        #: momentum scaling factor
        self.scale = scale

    def initialize(self):
        """Create particle list object"""
        #: photon list
        self.plist = Belle2.PyStoreObj(self.listName)

    def event(self):
        """Set the scaling factor"""
        for particle in self.plist:
            particle.setMomentumScalingFactor(self.scale)


class CheckDaughterSum(basf2.Module):
    """Check that the daughters of each candidate sum up to the candidate"""

    def __init__(self, listName):
        """Constructor"""
        super().__init__()
        #: name of the mother list
        self.listName = listName
        #: number of checked candidates
        self.nCandidates = 0
        #: largest difference between a particle and the sum of its daughters
        self.maxDiff = 0.

    def initialize(self):
        """Create particle list object"""
        #: mother list
        self.plist = Belle2.PyStoreObj(self.listName)

    def check(self, particle):
        """Compare the particle with the sum of its daughters, recursively"""
        if particle.getNDaughters() == 0:
            return
        p4 = particle.get4Vector()
        p4Sum = sum((daughter.get4Vector() for daughter in particle.getDaughters()), type(p4)())
        diff = max(abs(p4.Px() - p4Sum.Px()), abs(p4.Py() - p4Sum.Py()),
                   abs(p4.Pz() - p4Sum.Pz()), abs(p4.E() - p4Sum.E()))
        self.maxDiff = max(self.maxDiff, diff)
        for daughter in particle.getDaughters():
            self.check(daughter)

    def event(self):
        """Check all candidates"""
        for particle in self.plist:
            self.nCandidates += 1
            self.check(particle)


class TestKFitFourCDaughtersUpdate(unittest.TestCase):
    """Test the daughter update of the KFit fourC and massfourC fits"""

    def run_fit(self, fitType, massConstraint):
        """Run the fit on scaled final-state particles and return the checker module"""

        main = basf2.create_path()
        inputfile = b2test_utils.require_file('Y4SEventToetaY1S-evtgen_100.root', 'examples', py_case=self)
        ma.inputMdst(inputfile, path=main)

        ma.fillParticleList('gamma:sel', 'E > 0.05', path=main)
        ma.fillParticleList('mu+:sel', 'muonID > 0.1', path=main)

        main.add_module(ScalePhotons('gamma:sel', PHOTON_SCALE))
        ma.scaleTrackMomenta(['mu+:sel'], scale=MUON_SCALE, payloadName='', path=main)

        ma.reconstructDecay('eta:gg -> gamma:sel gamma:sel', '0.45 < M < 0.65', path=main)
        ma.reconstructDecay('Upsilon:uu -> mu+:sel mu-:sel', 'M > 9', path=main)
        ma.reconstructDecay('Upsilon(4S):sig -> eta:gg Upsilon:uu', '', path=main)

        vertex.kFit('Upsilon(4S):sig', -1, fitType, massConstraint=massConstraint,
                    daughtersUpdate=True, path=main)

        checker = CheckDaughterSum('Upsilon(4S):sig')
        main.add_module(checker)

        basf2.process(main)
        return checker

    def test_fourC(self):
        """Daughters updated by the fourC fit sum up to the mother"""
        checker = self.run_fit('fourC', [])
        self.assertGreater(checker.nCandidates, 0, 'No candidate survived the fit.')
        self.assertLess(checker.maxDiff, TOLERANCE, 'Updated daughters do not sum up to the fitted mother.')

    def test_massfourC(self):
        """Daughters updated by the massfourC fit sum up to the mother"""
        checker = self.run_fit('massfourC', [221])
        self.assertGreater(checker.nCandidates, 0, 'No candidate survived the fit.')
        self.assertLess(checker.maxDiff, TOLERANCE, 'Updated daughters do not sum up to the fitted mother.')


if __name__ == '__main__':
    with b2test_utils.clean_working_directory():
        unittest.main()
