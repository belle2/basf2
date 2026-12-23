#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
Make a BG overlay file for the upgrade scenario with the VTX, the STL, the FTL
and the reduced CDC (get_components(2004)) by mixing simulated beam background
(BeamBkgMixer) and digitizing it.

The background samples in BELLE2_BACKGROUND_MIXING_DIR must have been simulated
with the STL and the FTL in the geometry, so that they contain STLSimHits and
FTLSimHits.

The STL and the FTL are not in the geometry payloads, so the geometry is built
from the xml files. The Geometry module allows this only for experiment 0, run 0,
so the overlay file is made for experiment 0: simulate the signal with experiment
0 as well, since BGOverlayInput checks that the experiment numbers match. The
conditions are taken from the default globaltags, with --globaltag prepended if
given (e.g. the upgrade globaltag).

The FTLDigits are written as the FTLDigitizer produces them, without sorting:
when the file is overlaid, the BG digits are added to the simulated ones and the
FTLDigitSorter sorts them (by default it keeps all of them, see its
doubleHitResolution parameter).

Usage: basf2 ftl_makeBGOverlayMCFile.py -- [--scale-factor 1.0] [--vtx-component VTX-5layer-2026-July-baseline]
                                           [--globaltag <upgrade globaltag>]
"""

import argparse
import glob
import os
import sys

import basf2 as b2
from vtx import add_vtx_simulation
from stl import add_stl_simulation
from ftl import add_ftl_simulation

parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument('--scale-factor', type=float, default=1.0, help='Overall scale factor of the background')
parser.add_argument('--vtx-component', default='VTX-5layer-2026-July-baseline', help='VTX geometry component')
parser.add_argument('--globaltag', default=None, help='Globaltag to prepend, e.g. the upgrade globaltag')
parser.add_argument('--n-events', type=int, default=100, help='Number of events to produce')
parser.add_argument('--output', default='BGforOverlay.root', help='Output file name')
args = parser.parse_args()

if args.globaltag:
    b2.conditions.prepend_globaltag(args.globaltag)

if 'BELLE2_BACKGROUND_MIXING_DIR' not in os.environ:
    b2.B2ERROR('BELLE2_BACKGROUND_MIXING_DIR variable is not set - it must contain the path to BG samples')
    sys.exit(1)

bg = glob.glob(os.environ['BELLE2_BACKGROUND_MIXING_DIR'] + '/*.root')
if len(bg) == 0:
    b2.B2ERROR('No root files found in folder ' + os.environ['BELLE2_BACKGROUND_MIXING_DIR'])
    sys.exit(1)

b2.B2INFO('Making BG overlay sample for the VTX+STL+FTL upgrade scenario with scaling factor ' + str(args.scale_factor))
b2.B2INFO('Using background samples from folder ' + os.environ['BELLE2_BACKGROUND_MIXING_DIR'])

b2.set_log_level(b2.LogLevel.WARNING)

main = b2.create_path()
# Experiment 0, run 0: the only one for which the geometry can be built from the xml files
main.add_module('EventInfoSetter', evtNumList=[args.n_events], expList=[0], runList=[0])
main.add_module('Gearbox')
# The STL and the FTL are not in the geometry payloads, so the geometry is built from the xml files
main.add_module('Geometry', useDB=False,
                excludedComponents=['PXD', 'SVD', 'CDC', 'HeavyMetalShield'],
                additionalComponents=[args.vtx_component, 'STL', 'FTL', 'rCDC'])

# Beam background mixer. 'CDC' also selects the CDCSimHits of the reduced CDC.
main.add_module('BeamBkgMixer', backgroundFiles=bg, overallScaleFactor=args.scale_factor,
                components=['VTX', 'STL', 'FTL', 'CDC', 'TOP', 'ARICH', 'ECL', 'KLM'])

# Digitization
add_vtx_simulation(main)
add_stl_simulation(main)
add_ftl_simulation(main)
main.add_module('CDCDigitizer')
main.add_module('TOPDigitizer')
main.add_module('ARICHDigitizer')
main.add_module('ECLDigitizer', WaveformMaker=True, CompressionAlgorithm=4)
main.add_module('KLMDigitizer')

# Output: digitized hits only
branches = ['VTXDigits', 'STLDigits', 'FTLDigits', 'CDCHits', 'TOPDigits', 'ARICHDigits', 'ECLWaveforms', 'KLMDigits']
main.add_module('RootOutput', outputFileName=args.output, branchNames=branches)

main.add_module('Progress')

b2.process(main)
print(b2.statistics)
