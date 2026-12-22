#!/usr/bin/env python3
# -*- coding: utf-8 -*-

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
Minimal FTL simulation / digitization smoke test (step0).

Runs ParticleGun → Geometry (VTX + FTL + CDCReduced) → add_simulation(components=["VTX", "FTL"])
and checks that FTLSimHits, FTLTrueHits and FTLDigits are produced.
The sensor, cell, charge, time and MC particles of each FTLDigit are printed.

Usage:
  basf2 ftl/examples/ftlSimulationTest.py -- --nevents 5
  basf2 ftl/examples/ftlSimulationTest.py -- --nevents 5 --ftl FTL-33
"""

import argparse

import basf2 as b2
from ROOT import Belle2
from simulation import add_simulation

parser = argparse.ArgumentParser(description="FTL simulation/digitization smoke test")
parser.add_argument("--nevents", type=int, default=5, help="number of events")
parser.add_argument(
    "--ftl",
    default="FTL",
    help="FTL geometry component (default FTL == 33 cm layout)",
)
parser.add_argument(
    "--globaltag",
    default="temp_vsagar_upgrade_vtx_development_6layer-L3mod-3xL12-2xL3456-wo69",
    help="upgrade globaltag to prepend",
)
args = parser.parse_args()

b2.conditions.disable_globaltag_replay()
b2.conditions.prepend_globaltag(args.globaltag)


class CountFTL(b2.Module):
    """Count FTL sim/digit collections, print each digit and fail if empty."""

    def initialize(self):
        self.n_sim = 0
        self.n_digit = 0
        self.n_true = 0
        self.n_evt_with_digit = 0

    def event(self):
        sims = Belle2.PyStoreArray("FTLSimHits")
        digits = Belle2.PyStoreArray("FTLDigits")
        trues = Belle2.PyStoreArray("FTLTrueHits")
        ns = sims.getEntries()
        nd = digits.getEntries()
        nt = trues.getEntries()
        self.n_sim += ns
        self.n_digit += nd
        self.n_true += nt
        if nd > 0:
            self.n_evt_with_digit += 1
        b2.B2INFO(f"evt: FTLSimHits={ns} FTLTrueHits={nt} FTLDigits={nd}")
        for i, digit in enumerate(digits):
            time = digit.getTime()
            time_str = f"{time:.3f} ns" if Belle2.FTLDigit.isTimed(time) else "none"
            pdgs = [particle.getPDG() for particle in digit.getRelationsTo("MCParticles")]
            b2.B2INFO(
                f"  digit {i}: sensor={digit.getSensorID()} uCell={digit.getUCellID()} vCell={digit.getVCellID()} "
                f"charge={digit.getCharge():.0f} ADU time={time_str} MC PDG={pdgs}"
            )

    def terminate(self):
        b2.B2INFO("=== FTLSimulationTest summary ===")
        b2.B2INFO(f"  FTLSimHits total  : {self.n_sim}")
        b2.B2INFO(f"  FTLTrueHits total : {self.n_true}")
        b2.B2INFO(f"  FTLDigits total   : {self.n_digit}")
        b2.B2INFO(f"  events with digits: {self.n_evt_with_digit}")
        if self.n_sim == 0:
            b2.B2FATAL("No FTLSimHits — geometry / sensitive detector problem")
        if self.n_digit == 0:
            b2.B2FATAL("No FTLDigits — digitizer problem")
        b2.B2INFO("FTLSimulationTest PASSED")


main = b2.create_path()
main.add_module("EventInfoSetter", evtNumList=[args.nevents])
main.add_module("EventInfoPrinter")
main.add_module(
    "ParticleGun",
    pdgCodes=[211, -211, 13, -13],
    nTracks=1,
    momentumGeneration="uniformPt",
    momentumParams=[0.05, 0.5],
    thetaGeneration="uniform",
    thetaParams=[30, 130],
    phiGeneration="uniform",
    phiParams=[-180.0, 180],
    xVertexParams=[0.0, 0.0],
    yVertexParams=[0.0, 0.0],
    zVertexParams=[0.0, 0.0],
)
main.add_module("Gearbox")
main.add_module(
    "Geometry",
    excludedComponents=["PXD", "SVD", "CDC"],
    additionalComponents=[
        "VTX-5layer-2025-baseline",
        # "STL",
        args.ftl,
        "rCDC",
    ],
    useDB=False,
)

add_simulation(main, components=["VTX", "FTL"], bkgfiles=None, useVTX=True, simulateT0jitter=False)
main.add_module(CountFTL())

b2.print_path(main)
b2.process(main)
