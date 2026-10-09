#!/usr/bin/env python3
# -*- coding: utf-8 -*-

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

######################################################
# This steering file creates the Belle II detector
# geometry and checks for overlaps
#
# Usage: basf2 check_geometry.py --  --ftl=FTL
#
######################################################

from basf2 import Path, process
import argparse
ap = argparse.ArgumentParser()
ap.add_argument("--ftl", default="FTL-33", help="FTL geometry variant from xml")
ap.add_argument("--points", type=int, default=10000, help="Number of test points")
args = vars(ap.parse_args())

print("INFO: Checking overlaps for " + args['ftl'])

print("INFO: Doing fast overlap check")
# Remove all parts to speedup check. Only additional FTL will be tested. Pretty fast.
excluded_parts = ['COIL', 'STR', 'ServiceGapsMaterial', 'BeamPipe', 'Cryostat', 'FarBeamLine', 'HeavyMetalShield', 'VXDService',
                  'PXD', 'SVD', 'CDC', 'ECL', 'ARICH', 'TOP', 'KLM']
# Create main path
main = Path()
# Add modules to main path
main.add_module("EventInfoSetter")
# Geometry parameter loader
main.add_module("Gearbox")
# Geometry builder
main.add_module('Geometry', excludedComponents=excluded_parts,
                # additionalComponents=['VTX-5layer-2025-baseline', 'Cryostat', args['ftl'], 'rCDC'],
                additionalComponents=['VTX-5layer-2025-baseline', args['ftl'], 'rCDC'],
                # additionalComponents=['VTX-5layer-2025-baseline', 'rCDC'],
                useDB=False)
# Saves the geometry as a Root file
name = args['ftl']
main.add_module('ExportGeometry', Filename=f'Belle2_{name}.root')

main.add_module("OverlapChecker", points=int(args['points']))
# Save overlaps to file to be able to view them with b2display
main.add_module("RootOutput", outputFileName="Overlaps_{}.root".format(args['ftl']))

process(main)
