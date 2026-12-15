#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
Check the full beam background chain for the FTL, with files as in production:

1. a background sample for the BeamBkgMixer (background.add_output) keeps the
   FTLSimHits with their background tag,
2. the BeamBkgMixer mixes them and the FTLDigitizer digitizes them into an
   overlay file with FTLDigits, as background/steering_tools/ftl_makeBGOverlayMCFile.py does,
3. add_simulation() with this overlay file reads the BG FTLDigits and adds them
   to the simulated ones: with the default double-hit resolution of 0 nothing is
   merged, so each BG digit is kept unchanged as its own digit.
"""

import basf2
import b2test_utils
from ROOT import Belle2
from background import add_output
from ftl import add_ftl_simulation
from simulation import add_simulation

#: number of events of the background sample
N_BG_EVENTS = 20
#: number of events of the overlay file and of the simulation with overlay
N_EVENTS = 5
#: equivalent time of the background sample (ns): about N_BG_EVENTS background events are mixed per event
REAL_TIME = 50.0
#: time window of the mixing (ns), the FTL integration window
MIX_TIME = 25.0


def add_ftl_geometry(path):
    """Add the FTL geometry and the magnetic field, built from the xml files."""
    path.add_module('Gearbox')
    path.add_module('Geometry', useDB=False, components=['MagneticField', 'FTL'])


def add_particle_gun(path):
    """Add muons in the acceptance of the FTL."""
    path.add_module('ParticleGun', pdgCodes=[13, -13], nTracks=2,
                    momentumGeneration='uniform', momentumParams=[1.0, 3.0],
                    thetaGeneration='uniform', thetaParams=[45., 135.],
                    phiGeneration='uniform', phiParams=[0., 360.],
                    vertexGeneration='fixed', xVertexParams=[0.], yVertexParams=[0.], zVertexParams=[0.])


class CheckMixedSimHits(basf2.Module):
    """Check the FTLSimHits and FTLDigits produced from the mixed background."""

    def initialize(self):
        """Reset the counters."""
        #: number of mixed FTLSimHits
        self.n_simhits = 0
        #: number of FTLDigits written to the overlay file
        self.n_digits = 0

    def event(self):
        """The mixed SimHits are tagged as background and the digits are in the integration window."""
        for simhit in Belle2.PyStoreArray('FTLSimHits'):
            assert simhit.getBackgroundTag() != Belle2.BackgroundMetaData.bg_none, 'mixed FTLSimHit without background tag'
            self.n_simhits += 1
        for digit in Belle2.PyStoreArray('FTLDigits'):
            assert abs(digit.getTime()) < MIX_TIME + 1.0, f'BG FTLDigit outside of the integration window: {digit.getTime()} ns'
            self.n_digits += 1

    def terminate(self):
        """The overlay file must not be empty."""
        basf2.B2INFO(f'mixed FTLSimHits: {self.n_simhits}, BG FTLDigits: {self.n_digits}')
        assert self.n_simhits > 0, 'The BeamBkgMixer did not mix any FTLSimHit'
        assert self.n_digits > 0, 'No BG FTLDigit was produced for the overlay file'


class CheckOverlay(basf2.Module):
    """Check that the BG FTLDigits of the overlay file are added to the simulated ones."""

    def initialize(self):
        """Reset the counters."""
        #: number of BG FTLDigits read from the overlay file
        self.n_bg = 0
        #: number of FTLDigits related to a simulated MCParticle
        self.n_signal = 0

    def event(self):
        """Every BG digit is kept unchanged as its own digit, and the digits are sorted."""
        digits = Belle2.PyStoreArray('FTLDigits')
        # digits after the overlay, as (sensor, v, u, time, charge), to be matched one by one
        remaining = []
        for digit in digits:
            remaining.append((digit.getSensorID().getID(), digit.getVCellID(), digit.getUCellID(),
                              digit.getTime(), digit.getCharge()))
            if digit.getRelationsTo('MCParticles').size() > 0:
                self.n_signal += 1

        keys = [key[:4] for key in remaining]
        assert keys == sorted(keys), 'FTLDigits are not sorted after the overlay'

        for bg in Belle2.PyStoreArray('FTLDigits_beamBG'):
            self.n_bg += 1
            key = (bg.getSensorID().getID(), bg.getVCellID(), bg.getUCellID(), bg.getTime(), bg.getCharge())
            assert key in remaining, f'BG FTLDigit {key} is missing or was merged after the overlay'
            remaining.remove(key)

    def terminate(self):
        """The overlay must have added BG digits to events with simulated digits."""
        basf2.B2INFO(f'BG FTLDigits overlaid: {self.n_bg}, FTLDigits from simulated particles: {self.n_signal}')
        assert self.n_bg > 0, 'No BG FTLDigit was read from the overlay file'
        assert self.n_signal > 0, 'No FTLDigit from the simulated particles'


def run(path, what):
    """Process the path in a child process and stop the test if it fails."""
    with b2test_utils.show_only_errors():
        exit_code = b2test_utils.safe_process(path)
    if exit_code != 0:
        basf2.B2FATAL(f'{what} failed with exit code {exit_code}')


def main():
    """Main function to be executed if this script is run to avoid running if it's just imported."""
    basf2.set_random_seed(12345)

    with b2test_utils.clean_working_directory():

        basf2.B2INFO('Creating the background sample for mixing...')
        create_bgfile = basf2.create_path()
        create_bgfile.add_module('EventInfoSetter', expList=[0], runList=[0], evtNumList=[N_BG_EVENTS])
        add_ftl_geometry(create_bgfile)
        add_particle_gun(create_bgfile)
        create_bgfile.add_module('FullSim')
        add_output(create_bgfile, bgType='twoPhoton', realTime=REAL_TIME, sampleType='usual', fileName='bgForMixing.root')
        run(create_bgfile, 'Creating the background sample')

        basf2.B2INFO('Creating the overlay file...')
        create_overlay = basf2.create_path()
        create_overlay.add_module('EventInfoSetter', expList=[0], runList=[0], evtNumList=[N_EVENTS])
        add_ftl_geometry(create_overlay)
        create_overlay.add_module('BeamBkgMixer', backgroundFiles=['bgForMixing.root'], components=['FTL'],
                                  minTime=-MIX_TIME, maxTime=MIX_TIME)
        add_ftl_simulation(create_overlay)
        create_overlay.add_module(CheckMixedSimHits())
        create_overlay.add_module('RootOutput', outputFileName='bgForOverlay.root', branchNames=['FTLDigits'])
        run(create_overlay, 'Creating the overlay file')

        basf2.B2INFO('Simulating with the BG overlay...')
        simulation = basf2.create_path()
        simulation.add_module('EventInfoSetter', expList=[0], runList=[0], evtNumList=[N_EVENTS])
        add_ftl_geometry(simulation)
        add_particle_gun(simulation)
        add_simulation(simulation, components=['FTL'], bkgfiles=['bgForOverlay.root'])
        simulation.add_module(CheckOverlay())
        run(simulation, 'The simulation with BG overlay')


if __name__ == '__main__':
    main()
