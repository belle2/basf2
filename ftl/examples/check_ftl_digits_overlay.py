#!/usr/bin/env python3

##########################################################################
# basf2 (Belle II Analysis Software Framework)                           #
# Author: The Belle II Collaboration                                     #
#                                                                        #
# See git log for contributors and copyright holders.                    #
# This file is licensed under LGPL-3.0, see LICENSE.md.                  #
##########################################################################

"""
Show what happens to the FTL digits of the simulated particles and of the BG overlay.

Simulates muons in the FTL with an FTL BG overlay file (made with
background/steering_tools/ftl_makeBGOverlayMCFile.py, experiment 0) and, after the
FTLDigitSorter, compares every digit with the BG digits read from the file:

- signal: the digit has a relation to an MCParticle (it may contain merged BG charge),
- BG unchanged: the digit has the time and charge of a BG digit from the file,
- other: no MCParticle and not a BG digit from the file. Either a secondary of a
  signal particle that was not stored as an MCParticle (e.g. a delta electron, which
  is its own digit when its time differs from the track's), or BG digits that were
  merged together.

It prints every pixel with more than one digit and a summary, including how many
BG digits were not found unchanged and the smallest time difference between two
digits on one pixel.

Usage:
  basf2 check_ftl_digits_overlay.py -- --overlay-file BGforOverlay.root \
      [--double-hit-resolution 0] [--n-events 10] [--n-tracks 10]
"""

import argparse
import basf2
from ROOT import Belle2
from simulation import add_simulation


def pixel_of(digit):
    """Return the pixel of a digit as (sensor ID, u, v)."""
    return (str(digit.getSensorID()), digit.getUCellID(), digit.getVCellID())


class CheckFTLDigits(basf2.Module):
    """Classify the FTL digits after the overlay and print the pixels with more than one digit."""

    def __init__(self, max_print):
        """Print at most max_print pixels in total."""
        super().__init__()
        #: maximum number of pixels to print
        self.max_print = max_print
        #: number of printed pixels
        self.n_printed = 0
        #: counters for the summary
        self.counts = dict(bg_in=0, signal=0, bg_unchanged=0, other=0, multi_pixels=0, mixed_pixels=0)
        #: smallest time difference (ns) between two digits on one pixel
        self.min_dt = None

    def event(self):
        """Compare the digits after the overlay with the BG digits from the file."""
        bg_in = {}
        for digit in Belle2.PyStoreArray('FTLDigits_beamBG'):
            bg_in.setdefault(pixel_of(digit), []).append((digit.getTime(), digit.getCharge()))
            self.counts['bg_in'] += 1

        pixels = {}
        for digit in Belle2.PyStoreArray('FTLDigits'):
            pixels.setdefault(pixel_of(digit), []).append(digit)

        for pixel, digits in pixels.items():
            labels = []
            for digit in digits:
                if digit.getRelationsTo('MCParticles').size() > 0:
                    label = 'signal'
                elif (digit.getTime(), digit.getCharge()) in bg_in.get(pixel, []):
                    label = 'BG unchanged'
                else:
                    label = 'other'
                labels.append(label)
                self.counts[label.replace(' ', '_').lower()] += 1

            if len(digits) < 2:
                continue
            self.counts['multi_pixels'] += 1
            if 'signal' in labels and 'BG unchanged' in labels:
                self.counts['mixed_pixels'] += 1
            times = [digit.getTime() for digit in digits]
            for earlier, later in zip(times, times[1:]):
                if self.min_dt is None or later - earlier < self.min_dt:
                    self.min_dt = later - earlier
            if self.n_printed < self.max_print:
                self.n_printed += 1
                print(f'pixel sensor {pixel[0]} u {pixel[1]} v {pixel[2]}:')
                for digit, label in zip(digits, labels):
                    print(f'    t = {digit.getTime():8.3f} ns   charge = {digit.getCharge():5.0f} ADU   {label}')

    def terminate(self):
        """Print the summary."""
        c = self.counts
        print('\nFTL digit summary')
        print(f'  BG digits read from the overlay file : {c["bg_in"]}')
        print(f'  BG digits found unchanged            : {c["bg_unchanged"]}')
        print(f'  other digits (delta e- / merged BG)  : {c["other"]}')
        print(f'  signal digits                        : {c["signal"]}')
        print(f'  pixels with more than one digit      : {c["multi_pixels"]} ({c["mixed_pixels"]} with signal and BG)')
        if self.min_dt is not None:
            print(f'  smallest time difference on a pixel  : {self.min_dt:.3f} ns')
        lost = c['bg_in'] - c['bg_unchanged']
        print(f'  BG digits not kept unchanged         : {lost} (merged, or with charge added to a signal digit)')


parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
parser.add_argument('--overlay-file', required=True, help='FTL BG overlay file (experiment 0)')
parser.add_argument('--double-hit-resolution', type=float, default=0.0,
                    help='DoubleHitResolution of the FTLDigitizer and doubleHitResolution of the FTLDigitSorter (ns)')
parser.add_argument('--n-events', type=int, default=10, help='number of events')
parser.add_argument('--n-tracks', type=int, default=10, help='muons per event')
parser.add_argument('--max-print', type=int, default=20, help='maximum number of pixels to print')
args = parser.parse_args()

main = basf2.create_path()
# Experiment 0, run 0: the FTL geometry is built from the xml files, as in the overlay file
main.add_module('EventInfoSetter', expList=[0], runList=[0], evtNumList=[args.n_events])
main.add_module('ParticleGun', pdgCodes=[13, -13], nTracks=args.n_tracks,
                momentumGeneration='uniform', momentumParams=[1.0, 3.0],
                thetaGeneration='uniform', thetaParams=[45., 135.],
                phiGeneration='uniform', phiParams=[0., 360.])
main.add_module('Gearbox')
main.add_module('Geometry', useDB=False, components=['MagneticField', 'FTL'])
add_simulation(main, components=['FTL'], bkgfiles=[args.overlay_file])
for module in main.modules():
    if module.type() == 'FTLDigitizer':
        module.param('DoubleHitResolution', args.double_hit_resolution)
    elif module.type() == 'FTLDigitSorter':
        module.param('doubleHitResolution', args.double_hit_resolution)
main.add_module(CheckFTLDigits(args.max_print))

basf2.set_log_level(basf2.LogLevel.WARNING)
basf2.process(main)
