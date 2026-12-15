#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
Simulate muons through the STL and check that the STLDigitizer and the
STLDigitSorter produce digits on STL sensors, sorted by sensor, row and
column, and related to the MCParticles that created them.
"""

import basf2
from ROOT import Belle2
from stl import add_stl_simulation


class CheckSTLDigits(basf2.Module):
    """Check the STLDigits after digitization and sorting."""

    def initialize(self):
        """Require the input collections and reset the counters."""
        #: STL SimHits from Geant4
        self.simhits = Belle2.PyStoreArray('STLSimHits')
        self.simhits.isRequired()
        #: sorted STL digits
        self.digits = Belle2.PyStoreArray('STLDigits')
        self.digits.isRequired()
        #: total number of STLSimHits
        self.n_simhits = 0
        #: total number of STLDigits
        self.n_digits = 0
        #: number of STLDigits with a relation to an MCParticle
        self.n_digits_with_mc = 0

    def event(self):
        """Check sensor type, ordering and MC relations of the digits."""
        geo = Belle2.VXD.GeoCache.getInstance()
        self.n_simhits += self.simhits.getEntries()
        last_key = None
        for digit in self.digits:
            sensor_id = digit.getSensorID()
            assert geo.getSensorInfo(sensor_id).getType() == Belle2.VXD.SensorInfoBase.STL, \
                f'STLDigit on a sensor which is not an STL sensor: {sensor_id}'
            key = (sensor_id.getID(), digit.getVCellID(), digit.getUCellID())
            assert last_key is None or key > last_key, \
                f'STLDigits are not sorted (or not merged): {last_key} followed by {key}'
            last_key = key
            if digit.getRelationsTo('MCParticles').size() > 0:
                self.n_digits_with_mc += 1
        self.n_digits += self.digits.getEntries()

    def terminate(self):
        """Require that the STL has seen hits and digits at all."""
        basf2.B2INFO(f'STLSimHits: {self.n_simhits}, STLDigits: {self.n_digits}, '
                     f'with MCParticle relation: {self.n_digits_with_mc}')
        assert self.n_simhits > 0, 'No STLSimHits were created'
        assert self.n_digits > 0, 'No STLDigits were created'
        assert self.n_digits_with_mc > 0, 'No STLDigit is related to an MCParticle'


def main():
    """Main function to be executed if this script is run to avoid running if it's just imported."""
    basf2.set_random_seed(12345)

    path = basf2.create_path()
    path.add_module('EventInfoSetter', evtNumList=[10], expList=[0], runList=[0])
    path.add_module('Gearbox')
    path.add_module('Geometry', useDB=False,
                    excludedComponents=['PXD', 'SVD', 'CDC', 'ECL', 'ARICH', 'TOP', 'KLM'],
                    additionalComponents=['STL'])
    path.add_module('ParticleGun', pdgCodes=[13, -13], nTracks=2,
                    momentumGeneration='uniform', momentumParams=[1.0, 3.0],
                    thetaGeneration='uniform', thetaParams=[45., 135.],
                    phiGeneration='uniform', phiParams=[0., 360.],
                    vertexGeneration='fixed', xVertexParams=[0.], yVertexParams=[0.], zVertexParams=[0.])
    path.add_module('FullSim')
    add_stl_simulation(path)
    path.add_module('STLDigitSorter')
    path.add_module(CheckSTLDigits())

    basf2.process(path)


if __name__ == '__main__':
    main()
